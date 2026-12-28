#ifndef ORBITCAMERA
#define ORBITCAMERA

#include "raylib.h"

// Circles around the board. Drag with the right or middle mouse button to turn
// it, and scroll to zoom.
class OrbitCamera {
    private:
        float distance;
        float zoom;         // 1 = the whole board fits
        float yaw;          // Degrees. 0 looks from the bottom of the board.
        float pitch;
        float base_yaw;     // Moves smoothly to the target, the player's own
        float target_yaw;   // turning is added on top
        float shake;
        float time;

    public:
        explicit OrbitCamera(float distance);
        void HandleInput();
        // Swings around the shortest way
        void SwingTo(float new_yaw);
        void JumpTo(float new_yaw);
        void Spin(float degrees);
        void Shake(float strength);
        void Update(float seconds);
        Camera3D Get() const;
};

#endif
