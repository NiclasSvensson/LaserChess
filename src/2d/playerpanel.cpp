#include <cmath>
#include <string>
#include "box.h"
#include "constants.h"
#include "pixeltext.h"
#include "playerpanel.h"

const float PADDING = 18;
const float CLOCK_SCALE = 7;
const float LOW_TIME = 20;      // The clock starts blinking at this many seconds

static sf::Color Dimmed(sf::Color color, float amount) {
    return sf::Color(
        static_cast<std::uint8_t>(color.r*amount),
        static_cast<std::uint8_t>(color.g*amount),
        static_cast<std::uint8_t>(color.b*amount)
    );
}

static std::string FormatTime(float seconds) {
    // Rounded up, so the clock shows 0:00 only when the time is really out
    const int total = static_cast<int>(std::ceil(seconds));
    const int rest = total % 60;
    return std::to_string(total/60) + (rest < 10 ? ":0" : ":") + std::to_string(rest);
}

void DrawPlayerPanel(sf::RenderTarget &target, sf::Vector2f position, const Player &player,
                     const std::vector<bool> &alive, bool active, float age) {
    const float left = position.x + PADDING;
    const float p = PIXEL;
    const sf::Color color = PlayerColor(player.side);

    DrawBox(target, {position, {PANEL_WIDTH, PANEL_HEIGHT}},
            active ? Dimmed(color, 0.35f) : COLOR_SPACE,
            active ? color : COLOR_METAL,
            active ? Dimmed(color, 0.6f) : COLOR_METAL_DARK);

    DrawPixelText(target, player.name, {left, position.y + PADDING}, p,
                  active ? COLOR_TEXT : Dimmed(color, 0.6f));

    // A blinking "TURN" or a steady "OUT" in the top right corner
    const std::string status = player.out ? "OUT" : "TURN";
    if (player.out || (active && std::fmod(age, 1.0f) < 0.65f)) {
        const float width = PixelTextSize(status, p).x;
        DrawPixelText(target, status, {position.x + PANEL_WIDTH - PADDING - width, position.y + PADDING},
                      p, player.out ? COLOR_METAL_LIGHT : color);
    }

    sf::Color clock_color = active ? COLOR_TEXT : player.out ? COLOR_METAL : COLOR_METAL_LIGHT;
    if (!player.out && player.seconds_left <= LOW_TIME && (!active || std::fmod(age, 0.5f) < 0.25f))
        clock_color = COLOR_WARNING;
    DrawPixelText(target, FormatTime(player.seconds_left), {left, position.y + 58},
                  CLOCK_SCALE, clock_color);

    // One light per turret, switched off when the turret is broken
    for (std::size_t i = 0; i < alive.size(); i++) {
        const sf::Vector2f light(left + i*5*p, position.y + 119);
        DrawRect(target, light, {4*p, 4*p}, COLOR_OUTLINE);
        DrawRect(target, light + sf::Vector2f(p, p), {2*p, 2*p},
                 alive[i] ? color : COLOR_METAL_DARK);
    }
}
