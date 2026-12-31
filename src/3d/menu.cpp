#include <algorithm>
#include <cmath>
#include "menu.h"
#include "raymath.h"
#include "rules.h"

const float BUTTON_LEFT = 110;
const float BUTTON_WIDTH = 460;
const float BUTTON_HEIGHT = 68;
const float BUTTON_TOP = 330;
const float BUTTON_STEP = BUTTON_HEIGHT + 20;
const float SHOW_SECONDS = 4;       // How long each player's turret is on display

static Rectangle ButtonPlace(int number) {
    return {BUTTON_LEFT, BUTTON_TOP + number*BUTTON_STEP, BUTTON_WIDTH, BUTTON_HEIGHT};
}

Menu::Menu(const Models &models)
    : models(models), size_index(0), minutes_index(0), players_index(0), age(0),
      start_button(ButtonPlace(0), "START GAME"), size_button(ButtonPlace(1), ""),
      minutes_button(ButtonPlace(2), ""), players_button(ButtonPlace(3), ""),
      computer_button(ButtonPlace(4), ""), difficulty(Difficulty::Off)
{
    for (const int players : PLAYER_COUNTS)
        networks[players] = LoadNetwork(ASSET_DIR, players);
    UpdateLabels();
}

void Menu::UpdateLabels() {
    size_button.SetLabel(TextFormat("BOARD SIZE: %dx%d", GetBoardSize(), GetBoardSize()));
    minutes_button.SetLabel(TextFormat("TIME: %d MIN EACH", GetMinutes()));
    players_button.SetLabel(TextFormat("PLAYERS: %d", GetPlayers()));
    computer_button.SetLabel("COMPUTER: " + (GetNetwork() ? DifficultyName(difficulty) : "NOT TRAINED"));
}

int Menu::GetBoardSize() const { return BOARD_SIZES[size_index]; }
int Menu::GetMinutes() const { return PLAYER_MINUTES[minutes_index]; }
int Menu::GetPlayers() const { return PLAYER_COUNTS[players_index]; }

Difficulty Menu::GetDifficulty() const {
    return GetNetwork() ? difficulty : Difficulty::Off;
}

std::shared_ptr<const Network> Menu::GetNetwork() const {
    return networks.at(GetPlayers());
}

bool Menu::Update(float seconds) {
    age += seconds;
    if (size_button.Clicked())
        size_index = (size_index + 1) % BOARD_SIZES.size();
    if (minutes_button.Clicked())
        minutes_index = (minutes_index + 1) % PLAYER_MINUTES.size();
    if (players_button.Clicked())
        players_index = (players_index + 1) % PLAYER_COUNTS.size();
    if (computer_button.Clicked())
        difficulty = static_cast<Difficulty>((static_cast<int>(difficulty) + 1) % 4);
    UpdateLabels();
    return start_button.Clicked();
}

void Menu::Draw(Renderer &renderer) const {
    // Shows the turrets of the players in the game, one at a time
    const Side two[] = {Side::Top, Side::Bottom};
    const Side four[] = {Side::Top, Side::Right, Side::Bottom, Side::Left};
    const int number = static_cast<int>(age/SHOW_SECONDS) % GetPlayers();
    const Side side = GetPlayers() == 2 ? two[number] : four[number];

    // The light goes down and up again when the color changes
    const float into = std::fmod(age, SHOW_SECONDS);
    const float power = std::clamp(std::min(into, SHOW_SECONDS - into)/0.5f, 0.0f, 1.0f);
    const Vector3 light = Vector3Scale(PlayerLight(side), power);
    renderer.SetPlayerLight(light, Vector3Normalize({0.8f, 0, -0.6f}));

    TurretPose pose;
    pose.position = {0, TURRET_FLOOR, 0};
    pose.yaw = 12*age - 50;
    pose.head_yaw = 18*std::sin(0.8f*age);
    pose.pitch = 5 + 7*std::sin(1.1f*age);
    pose.glow = 0.1f + 3.4f*power;
    models.DrawTurret(renderer, side, pose);
    models.Draw(renderer, models.pad, MatrixRotateY(pose.yaw*DEG2RAD), Vector3Scale(light, 2.5f));

    // Mirrors floating around it
    for (int i = 0; i < 3; i++) {
        const float angle = (120*i - 9*age)*DEG2RAD;
        const Vector3 place = {2.7f*std::sin(angle), 0.35f*std::sin(0.9f*age + 2*i) - 0.2f, 2.7f*std::cos(angle) - 1};
        const Matrix turned = MatrixRotateY((25*age + 120*i)*DEG2RAD);
        models.Draw(renderer, models.mirror, MatrixMultiply(turned, MatrixTranslate(place.x, place.y, place.z)), {0, 0, 0});
    }

    // Looks past the turret, which puts it on the right side of the screen
    Camera3D camera = {};
    camera.position = {-2.1f, 3.0f, 8.6f};
    camera.target = {-2.1f, 0.45f, 0};
    camera.up = {0, 1, 0};
    camera.fovy = 40;
    camera.projection = CAMERA_PERSPECTIVE;
    renderer.Render(camera, 5, age);
}

void Menu::DrawInterface() const {
    const float top = 130;
    Write("LASER", BUTTON_LEFT, top, 90, COLOR_LIGHT);
    Write("CHESS", BUTTON_LEFT, top + 82, 90, COLOR_CYAN);

    for (const Button* button : {&start_button, &size_button, &minutes_button, &players_button, &computer_button})
        button->Draw();
}
