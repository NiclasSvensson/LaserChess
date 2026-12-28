#include <algorithm>
#include <cmath>
#include "beam.h"
#include "raymath.h"

const float SPEED = 26;                 // Tiles are 2 wide
const float MAX_TRAVEL_SECONDS = 2.6f;  // Long paths speed up to stay below this
const float HOLD_SECONDS = 0.5f;        // How long the beam stays on after arriving
const float FADE_SECONDS = 0.3f;
const float PORTAL_LEAD = 5;            // Portals open this far ahead of the beam
const float RADIUS = 0.032f;

Beam::Beam(Vector3 light) : light(light), length(0), traveled(0), age(0), arrived_age(0) {}

void Beam::AddSegment(Vector3 from, Vector3 to, bool visible) {
    segments.push_back({from, to, visible, false});
    length += Vector3Distance(from, to);
}

void Beam::AddCorner() {
    corners.push_back({segments.back().to, length, false});
}

void Beam::AddPortal(Vector3 center) {
    for (const Portal &portal : portals) {
        if (Vector3Distance(portal.center, center) < 0.1f)
            return;
    }
    portals.push_back({center, length});
}

void Beam::AddPortalPair(Vector3 in, Vector3 out) {
    AddPortal(in);
    AddPortal(out);
}

void Beam::Retrace() {
    for (int i = static_cast<int>(segments.size()) - 1; i >= 0; i--) {
        const Segment segment = segments[i];
        segments.push_back({segment.to, segment.from, segment.visible, true});
    }
    length *= 2;
}

void Beam::Update(float seconds, Particles &particles) {
    age += seconds;
    if (HasArrived())
        arrived_age += seconds;
    else
        traveled += seconds*std::max(SPEED, length/MAX_TRAVEL_SECONDS);

    for (Corner &corner : corners) {
        if (!corner.reached && traveled >= corner.distance) {
            corner.reached = true;
            particles.Sparks(corner.position, Vector3Scale(light, 8), 10, 3);
        }
    }
}

bool Beam::HasArrived() const {
    return traveled >= length;
}

bool Beam::IsDone() const {
    return arrived_age >= HOLD_SECONDS + FADE_SECONDS;
}

// 1 while the beam is on, then down to 0 as it fades
float Beam::Strength() const {
    return std::clamp((HOLD_SECONDS + FADE_SECONDS - arrived_age)/FADE_SECONDS, 0.0f, 1.0f);
}

void Beam::Draw(Renderer &renderer, const Models &models) const {
    const float strength = Strength();
    const float flicker = 1 + 0.12f*std::sin(55*age);
    float left = traveled;

    for (const Segment &segment : segments) {
        if (left <= 0)
            break;

        const Vector3 whole = Vector3Subtract(segment.to, segment.from);
        const float full = Vector3Length(whole);
        const float part = std::min(left, full);
        const bool tip = left <= full && !HasArrived();
        const Vector3 dir = Vector3Scale(whole, 1/full);
        const Vector3 end = Vector3Add(segment.from, Vector3Scale(dir, part));
        left -= full;

        if (segment.visible) {
            // The rod points up, so lay it down along the beam
            const Matrix turn = MatrixRotate(Vector3CrossProduct({0, 1, 0}, dir), 90*DEG2RAD);
            const Matrix place = MatrixTranslate(segment.from.x, segment.from.y, segment.from.z);
            auto rod = [&](float radius) {
                return MatrixMultiply(MatrixMultiply(MatrixScale(radius, part, radius), turn), place);
            };
            const float radius = RADIUS*(segment.returning ? 2 : 1)*(0.2f + 0.8f*strength);
            const Vector3 core = Vector3Add({0.7f, 0.7f, 0.7f}, Vector3Scale(light, 6));
            renderer.Add(models.rod, {{0, 0, 0}, 0, 1, Vector3Scale(core, strength)}, rod(radius));
            renderer.AddGlow(models.rod, Vector3Scale(light, 1.1f*strength), rod(radius*2.6f*flicker));
        }

        if (tip) {
            renderer.AddLight(end, Vector3Scale(light, 8), 4);
            if (segment.visible)
                renderer.Add(models.ball, {{0, 0, 0}, 0, 1, {7, 7, 7}},
                             MatrixMultiply(MatrixScale(0.2f, 0.2f, 0.2f), MatrixTranslate(end.x, end.y, end.z)));
        }
    }

    for (const Corner &corner : corners) {
        if (corner.reached)
            renderer.AddLight(corner.position, Vector3Scale(light, 3*strength*flicker), 3);
    }

    for (const Portal &portal : portals) {
        const float ahead = traveled - portal.distance + PORTAL_LEAD;
        const float open = std::clamp(ahead/PORTAL_LEAD, 0.0f, 1.0f)*strength;
        if (open <= 0.01f)
            continue;

        const Matrix place = MatrixTranslate(portal.center.x, portal.center.y, portal.center.z);
        const Vector3 violet = {1.3f, 0.45f, 3.2f};
        models.Draw(renderer, models.portal, MatrixMultiply(MatrixScale(open, open, open), place), violet);
        const Matrix flat = MatrixMultiply(MatrixScale(1.2f*open, 1, 1.2f*open), MatrixRotateZ(90*DEG2RAD));
        renderer.AddGlow(models.disc, {0.9f, 0.35f, 2.2f}, MatrixMultiply(flat, place), true);
        renderer.AddLight(portal.center, Vector3Scale(violet, 1.5f*open), 3);
    }
}
