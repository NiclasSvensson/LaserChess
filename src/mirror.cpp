#include <cmath>
#include "mirror.h"

const float TURN_SECONDS = 0.3f;
const float LIFT = 0.25f;       // How much bigger the mirror is at the top of the lift
const float PI = 3.14159265f;

Mirror::Mirror(const sf::Texture &texture, sf::Vector2f center, float scale, int turns)
    : Tile(texture, center, scale), turns(turns), pending(0), progress(0.0f)
{
    Place(90.0f*turns, 0.0f);
}

void Mirror::Rotate() {
    pending++;
}

bool Mirror::IsRotating() const {
    return pending > 0;
}

// The exit is to the right in the art and turns together with the mirror
sf::Vector2i Mirror::GetExit() const {
    const sf::Vector2i exits[] = {{1, 0}, {0, 1}, {-1, 0}, {0, -1}};
    return exits[turns];
}

bool Mirror::LetsThrough(sf::Vector2i direction) const {
    return direction == GetExit() || direction == -GetExit();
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
