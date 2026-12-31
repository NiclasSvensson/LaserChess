#ifndef MATCH
#define MATCH

#include <optional>
#include <vector>
#include "beam.h"
#include "computerplayer.h"
#include "models.h"
#include "orbitcamera.h"
#include "particles.h"
#include "renderer.h"
#include "rules.h"
#include "ui.h"

// Shows a game in 3D: draws it, animates the moves and handles clicks
class Match {
    private:
        struct MirrorState {
            float angle;            // Degrees, before the turn that is going on
            int pending = 0;        // Quarter turns left to animate
            float progress = 0;     // 0-1 through the current quarter turn
            float hover = 0;        // 0-1
            float spin_delay = 0;   // For the winning animation
        };

        struct TurretState {
            float power = 0;        // 0 = switched off, 1 = ready to be used
            float hover = 0;
            float recoil = 0;
            float slump = 0;        // 0-1, how far a broken turret has fallen
            float slump_yaw = 0;
            float smoke = 0;        // Seconds until the next puff
        };

        struct Rocket {
            Vector3 position;
            Vector3 velocity;
            float fuse;
        };

        // What the mouse points at, one of them or nothing
        struct Pointed {
            std::optional<Cell> mirror;
            std::optional<int> turret;
        };

        const Models &models;
        Rules rules;
        std::optional<ComputerPlayer> computer;     // Empty when people play each other
        int size;
        std::vector<MirrorState> mirrors;
        std::vector<TurretState> turrets;
        std::optional<Beam> beam;       // Empty when nobody is shooting
        std::optional<int> charging;    // Turret that is about to shoot
        float charge;                   // 0-1
        std::optional<int> target;      // Turret the current laser will break
        bool acting;                    // True from a move until its animation ends
        float settle;                   // Seconds left to watch an explosion
        float break_delay;
        float age;
        float win_age;
        float next_rocket;
        std::vector<Rocket> rockets;
        Particles particles;
        OrbitCamera camera;
        Vector3 sky_light;
        Vector3 sky_direction;
        Pointed pointed;
        Button back_button;

        Vector3 TilePosition(Cell cell) const;
        Vector3 TurretPosition(int turret) const;
        Side TurretSide(int turret) const;
        bool IsActive(int turret) const;
        Pointed FindPointed() const;
        void Fire(int turret);
        void Play(const Pointed &move);
        bool IsComputerTurn() const;
        void BreakTurret(int turret);
        void EndTurn();
        void FaceActivePlayer(bool jump);
        void UpdateMirrors(float seconds);
        void UpdateTurrets(float seconds);
        void UpdateShot(float seconds);
        void UpdateVictory(float seconds);

    public:
        Match(int size, int minutes, int player_count, const Models &models,
              Difficulty difficulty, std::shared_ptr<const Network> network);
        // Returns false when the player wants to go back to the menu
        bool Update(float seconds);
        void Draw(Renderer &renderer) const;
        void DrawInterface() const;
};

#endif
