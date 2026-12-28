#ifndef UI
#define UI

#include <string>
#include <vector>
#include "player.h"
#include "raylib.h"

const int WINDOW_WIDTH = 1440;
const int WINDOW_HEIGHT = 860;

const Color COLOR_LIGHT = {236, 246, 255, 255};
const Color COLOR_MUTED = {134, 148, 178, 255};
const Color COLOR_CYAN = {90, 226, 255, 255};
const Color COLOR_PANEL = {12, 15, 30, 215};

float TextWidth(const std::string &text, float size);
void Write(const std::string &text, float x, float y, float size, Color color);
void WriteCentered(const std::string &text, float x, float y, float size, Color color);

class Button {
    private:
        Rectangle bound;
        std::string label;
        bool pressed;

    public:
        Button(Rectangle bound, const std::string &label);
        void SetLabel(const std::string &new_label);
        bool IsHovered() const;
        // True when the left button was both pressed and released on this button
        bool Clicked();
        void Draw() const;
};

const float PANEL_WIDTH = 236;
const float PANEL_HEIGHT = 112;

// The name, clock and turrets of one player. "alive" has one entry per turret.
void DrawPlayerPanel(float x, float y, const Player &player, const std::vector<bool> &alive,
                     bool active, float time);

// A laser crosses the screen and splits open to reveal who won
void DrawVictoryBanner(const std::string &title, const std::string &reason, Color color, float age);

#endif
