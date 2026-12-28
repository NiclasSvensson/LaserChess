#include <algorithm>
#include <cmath>
#include "orbitcamera.h"

const float SWING_SPEED = 3.5f;
const float LOWEST = 15;
const float HIGHEST = 88;

OrbitCamera::OrbitCamera(float distance)
    : distance(distance), zoom(1), yaw(0), pitch(56), base_yaw(0), target_yaw(0), shake(0), time(0) {}

void OrbitCamera::HandleInput() {
    if (IsMouseButtonDown(MOUSE_BUTTON_RIGHT) || IsMouseButtonDown(MOUSE_BUTTON_MIDDLE)) {
        const Vector2 moved = GetMouseDelta();
        yaw -= 0.3f*moved.x;
        pitch = std::clamp(pitch + 0.25f*moved.y, LOWEST, HIGHEST);
    }
    zoom = std::clamp(zoom*std::pow(0.92f, GetMouseWheelMove()), 0.35f, 1.6f);
}

void OrbitCamera::SwingTo(float new_yaw) {
    target_yaw = base_yaw + std::remainder(new_yaw - base_yaw, 360.0f);
}

void OrbitCamera::JumpTo(float new_yaw) {
    base_yaw = target_yaw = new_yaw;
}

void OrbitCamera::Spin(float degrees) {
    base_yaw += degrees;
    target_yaw += degrees;
}

void OrbitCamera::Shake(float strength) {
    shake = std::max(shake, strength);
}

void OrbitCamera::Update(float seconds) {
    time += seconds;
    base_yaw += (target_yaw - base_yaw)*(1 - std::exp(-SWING_SPEED*seconds));
    shake *= std::exp(-6*seconds);
}

Camera3D OrbitCamera::Get() const {
    const float around = (base_yaw + yaw)*DEG2RAD;
    const float up = pitch*DEG2RAD;
    const float away = distance*zoom;

    Camera3D camera = {};
    // Looks a little to the right of the middle, since the panels are there
    const float side = 0.045f*away;
    camera.target = {
        side*std::cos(around) + shake*std::sin(71*time),
        shake*std::sin(83*time + 1) - 0.02f*away,
        -side*std::sin(around) + shake*std::sin(67*time + 2)
    };
    camera.position = {
        away*std::sin(around)*std::cos(up) + camera.target.x,
        away*std::sin(up) + camera.target.y,
        away*std::cos(around)*std::cos(up) + camera.target.z
    };
    camera.up = {0, 1, 0};
    camera.fovy = 40;
    camera.projection = CAMERA_PERSPECTIVE;
    return camera;
}
