#ifndef MODELS
#define MODELS

#include <string>
#include <vector>
#include "player.h"
#include "raylib.h"
#include "renderer.h"

// Units: one tile is 2 wide, and the top of the board is y = 0. These have to
// match tools/make_models.py.
const float TILE = 2.0f;
const float BEAM_HEIGHT = 0.75f;
const float TURRET_FLOOR = -0.55f;
const float TURRET_SCALE = 0.8f;
const float MUZZLE = 1.56f;             // From the middle of the turret to the end of the barrel

// Light intensity, for glowing parts and lasers
Vector3 PlayerLight(Side side);
// Color on the screen, for text and panels
Color PlayerColor(Side side);

// The materials in the models, in the order they have in the files
enum MaterialName { STEEL, GLOW, DARK, ARMOR, ACCENT, MIRROR, RAIL, ARROW, MATERIAL_COUNT };

struct Part {
    Mesh mesh;
    int material;
};

// How a turret looks right now. Angles are in degrees.
struct TurretPose {
    Vector3 position = {0, 0, 0};
    float yaw = 0;              // 0 = the barrel points towards +z
    float head_yaw = 0;
    float pitch = 0;            // Positive = up
    float roll = 0;
    float recoil = 0;
    float scale = 1;
    float glow = 1;             // Strength of the glowing parts
    float shade = 1;            // Below 1 is darker, for broken turrets
};

class Models {
    private:
        std::vector<Part> turret_body;
        std::vector<Part> turret_head;
        std::vector<Part> turret_barrel;

        std::vector<Part> Load(const std::string &file);
        void Unload(std::vector<Part> &parts);

    public:
        std::vector<Part> tile;
        std::vector<Part> mirror;
        std::vector<Part> pad;
        std::vector<Part> back_mirror;
        std::vector<Part> portal;
        Mesh cube;          // All with size 1 around the origin,
        Mesh ball;
        Mesh rod;           // except this: radius 1, from y = 0 to 1
        Mesh disc;          // Flat, facing y
        Mesh ring;          // Radius 1, facing y

        Models();
        ~Models();
        Models(const Models&) = delete;
        Models& operator=(const Models&) = delete;

        // The glowing parts get the given light. Shade makes everything darker.
        void Draw(Renderer &renderer, const std::vector<Part> &parts, const Matrix &transform,
                  Vector3 light, float shade = 1) const;
        void DrawTurret(Renderer &renderer, Side side, const TurretPose &pose) const;
};

#endif
