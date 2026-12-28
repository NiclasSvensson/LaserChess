#include <algorithm>
#include <cmath>
#include "models.h"
#include "ui.h"

const float LOW_TIME = 20;          // The clock starts blinking at this many seconds
const Color COLOR_WARNING = {255, 130, 40, 255};

static float Spacing(float size) {
    return std::floor(size/10);
}

float TextWidth(const std::string &text, float size) {
    return MeasureTextEx(GetFontDefault(), text.c_str(), size, Spacing(size)).x;
}

void Write(const std::string &text, float x, float y, float size, Color color) {
    DrawTextEx(GetFontDefault(), text.c_str(), {std::floor(x), std::floor(y)}, size, Spacing(size), color);
}

void WriteCentered(const std::string &text, float x, float y, float size, Color color) {
    Write(text, x - TextWidth(text, size)/2, y - size/2, size, color);
}

Button::Button(Rectangle bound, const std::string &label) : bound(bound), label(label), pressed(false) {}

void Button::SetLabel(const std::string &new_label) {
    label = new_label;
}

bool Button::IsHovered() const {
    return CheckCollisionPointRec(GetMousePosition(), bound);
}

bool Button::Clicked() {
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
        pressed = IsHovered();
    if (IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) {
        const bool clicked = pressed && IsHovered();
        pressed = false;
        return clicked;
    }
    return false;
}

void Button::Draw() const {
    const bool hover = IsHovered();
    const Color edge = hover ? COLOR_CYAN : Color{88, 104, 146, 255};
    const float roundness = 0.28f;

    DrawRectangleRounded(bound, roundness, 8, hover ? Color{24, 54, 82, 235} : COLOR_PANEL);
    DrawRectangleRoundedLinesEx(bound, roundness, 8, 2, edge);
    DrawRectangleRec({bound.x + 14, bound.y + bound.height - 6, bound.width - 28, 2}, Fade(edge, hover ? 1 : 0.4f));
    WriteCentered(label, bound.x + bound.width/2, bound.y + bound.height/2 + (hover && pressed ? 2 : 0), 30,
                  hover ? COLOR_CYAN : COLOR_LIGHT);
}

static std::string FormatTime(float seconds) {
    // Rounded up, so the clock shows 0:00 only when the time is really out
    const int total = static_cast<int>(std::ceil(seconds));
    return TextFormat("%d:%02d", total/60, total % 60);
}

void DrawPlayerPanel(float x, float y, const Player &player, const std::vector<bool> &alive,
                     bool active, float time) {
    const Color color = PlayerColor(player.side);
    const Rectangle bound = {x, y, PANEL_WIDTH, PANEL_HEIGHT};

    DrawRectangleRounded(bound, 0.12f, 8, COLOR_PANEL);
    if (active) {
        DrawRectangleRounded(bound, 0.12f, 8, Fade(color, 0.22f));
        DrawRectangleRoundedLinesEx(bound, 0.12f, 8, 2, color);
    }
    DrawRectangleRec({x, y + 16, 5, PANEL_HEIGHT - 32}, Fade(color, player.out ? 0.2f : 1));

    Write(player.name, x + 20, y + 13, 20, player.out ? COLOR_MUTED : color);
    const std::string status = player.out ? "OUT" : active && std::fmod(time, 1.0f) < 0.65f ? "TURN" : "";
    Write(status, x + PANEL_WIDTH - 16 - TextWidth(status, 20), y + 13, 20, player.out ? COLOR_MUTED : COLOR_LIGHT);

    Color clock = active ? COLOR_LIGHT : COLOR_MUTED;
    if (!player.out && player.seconds_left <= LOW_TIME && (!active || std::fmod(time, 0.5f) < 0.25f))
        clock = COLOR_WARNING;
    Write(FormatTime(player.seconds_left), x + 20, y + 38, 40, player.out ? Fade(clock, 0.4f) : clock);

    // One light per turret, switched off when the turret is broken
    for (std::size_t i = 0; i < alive.size(); i++)
        DrawRectangleRec({x + 20 + 20*i, y + PANEL_HEIGHT - 24, 14, 8}, alive[i] ? color : Color{45, 52, 74, 255});
}

void DrawVictoryBanner(const std::string &title, const std::string &reason, Color color, float age) {
    const float middle = WINDOW_HEIGHT*0.30f;
    const float tip = std::clamp(age/0.35f, 0.0f, 1.0f)*WINDOW_WIDTH;
    const float t = std::clamp((age - 0.35f)/0.4f, 0.0f, 1.0f);
    const float open = 96*(1 - (1 - t)*(1 - t)*(1 - t));

    DrawRectangleRec({0, middle - open, tip, 2*open}, {6, 7, 18, 190});

    // Letters only show up between the two lasers
    BeginScissorMode(0, static_cast<int>(middle - open), WINDOW_WIDTH, static_cast<int>(2*open));
    const float size = 110;
    float x = (WINDOW_WIDTH - TextWidth(title, size))/2;
    for (std::size_t i = 0; i < title.size(); i++) {
        const std::string letter(1, title[i]);
        const float wave = 5*std::sin(4*age - 0.7f*i);
        const bool shining = std::abs(std::fmod(12*age, 26.0f) - static_cast<float>(i)) < 1;
        Write(letter, x + 4, middle - 72 + wave + 5, size, Fade(color, 0.3f));
        Write(letter, x, middle - 72 + wave, size, shining ? WHITE : color);
        x += TextWidth(letter, size) + Spacing(size);
    }
    WriteCentered(reason, WINDOW_WIDTH/2.0f, middle + 62, 30, COLOR_LIGHT);
    EndScissorMode();

    for (const float side : {-1.0f, 1.0f}) {
        const float y = middle + side*open;
        const int width = static_cast<int>(tip);
        DrawRectangleGradientV(0, static_cast<int>(y) - 22, width, 22, Fade(color, 0), Fade(color, 0.45f));
        DrawRectangleGradientV(0, static_cast<int>(y), width, 22, Fade(color, 0.45f), Fade(color, 0));
        DrawRectangleRec({0, y - 4, tip, 8}, color);
        DrawRectangleRec({0, y - 2, tip, 4}, WHITE);
    }
}
