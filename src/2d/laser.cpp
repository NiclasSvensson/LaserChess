#include <algorithm>
#include <cmath>
#include "constants.h"
#include "laser.h"

const float SPEED = 550;                // Sprite pixels per second
const float MAX_TRAVEL_SECONDS = 2.5f;  // Long paths speed up to stay below this
const float HOLD_SECONDS = 0.45f;       // How long the beam stays on after arriving
const float FADE_SECONDS = 0.25f;
const float PORTAL_LEAD = 60;           // Portals open this many sprite pixels ahead

const int PORTAL_RADIUS_X = 5;
const int PORTAL_RADIUS_Y = 13;

static float Length(sf::Vector2f from, sf::Vector2f to) {
    return std::abs(to.x - from.x) + std::abs(to.y - from.y);
}

Laser::Laser(sf::Color color, float scale)
    : color(color), scale(scale), length(0), traveled(0), age(0), arrived_age(0) {}

void Laser::AddSegment(sf::Vector2f from, sf::Vector2f to, bool visible) {
    length += Length(from, to);

    // Extend the last segment when the beam just continues straight ahead
    if (!segments.empty()) {
        Segment &last = segments.back();
        const sf::Vector2f a = last.to - last.from;
        const sf::Vector2f b = to - from;
        const bool straight = a.x*b.x + a.y*b.y > 0 && Length(last.to, from) < 0.1f;

        if (straight && last.visible == visible) {
            last.to = to;
            return;
        }
    }

    segments.push_back({from, to, visible, false});
}

void Laser::AddPortal(sf::Vector2f center) {
    for (const Portal &portal : portals) {
        if (Length(portal.center, center) < 0.1f)
            return;
    }
    portals.push_back({center, length});
}

void Laser::AddPortalPair(sf::Vector2f in, sf::Vector2f out) {
    AddPortal(in);
    AddPortal(out);
}

void Laser::Retrace() {
    for (int i = static_cast<int>(segments.size()) - 1; i >= 0; i--) {
        const Segment segment = segments[i];
        segments.push_back({segment.to, segment.from, segment.visible, true});
    }
    length *= 2;
}

void Laser::Update(float seconds) {
    age += seconds;

    if (HasArrived())
        arrived_age += seconds;
    else
        traveled += seconds*std::max(SPEED*scale, length/MAX_TRAVEL_SECONDS);
}

bool Laser::HasArrived() const {
    return traveled >= length;
}

bool Laser::IsDone() const {
    return arrived_age >= HOLD_SECONDS + FADE_SECONDS;
}

// 1 while the beam is on, then down to 0 as it fades
float Laser::Strength() const {
    return std::clamp((HOLD_SECONDS + FADE_SECONDS - arrived_age)/FADE_SECONDS, 0.0f, 1.0f);
}

// A swirling oval, one square per sprite pixel
void Laser::DrawPortal(sf::RenderTarget &target, const Portal &portal) const {
    const float ahead = traveled - portal.distance + PORTAL_LEAD*scale;
    const float open = std::clamp(ahead/(PORTAL_LEAD*scale), 0.0f, 1.0f)*Strength();
    if (open <= 0.0f)
        return;

    sf::RectangleShape pixel({scale, scale});
    for (int y = -PORTAL_RADIUS_Y; y < PORTAL_RADIUS_Y; y++) {
        for (int x = -PORTAL_RADIUS_X; x < PORTAL_RADIUS_X; x++) {
            const float u = (x + 0.5f)/(PORTAL_RADIUS_X*open);
            const float v = (y + 0.5f)/(PORTAL_RADIUS_Y*open);
            const float radius = std::sqrt(u*u + v*v);
            if (radius > 1.0f)
                continue;

            const float swirl = std::sin(2*std::atan2(v, u) + 7*radius - 12*age);
            sf::Color shade = COLOR_PORTAL_DARK;
            if (radius > 0.78f)
                shade = swirl > 0 ? COLOR_CYAN : COLOR_PORTAL_LIGHT;
            else if (swirl > 0.3f)
                shade = COLOR_PORTAL;

            pixel.setFillColor(shade);
            pixel.setPosition(portal.center + sf::Vector2f(x*scale, y*scale));
            target.draw(pixel);
        }
    }
}

void Laser::DrawBeam(sf::RenderTarget &target, float width, sf::Color beam_color) const {
    float left = traveled;

    for (const Segment &segment : segments) {
        if (left <= 0)
            break;

        const float segment_length = Length(segment.from, segment.to);
        const float part = std::min(left/segment_length, 1.0f);
        left -= segment_length;
        if (!segment.visible)
            continue;

        // One sprite pixel extra in each end closes the corners
        const sf::Vector2f end = segment.from + (segment.to - segment.from)*part;
        const float half = (width/2 + (segment.returning ? 1 : 0))*scale;
        const bool horizontal = std::abs(segment.to.x - segment.from.x)
                              > std::abs(segment.to.y - segment.from.y);
        const sf::Vector2f margin = horizontal ? sf::Vector2f(scale, half)
                                               : sf::Vector2f(half, scale);
        const sf::Vector2f low(std::min(segment.from.x, end.x), std::min(segment.from.y, end.y));
        const sf::Vector2f high(std::max(segment.from.x, end.x), std::max(segment.from.y, end.y));

        sf::RectangleShape beam(high - low + 2.0f*margin);
        beam.setPosition(low - margin);
        beam.setFillColor(beam_color);
        target.draw(beam);
    }
}

void Laser::Draw(sf::RenderTarget &target) const {
    for (const Portal &portal : portals)
        DrawPortal(target, portal);

    const float strength = Strength();
    const bool flicker = static_cast<int>(age*20) % 2 == 0;

    auto faded = [strength](sf::Color c, float alpha) {
        c.a = static_cast<std::uint8_t>(alpha*strength);
        return c;
    };
    DrawBeam(target, flicker ? 8 : 6, faded(color, 80));
    DrawBeam(target, 4, faded(color, 255));
    DrawBeam(target, 2, faded(sf::Color::White, 255));

    // A bright star at the tip while the beam is moving
    if (HasArrived())
        return;

    float left = traveled;
    for (const Segment &segment : segments) {
        const float segment_length = Length(segment.from, segment.to);
        if (left > segment_length) {
            left -= segment_length;
            continue;
        }
        if (!segment.visible)
            break;

        const sf::Vector2f tip = segment.from + (segment.to - segment.from)*(left/segment_length);
        for (const sf::Vector2f &size : {sf::Vector2f(12, 2), sf::Vector2f(2, 12), sf::Vector2f(6, 6)}) {
            sf::RectangleShape star(size*scale);
            star.setOrigin(star.getSize()/2.0f);
            star.setPosition(tip);
            star.setFillColor(sf::Color::White);
            target.draw(star);
        }
        break;
    }
}
