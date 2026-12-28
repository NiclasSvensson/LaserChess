#include <cmath>
#include "mirror.h"

const float TURN_SECONDS = 0.3f;
const float LIFT = 0.25f;       // How much bigger the mirror is at the top of the lift
const float PI = 3.14159265f;

Mirror::Mirror(const sf::Texture &texture, sf::Vector2f center, float scale)
    : Tile(texture, center, scale), turns(0), pending(0), progress(0.0f) {}

void Mirror::Rotate() {
    pending++;
}

bool Mirror::IsRotating() const {
    return pending > 0;
}

// The tunnel is horizontal in the art and turns together with the mirror
bool Mirror::LetsThrough(sf::Vector2i direction) const {
    const bool tunnel_horizontal = turns % 2 == 0;
    return tunnel_horizontal == (direction.x != 0);
}

// The mirror leans like / in the art, and like a backslash after one turn
sf::Vector2i Mirror::Bounce(sf::Vector2i direction) const {
    if (turns % 2 == 0)
        return {-direction.y, -direction.x};
    return {direction.y, direction.x};
}

void Mirror::Update(float seconds, sf::Vector2f mouse) {
    UpdateHover(seconds, mouse);

    if (IsRotating())
        progress += seconds/TURN_SECONDS;

    while (progress >= 1.0f && pending > 0) {
        progress -= 1.0f;
        pending--;
        turns = (turns + 1) % 4;
    }
    if (pending == 0)
        progress = 0.0f;

    // Slow start and stop, and closest to the player halfway through
    const float eased = progress*progress*(3.0f - 2.0f*progress);
    Place(90.0f*(turns + eased), LIFT*std::sin(PI*progress));
}
