#include <algorithm>
#include <cmath>
#include "match.h"
#include "raymath.h"

const float TURRET_GAP = 0.6f;          // Extra space between the mirrors and the turrets
const float BACK_MIRROR = 1.15f;        // Behind the turret
const float PORTAL_DISTANCE = 1.45f;    // From the middle of the outermost tile

const float TURN_SECONDS = 0.45f;
const float TURN_LIFT = 0.55f;
const float HOVER_SECONDS = 0.10f;
const float HOVER_LIFT = 0.14f;
const float CHARGE_SECONDS = 0.4f;
const float SETTLE_SECONDS = 0.8f;
const float CHAIN_SECONDS = 0.18f;      // Between the turrets of a player who ran out of time
const float WAVE_SECONDS = 0.08f;       // Between the rows when the mirrors spin
const float WAVE_INTERVAL = 4;
const float ROCKET_INTERVAL = 0.35f;

// Moves a value towards 1 or 0 at an even speed
static void Fade01(float &value, bool up, float seconds, float duration) {
    value = std::clamp(value + (up ? seconds : -seconds)/duration, 0.0f, 1.0f);
}

static Vector3 ToWorld(Cell direction) {
    return {static_cast<float>(direction.col), 0, static_cast<float>(direction.row)};
}

static Vector3 Along(Vector3 from, Cell direction, float distance) {
    return Vector3Add(from, Vector3Scale(ToWorld(direction), distance));
}

Match::Match(int size, int minutes, int player_count, const Models &models,
             Difficulty difficulty, std::shared_ptr<const Network> network)
    : models(models), rules(size, minutes, player_count), size(size), charge(0), acting(false),
      settle(0), break_delay(0), age(0), win_age(0), next_rocket(0),
      camera(10.5f + 3.0f*size), sky_light({0, 0, 0}), sky_direction({0, 0, 1}),
      back_button({20, WINDOW_HEIGHT - 76, 180, 56}, "GO BACK")
{
    if (difficulty != Difficulty::Off)
        computer.emplace(network, difficulty);

    for (int row = 0; row < size; row++) {
        for (int col = 0; col < size; col++) {
            MirrorState mirror;
            mirror.angle = -90.0f*rules.GetTurns({col, row});
            mirrors.push_back(mirror);
        }
    }
    turrets.resize(rules.GetTurretCount());
    FaceActivePlayer(true);
}

Vector3 Match::TilePosition(Cell cell) const {
    const float middle = (size - 1)/2.0f;
    return {(cell.col - middle)*TILE, 0, (cell.row - middle)*TILE};
}

Vector3 Match::TurretPosition(int turret) const {
    return Along(TilePosition(rules.GetTurretCell(turret)), Inward(TurretSide(turret)), -TURRET_GAP);
}

Side Match::TurretSide(int turret) const {
    return rules.GetPlayers()[rules.GetOwner(turret)].side;
}

bool Match::IsActive(int turret) const {
    return rules.GetOwner(turret) == rules.GetActivePlayer() && !rules.IsBroken(turret);
}

// With two players everybody gets to sit behind their own turrets
void Match::FaceActivePlayer(bool jump) {
    // Against the computer, the camera stays behind the person who plays
    if (rules.GetPlayers().size() > 2 || (IsComputerTurn() && !jump))
        return;

    const float yaw = rules.GetPlayers()[rules.GetActivePlayer()].side == Side::Top ? 180 : 0;
    if (jump)
        camera.JumpTo(yaw);
    else
        camera.SwingTo(yaw);
}

Match::Pointed Match::FindPointed() const {
    Pointed result;
    if (back_button.IsHovered())
        return result;

    const Ray ray = GetScreenToWorldRay(GetMousePosition(), camera.Get());
    float nearest = 1e9f;

    auto hits = [&](Vector3 center, float half, float bottom, float top) {
        const BoundingBox box = {{center.x - half, bottom, center.z - half}, {center.x + half, top, center.z + half}};
        const RayCollision hit = GetRayCollisionBox(ray, box);
        if (!hit.hit || hit.distance >= nearest)
            return false;
        nearest = hit.distance;
        return true;
    };

    for (int row = 0; row < size; row++) {
        for (int col = 0; col < size; col++) {
            // The mirror itself is smaller than the tile it stands on
            const Vector3 center = TilePosition({col, row});
            const bool on_mirror = hits(center, 0.6f, 0, 1.1f);
            const bool on_tile = hits(center, 0.97f, -0.3f, 0.05f);
            if (on_mirror || on_tile)
                result.mirror = Cell{col, row};
        }
    }

    // All turrets can be in the way, but only the player's own can be used
    for (int i = 0; i < rules.GetTurretCount(); i++) {
        if (hits(TurretPosition(i), 0.75f, TURRET_FLOOR, 1.2f)) {
            result.mirror.reset();
            result.turret.reset();
            if (IsActive(i))
                result.turret = i;
        }
    }
    return result;
}

bool Match::IsComputerTurn() const {
    return computer && !rules.IsOver() && computer->Plays(rules.GetActivePlayer());
}

void Match::Play(const Pointed &move) {
    if (move.mirror) {
        rules.Rotate(*move.mirror);
        mirrors[move.mirror->row*size + move.mirror->col].pending++;
    } else {
        charging = move.turret;
        charge = 0;
    }
    acting = true;
}

// Turns the way of the laser into lines to draw
void Match::Fire(int turret) {
    const Shot shot = rules.Shoot(turret);
    const Cell first = Inward(TurretSide(turret));

    // All lasers travel at the same height
    auto raised = [](Vector3 position) { return Vector3{position.x, BEAM_HEIGHT, position.z}; };
    const Vector3 base = raised(TurretPosition(turret));
    const Vector3 muzzle = Along(base, first, MUZZLE);
    const Vector3 start = raised(Along(TilePosition(rules.GetTurretCell(turret)), first, TILE/2));

    target = shot.target;
    beam.emplace(PlayerLight(TurretSide(turret)));
    if (Vector3DotProduct(Vector3Subtract(start, muzzle), ToWorld(first)) > 0)
        beam->AddSegment(muzzle, start);

    Vector3 from = Vector3DotProduct(Vector3Subtract(start, muzzle), ToWorld(first)) > 0 ? start : muzzle;
    auto line_to = [&](Vector3 to, bool visible = true) {
        beam->AddSegment(from, to, visible);
        from = to;
    };

    for (const ShotStep &step : shot.steps) {
        const Vector3 center = raised(TilePosition(step.cell));

        switch (step.kind) {
            case ShotStep::Kind::Through: {
                // Hidden between the back end of the tunnel and the mirrors
                const bool towards_exit = step.in == rules.GetExit(step.cell);
                line_to(Along(center, step.in, towards_exit ? -0.78f : 0));
                line_to(Along(center, step.in, towards_exit ? 0 : 0.78f), false);
                line_to(Along(center, step.in, TILE/2));
                break;
            }
            case ShotStep::Kind::Turn:
                line_to(center);
                beam->AddCorner();
                line_to(Along(center, step.out, TILE/2));
                break;
            case ShotStep::Kind::Portal: {
                // The cell is outside the board, so step back to the outermost tile
                const Cell opposite{(step.cell.col + size) % size, (step.cell.row + size) % size};
                const Vector3 out = Along(center, step.in, PORTAL_DISTANCE - TILE);
                const Vector3 in = Along(raised(TilePosition(opposite)), step.in, -PORTAL_DISTANCE);
                line_to(out);
                beam->AddPortalPair(out, in);
                from = in;
                line_to(Along(raised(TilePosition(opposite)), step.in, -TILE/2));
                break;
            }
            case ShotStep::Kind::Hit: {
                const Vector3 hit = raised(TurretPosition(*rules.FindTurret(step.cell)));
                line_to(Along(hit, step.in, -0.45f));
                break;
            }
            case ShotStep::Kind::Bounce: {
                const Vector3 hit = raised(TurretPosition(*rules.FindTurret(step.cell)));
                line_to(Along(hit, step.in, BACK_MIRROR - 0.03f));
                beam->AddCorner();
                beam->Retrace();
                beam->AddSegment(muzzle, Along(base, first, 0.45f));
                break;
            }
        }
    }
}

void Match::BreakTurret(int turret) {
    rules.Break(turret);
    turrets[turret].slump_yaw = particles.Random(-28, 28);

    Vector3 position = TurretPosition(turret);
    position.y = BEAM_HEIGHT;
    particles.Explosion(position, PlayerLight(TurretSide(turret)));
    camera.Shake(0.16f);
    settle = SETTLE_SECONDS;
}

void Match::EndTurn() {
    acting = false;
    rules.EndTurn();
    if (!rules.IsOver()) {
        FaceActivePlayer(false);
        return;
    }

    // The mirrors spin in a wave that starts at the winner's side
    FaceActivePlayer(false);
    const Cell inward = Inward(rules.GetPlayers()[rules.GetActivePlayer()].side);
    const float middle = (size - 1)/2.0f;
    for (int i = 0; i < size*size; i++) {
        const float x = i % size - middle;
        const float z = i/size - middle;
        const float away = middle + x*inward.col + z*inward.row;
        const float from_middle = std::abs(x*inward.row + z*inward.col);
        mirrors[i].spin_delay = (away + 0.5f*from_middle)*WAVE_SECONDS;
    }
}

void Match::UpdateMirrors(float seconds) {
    for (int i = 0; i < size*size; i++) {
        MirrorState &mirror = mirrors[i];
        const bool hovered = pointed.mirror && *pointed.mirror == Cell{i % size, i/size};
        Fade01(mirror.hover, hovered, seconds, HOVER_SECONDS);

        if (mirror.pending > 0)
            mirror.progress += seconds/TURN_SECONDS;
        while (mirror.progress >= 1 && mirror.pending > 0) {
            mirror.progress -= 1;
            mirror.pending--;
            mirror.angle = std::fmod(mirror.angle - 90, 360.0f);
        }
        if (mirror.pending == 0)
            mirror.progress = 0;
    }
}

void Match::UpdateTurrets(float seconds) {
    for (int i = 0; i < rules.GetTurretCount(); i++) {
        TurretState &turret = turrets[i];
        Fade01(turret.power, IsActive(i), seconds, 0.4f);
        Fade01(turret.hover, pointed.turret == i, seconds, HOVER_SECONDS);
        Fade01(turret.slump, rules.IsBroken(i), seconds, 0.5f);
        turret.recoil *= std::exp(-5*seconds);

        if (rules.IsBroken(i)) {
            turret.smoke -= seconds;
            if (turret.smoke <= 0) {
                Vector3 position = TurretPosition(i);
                position.y = 0.8f;
                particles.Smoke(position);
                if (particles.Random(0, 1) < 0.12f)
                    particles.Sparks(position, {9, 5, 1.5f}, 6, 2.5f);
                turret.smoke = particles.Random(0.3f, 0.7f);
            }
        }
    }
}

void Match::UpdateShot(float seconds) {
    if (charging) {
        charge += seconds/CHARGE_SECONDS;
        if (charge >= 1) {
            Fire(*charging);
            turrets[*charging].recoil = 0.22f;
            camera.Shake(0.04f);
            charging.reset();
        }
    }

    if (beam) {
        beam->Update(seconds, particles);
        if (beam->HasArrived() && target) {
            BreakTurret(*target);
            target.reset();
        }
        if (beam->IsDone())
            beam.reset();
    }
}

void Match::UpdateVictory(float seconds) {
    win_age += seconds;
    camera.Spin(7*seconds);

    for (MirrorState &mirror : mirrors) {
        mirror.spin_delay -= seconds;
        if (mirror.spin_delay <= 0) {
            mirror.pending += 2;
            mirror.spin_delay += WAVE_INTERVAL;
        }
    }

    // The winner's turrets shoot fireworks
    next_rocket -= seconds;
    if (next_rocket <= 0 && win_age > 0.8f) {
        std::vector<int> launchers;
        for (int i = 0; i < rules.GetTurretCount(); i++) {
            if (IsActive(i))
                launchers.push_back(i);
        }
        const int turret = launchers[static_cast<int>(particles.Random(0, launchers.size() - 0.001f))];
        const Vector3 inward = ToWorld(Inward(TurretSide(turret)));

        Vector3 velocity = Vector3Scale(inward, particles.Random(3, 8));
        velocity.y = particles.Random(6, 9);
        velocity = Vector3Add(velocity, Vector3Scale({inward.z, 0, inward.x}, particles.Random(-2, 2)));
        Vector3 position = Vector3Add(TurretPosition(turret), Vector3Scale(inward, 0.8f));
        position.y = 1.8f;
        rockets.push_back({position, velocity, particles.Random(0.5f, 0.9f)});
        turrets[turret].recoil = 0.2f;
        next_rocket = ROCKET_INTERVAL;
    }

    const Vector3 light = PlayerLight(rules.GetPlayers()[rules.GetActivePlayer()].side);
    for (Rocket &rocket : rockets) {
        rocket.fuse -= seconds;
        rocket.position = Vector3Add(rocket.position, Vector3Scale(rocket.velocity, seconds));
        particles.Trail(rocket.position, light);
        if (rocket.fuse <= 0)
            particles.Firework(rocket.position, light);
    }
    rockets.erase(std::remove_if(rockets.begin(), rockets.end(),
                                 [](const Rocket &rocket) { return rocket.fuse <= 0; }), rockets.end());
}

bool Match::Update(float seconds) {
    age += seconds;
    settle = std::max(0.0f, settle - seconds);
    camera.HandleInput();
    camera.Update(seconds);

    // The clock stands still while a move is being animated
    if (!acting && !rules.IsOver())
        acting = !rules.RunClock(seconds);

    // One move per turn, and none after the game is over
    pointed = acting || rules.IsOver() || IsComputerTurn() ? Pointed{} : FindPointed();
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && (pointed.mirror || pointed.turret))
        Play(pointed);

    if (IsComputerTurn()) {
        if (acting)
            computer->Cancel();     // The time ran out, or the move is being shown
        else if (const auto move = computer->Update(rules, seconds))
            Play({move->mirror, move->turret});
    }

    // Out of time: the player's remaining turrets blow up one by one
    if (acting && rules.IsOutOfTime()) {
        break_delay -= seconds;
        for (int i = 0; i < rules.GetTurretCount() && break_delay <= 0; i++) {
            if (IsActive(i)) {
                BreakTurret(i);
                break_delay = CHAIN_SECONDS;
            }
        }
    }

    UpdateMirrors(seconds);
    UpdateTurrets(seconds);
    UpdateShot(seconds);
    particles.Update(seconds);

    const bool turning = std::any_of(mirrors.begin(), mirrors.end(),
                                     [](const MirrorState &mirror) { return mirror.pending > 0; });
    if (acting && !turning && !charging && !beam && settle <= 0)
        EndTurn();
    if (rules.IsOver())
        UpdateVictory(seconds);

    // The sky slowly turns to the active player
    const Side side = rules.GetPlayers()[rules.GetActivePlayer()].side;
    const float step = 1 - std::exp(-4*seconds);
    sky_light = Vector3Lerp(sky_light, PlayerLight(side), step);
    sky_direction = Vector3Lerp(sky_direction, Vector3Negate(ToWorld(Inward(side))), step);

    return !back_button.Clicked();
}

void Match::Draw(Renderer &renderer) const {
    const Side active_side = rules.GetPlayers()[rules.GetActivePlayer()].side;
    const Vector3 active_light = PlayerLight(active_side);
    const float pulse = 0.5f + 0.5f*std::sin(4*age);
    renderer.SetPlayerLight(sky_light, sky_direction);

    for (int i = 0; i < size*size; i++) {
        const MirrorState &mirror = mirrors[i];
        const Vector3 center = TilePosition({i % size, i/size});

        const Vector3 idle = {0.03f, 0.16f, 0.26f};
        const float glow = std::ceil(mirror.hover*4)/4;
        models.Draw(renderer, models.tile, MatrixTranslate(center.x, 0, center.z),
                    Vector3Lerp(idle, Vector3Scale(active_light, 5), glow));

        const float eased = mirror.progress*mirror.progress*(3 - 2*mirror.progress);
        const float lift = TURN_LIFT*std::sin(PI*mirror.progress) + HOVER_LIFT*mirror.hover;
        const float grow = 1 + 0.04f*mirror.hover;
        const Matrix turned = MatrixMultiply(MatrixScale(grow, grow, grow),
                                             MatrixRotateY((mirror.angle - 90*eased)*DEG2RAD));
        models.Draw(renderer, models.mirror,
                    MatrixMultiply(turned, MatrixTranslate(center.x, lift, center.z)), {0, 0, 0});
    }

    for (int i = 0; i < rules.GetTurretCount(); i++) {
        const TurretState &turret = turrets[i];
        const Side side = TurretSide(i);
        const Vector3 light = PlayerLight(side);
        const Cell inward = Inward(side);
        const bool winner = rules.IsOver() && IsActive(i);

        TurretPose pose;
        pose.position = TurretPosition(i);
        pose.yaw = std::atan2(static_cast<float>(inward.col), static_cast<float>(inward.row))*RAD2DEG;

        // Glows when it can be used, and even more just before it shoots
        const float power = std::ceil(turret.power*6)/6;
        const float strength = rules.IsBroken(i) ? 0 : 0.12f + (2.6f + 1.2f*pulse)*power;
        const Matrix platform = MatrixMultiply(MatrixRotateY(pose.yaw*DEG2RAD),
                                               MatrixTranslate(pose.position.x, 0, pose.position.z));
        models.Draw(renderer, models.pad, platform, Vector3Scale(light, 0.8f*strength));
        const Vector3 behind = Along(pose.position, inward, -BACK_MIRROR);
        models.Draw(renderer, models.back_mirror,
                    MatrixMultiply(MatrixRotateY(pose.yaw*DEG2RAD), MatrixTranslate(behind.x, 0, behind.z)), {0, 0, 0});

        pose.position.y = TURRET_FLOOR + 0.12f*turret.hover;
        pose.scale = 1 + 0.06f*turret.hover;
        pose.recoil = turret.recoil;
        pose.glow = strength + 3*turret.hover;
        const bool is_charging = charging && *charging == i;
        if (is_charging) {
            pose.glow += 8*charge;
            pose.recoil = 0.1f*charge;
        }

        const float slump = 1 - (1 - turret.slump)*(1 - turret.slump);
        pose.pitch = -26*slump + (winner ? 48*std::min(1.0f, win_age) : 0);
        pose.head_yaw = turret.slump_yaw*slump;
        pose.roll = 0.35f*turret.slump_yaw*slump;
        pose.shade = 1 - 0.82f*slump;
        models.DrawTurret(renderer, side, pose);

        if (is_charging) {
            const Vector3 muzzle = Along({pose.position.x, BEAM_HEIGHT, pose.position.z}, inward, MUZZLE);
            const float ball = 0.05f + 0.2f*charge;
            renderer.AddLight(muzzle, Vector3Scale(light, 12*charge), 4);
            renderer.Add(models.ball, {{0, 0, 0}, 0, 1, Vector3Scale(Vector3Add(light, {0.4f, 0.4f, 0.4f}), 10)},
                         MatrixMultiply(MatrixScale(ball, ball, ball), MatrixTranslate(muzzle.x, muzzle.y, muzzle.z)));
        }
    }

    if (beam)
        beam->Draw(renderer, models);
    particles.Draw(renderer, models);
    renderer.Render(camera.Get(), size + 4.5f, age);
}

void Match::DrawInterface() const {
    const std::vector<Player> &players = rules.GetPlayers();
    for (int player = 0; player < static_cast<int>(players.size()); player++) {
        std::vector<bool> alive;
        for (int i = 0; i < rules.GetTurretCount(); i++) {
            if (rules.GetOwner(i) == player)
                alive.push_back(!rules.IsBroken(i));
        }
        DrawPlayerPanel(WINDOW_WIDTH - PANEL_WIDTH - 20, 20 + player*(PANEL_HEIGHT + 14), players[player],
                        alive, player == rules.GetActivePlayer() && !rules.IsOver(), age);
    }

    back_button.Draw();
    const std::string help = "RIGHT DRAG: TURN   SCROLL: ZOOM";
    Write(help, WINDOW_WIDTH - 20 - TextWidth(help, 20), WINDOW_HEIGHT - 36, 20, Fade(COLOR_MUTED, 0.7f));

    if (rules.IsOver()) {
        const Player &winner = players[rules.GetActivePlayer()];
        DrawVictoryBanner(winner.name + " WINS!", rules.GetWinReason(), PlayerColor(winner.side), win_age);
    }
}
