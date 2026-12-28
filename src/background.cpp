#include <cmath>
#include <iostream>
#include <random>
#include "background.h"
#include "constants.h"

const int STAR_COUNT = 190;

Background::Background() {
    const unsigned int width = WINDOW_WIDTH/PIXEL;
    const unsigned int height = WINDOW_HEIGHT/PIXEL;

    // Ordered dithering gives the nebula hard pixel edges instead of a smooth fade
    const int bayer[4][4] = {{0, 8, 2, 10}, {12, 4, 14, 6}, {3, 11, 1, 9}, {15, 7, 13, 5}};
    const int levels = 4;

    sf::Image image({width, height}, COLOR_SPACE);
    for (unsigned int y = 0; y < height; y++) {
        for (unsigned int x = 0; x < width; x++) {
            const float u = static_cast<float>(x)/width;
            const float v = static_cast<float>(y)/height;
            const float band = u - v + 0.12f*std::sin(9.0f*u) + 0.10f*std::sin(13.0f*v + 1.0f);
            const float amount = std::exp(-band*band*7.0f);

            const float threshold = (bayer[y % 4][x % 4] + 0.5f)/16.0f;
            const float t = std::floor(amount*levels + threshold)/(levels + 1);

            auto mix = [t](int from, int to) {
                return static_cast<std::uint8_t>(from + (to - from)*t);
            };
            image.setPixel({x, y}, sf::Color(
                mix(COLOR_SPACE.r, COLOR_NEBULA.r),
                mix(COLOR_SPACE.g, COLOR_NEBULA.g),
                mix(COLOR_SPACE.b, COLOR_NEBULA.b)
            ));
        }
    }

    if (!nebula.loadFromImage(image))
        std::cerr << "Failed to create the background\n";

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

void Background::Draw(sf::RenderTarget &target) const {
    sf::Sprite sprite(nebula);
    sprite.setScale({static_cast<float>(PIXEL), static_cast<float>(PIXEL)});
    target.draw(sprite);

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
