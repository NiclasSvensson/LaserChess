#include <algorithm>
#include <cmath>
#include <iostream>
#include <random>
#include "background.h"
#include "constants.h"

const int STAR_COUNT = 190;
const float SKY_FADE_SECONDS = 0.5f;

// Fades from space to the given color with ordered dithering, which gives hard
// pixel edges instead of a smooth fade. Amount maps 0-1 coordinates to 0-1.
template <typename Amount>
static sf::Texture DitheredSky(sf::Color to, Amount amount) {
    const unsigned int width = WINDOW_WIDTH/PIXEL;
    const unsigned int height = WINDOW_HEIGHT/PIXEL;
    const int bayer[4][4] = {{0, 8, 2, 10}, {12, 4, 14, 6}, {3, 11, 1, 9}, {15, 7, 13, 5}};
    const int levels = 4;

    sf::Image image({width, height}, COLOR_SPACE);
    for (unsigned int y = 0; y < height; y++) {
        for (unsigned int x = 0; x < width; x++) {
            const float value = amount(static_cast<float>(x)/width, static_cast<float>(y)/height);
            const float threshold = (bayer[y % 4][x % 4] + 0.5f)/16.0f;
            const float t = std::floor(value*levels + threshold)/(levels + 1);

            auto mix = [t](int a, int b) {
                return static_cast<std::uint8_t>(a + (b - a)*t);
            };
            image.setPixel({x, y}, sf::Color(
                mix(COLOR_SPACE.r, to.r), mix(COLOR_SPACE.g, to.g), mix(COLOR_SPACE.b, to.b)
            ));
        }
    }

    sf::Texture texture;
    if (!texture.loadFromImage(image))
        std::cerr << "Failed to create the background\n";
    return texture;
}

static float NebulaAmount(float u, float v) {
    const float band = u - v + 0.12f*std::sin(9.0f*u) + 0.10f*std::sin(13.0f*v + 1.0f);
    return std::exp(-band*band*7.0f);
}

Background::Background() : player_light({0.0f, 0.0f, 0.0f, 0.0f}) {
    const unsigned int width = WINDOW_WIDTH/PIXEL;
    const unsigned int height = WINDOW_HEIGHT/PIXEL;

    nebula = DitheredSky(COLOR_NEBULA, NebulaAmount);

    // Each sky is lit from the side where that player has their turrets
    auto lit_sky = [](sf::Color color, Side side) {
        return DitheredSky(color, [side](float u, float v) {
            const float near = side == Side::Top ? 1 - v
                             : side == Side::Right ? u
                             : side == Side::Bottom ? v : 1 - u;
            return std::min(1.0f, 0.35f*NebulaAmount(u, v) + near*near);
        });
    };
    player_skies = {
        lit_sky(COLOR_SKY_RED, Side::Top), lit_sky(COLOR_SKY_GREEN, Side::Right),
        lit_sky(COLOR_SKY_BLUE, Side::Bottom), lit_sky(COLOR_SKY_YELLOW, Side::Left)
    };

    // Fixed seed: the sky looks the same every time
    std::mt19937 gen(7);
    std::uniform_int_distribution<int> random_x(1, width - 2);
    std::uniform_int_distribution<int> random_y(1, height - 2);
    std::uniform_real_distribution<float> random(0.0f, 1.0f);
    const sf::Color colors[] = {
        COLOR_TEXT, COLOR_METAL_LIGHT, sf::Color(120, 120, 245), sf::Color(255, 180, 220)
    };

    for (int i = 0; i < STAR_COUNT; i++) {
        Star star;
        star.position = sf::Vector2f(random_x(gen)*PIXEL, random_y(gen)*PIXEL);
        star.color = colors[gen() % 4];
        star.speed = 0.5f + 1.5f*random(gen);
        star.phase = 6.28f*random(gen);
        star.big = i % 10 == 0;
        stars.push_back(star);
    }
}

void Background::Update(float seconds, std::optional<Side> active_side) {
    for (int i = 0; i < 4; i++) {
        const float step = seconds/SKY_FADE_SECONDS;
        player_light[i] = std::clamp(player_light[i] + (active_side == static_cast<Side>(i) ? step : -step), 0.0f, 1.0f);
    }
}

void Background::Draw(sf::RenderTarget &target) const {
    sf::Sprite sprite(nebula);
    sprite.setScale({static_cast<float>(PIXEL), static_cast<float>(PIXEL)});
    target.draw(sprite);

    for (int i = 0; i < 4; i++) {
        sprite.setTexture(player_skies[i]);
        sprite.setColor(sf::Color(255, 255, 255, static_cast<std::uint8_t>(255*player_light[i])));
        target.draw(sprite);
    }

    const float time = clock.getElapsedTime().asSeconds();
    const float p = PIXEL;
    sf::RectangleShape dot({p, p});

    for (const Star &star : stars) {
        const float glow = 0.5f + 0.5f*std::sin(time*star.speed + star.phase);
        sf::Color color = star.color;
        color.a = static_cast<std::uint8_t>(80 + 175*glow);
        dot.setFillColor(color);
        dot.setPosition(star.position);
        target.draw(dot);

        // Big stars are plus-shaped, like the ones in the mirror art
        if (star.big) {
            color.a /= 2;
            dot.setFillColor(color);
            for (const sf::Vector2f &offset : {sf::Vector2f(p, 0), sf::Vector2f(-p, 0),
                                               sf::Vector2f(0, p), sf::Vector2f(0, -p)}) {
                dot.setPosition(star.position + offset);
                target.draw(dot);
            }
        }
    }
}
