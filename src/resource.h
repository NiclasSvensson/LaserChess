#ifndef RESOURCE
#define RESOURCE

#include <string>
#include <SFML/Graphics.hpp>

class Resource {
    private:
        sf::Texture texture_mirror;
        sf::Texture texture_turret_red;
        sf::Texture texture_turret_blue;
        sf::Texture texture_turret_green;
        sf::Texture texture_turret_yellow;

    public:
        Resource();
        const sf::Texture& Mirror() const;
        const sf::Texture& TurretRed() const;
        const sf::Texture& TurretBlue() const;
        const sf::Texture& TurretGreen() const;
        const sf::Texture& TurretYellow() const;
};

#endif
