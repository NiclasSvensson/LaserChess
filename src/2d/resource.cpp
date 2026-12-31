#include <iostream>
#include "resource.h"

// ASSET_DIR is set by CMakeLists.txt, so the game runs from any folder
static void Load(sf::Texture &texture, const std::string &name) {
    if (!texture.loadFromFile(std::string(ASSET_DIR) + "/sprites/" + name))
        std::cerr << "Failed to load " << name << "\n";
}

Resource::Resource() {
    Load(texture_mirror, "laser_mirror_split.png");
    Load(texture_turret_red, "laser_turret_red.png");
    Load(texture_turret_blue, "laser_turret_blue.png");
    Load(texture_turret_red_broken, "laser_turret_red_broken.png");
    Load(texture_turret_blue_broken, "laser_turret_blue_broken.png");
    Load(texture_turret_green_broken, "laser_turret_green_broken.png");
    Load(texture_turret_yellow_broken, "laser_turret_yellow_broken.png");
    Load(texture_explosion, "explosion.png");
    Load(texture_turret_green, "laser_turret_green.png");
    Load(texture_turret_yellow, "laser_turret_yellow.png");
}

const sf::Texture& Resource::Mirror() const { return texture_mirror; }
const sf::Texture& Resource::TurretRed() const { return texture_turret_red; }
const sf::Texture& Resource::TurretBlue() const { return texture_turret_blue; }
const sf::Texture& Resource::TurretRedBroken() const { return texture_turret_red_broken; }
const sf::Texture& Resource::TurretBlueBroken() const { return texture_turret_blue_broken; }
const sf::Texture& Resource::TurretGreenBroken() const { return texture_turret_green_broken; }
const sf::Texture& Resource::TurretYellowBroken() const { return texture_turret_yellow_broken; }
const sf::Texture& Resource::Explosion() const { return texture_explosion; }
const sf::Texture& Resource::TurretGreen() const { return texture_turret_green; }
const sf::Texture& Resource::TurretYellow() const { return texture_turret_yellow; }
