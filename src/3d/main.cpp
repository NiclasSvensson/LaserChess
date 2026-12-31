#include <algorithm>
#include <optional>
#include "match.h"
#include "menu.h"
#include "models.h"
#include "raylib.h"
#include "renderer.h"
#include "ui.h"

int main() {
    SetTraceLogLevel(LOG_WARNING);
    SetConfigFlags(FLAG_VSYNC_HINT);
    InitWindow(WINDOW_WIDTH, WINDOW_HEIGHT, "Laser Chess 3D");
    SetExitKey(KEY_NULL);
    SetTargetFPS(60);

    {
        // These have to be gone before the window closes
        Models models;
        Renderer renderer(WINDOW_WIDTH, WINDOW_HEIGHT);
        Menu menu(models);
        std::optional<Match> match;     // Empty while the menu is showing

        while (!WindowShouldClose()) {
            // A long pause, for example while the window is moved, is not a move
            const float seconds = std::min(GetFrameTime(), 0.1f);

            if (match) {
                if (!match->Update(seconds))
                    match.reset();
            } else if (menu.Update(seconds)) {
                match.emplace(menu.GetBoardSize(), menu.GetMinutes(), menu.GetPlayers(), models,
                              menu.GetDifficulty(), menu.GetNetwork());
            }

            BeginDrawing();
            if (match) {
                match->Draw(renderer);
                match->DrawInterface();
            } else {
                menu.Draw(renderer);
                menu.DrawInterface();
            }
            EndDrawing();
        }
    }

    CloseWindow();
    return 0;
}
