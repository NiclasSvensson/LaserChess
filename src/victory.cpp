#include <algorithm>
#include <cmath>
#include "box.h"
#include "constants.h"
#include "pixeltext.h"
#include "victory.h"

const float BEAM_SECONDS = 0.35f;       // The laser crossing the screen
const float OPEN_SECONDS = 0.4f;        // The laser splitting into a banner
const float BANNER_HALF_HEIGHT = 116;
const float TITLE_SCALE = 16;
const float REASON_SCALE = 4;

const float ROCKET_INTERVAL = 0.3f;
const float ROCKET_SPEED = 750;
const float GRAVITY = 160;
const int BURST_SPARKS = 48;

Victory::Victory(const std::string &title, const std::string &reason, sf::Color color,
                 const std::vector<sf::Vector2f> &launchers, float direction, float delay)
    : title(title), reason(reason), color(color), launchers(launchers), direction(direction),
      age(-delay), next_rocket(0), gen(std::random_device{}()) {}

bool Victory::HasStarted() const {
    return age >= 0;
}

float Victory::Random(float low, float high) {
    return std::uniform_real_distribution<float>(low, high)(gen);
}

void Victory::Burst(sf::Vector2f position) {
    const sf::Color colors[] = {color, color, sf::Color::White, COLOR_GOLD};

    for (int i = 0; i < BURST_SPARKS; i++) {
        const float speed = Random(60, 300);
        const sf::Vector2f velocity(speed, sf::degrees(Random(0, 360)));
        sparks.push_back({position, velocity, colors[gen() % 4], 0, Random(0.6f, 1.3f)});
    }
}

void Victory::Update(float seconds) {
    age += seconds;
    if (!HasStarted())
        return;

    next_rocket -= seconds;
    if (next_rocket <= 0 && !launchers.empty()) {
        next_rocket = ROCKET_INTERVAL;
        rockets.push_back({launchers[gen() % launchers.size()], Random(120, 700)});
    }

    for (Rocket &rocket : rockets) {
        rocket.position.y += direction*ROCKET_SPEED*seconds;
        rocket.distance -= ROCKET_SPEED*seconds;
        if (rocket.distance <= 0)
            Burst(rocket.position);
    }
    rockets.erase(std::remove_if(rockets.begin(), rockets.end(),
                                 [](const Rocket &rocket) { return rocket.distance <= 0; }),
                  rockets.end());

    for (Spark &spark : sparks) {
        spark.age += seconds;
        spark.velocity.y += GRAVITY*seconds;
        spark.position += spark.velocity*seconds;
    }
    sparks.erase(std::remove_if(sparks.begin(), sparks.end(),
                                [](const Spark &spark) { return spark.age >= spark.life; }),
                 sparks.end());
}

void Victory::DrawBanner(sf::RenderTarget &target) const {
    const float width = WINDOW_WIDTH;
    const float middle = WINDOW_HEIGHT/2.0f;
    const float p = PIXEL;

    // First one laser across the screen, which then splits in two
    const float tip = std::clamp(age/BEAM_SECONDS, 0.0f, 1.0f)*width;
    const float t = std::clamp((age - BEAM_SECONDS)/OPEN_SECONDS, 0.0f, 1.0f);
    const float open = BANNER_HALF_HEIGHT*(1 - (1 - t)*(1 - t)*(1 - t));

    DrawRect(target, {0, middle - open}, {tip, 2*open}, sf::Color(5, 5, 14, 215));

    // Letters only show up between the two lasers
    const sf::FloatRect clip({0, middle - open}, {width, 2*open});
    const float title_left = (width - PixelTextSize(title, TITLE_SCALE).x)/2;
    const float title_top = middle - 84;

    for (std::size_t i = 0; i < title.size(); i++) {
        // The letters ride on a wave, and a white shine runs through them
        const float wave = std::round(std::sin(4*age - 0.7f*i)*2)*p;
        const float shine = std::fmod(12*age, 26.0f);
        const bool shining = std::abs(shine - static_cast<float>(i)) < 1.0f;
        const std::string letter(1, title[i]);
        const sf::Vector2f position(title_left + i*PixelTextAdvance(TITLE_SCALE), title_top + wave);

        for (int depth = 3; depth >= 1; depth--) {
            DrawPixelText(target, letter, position + sf::Vector2f(0, depth*p), TITLE_SCALE,
                          sf::Color(color.r/3, color.g/3, color.b/3), clip);
        }
        DrawPixelText(target, letter, position, TITLE_SCALE,
                      shining ? sf::Color::White : color, clip);
    }

    const float reason_left = (width - PixelTextSize(reason, REASON_SCALE).x)/2;
    DrawPixelText(target, reason, {std::floor(reason_left), middle + 66}, REASON_SCALE, COLOR_TEXT, clip);

    const float glow = static_cast<int>(age*20) % 2 == 0 ? 4*p : 3*p;
    for (const float side : {-1.0f, 1.0f}) {
        const float y = middle + side*open;
        DrawRect(target, {0, y - glow}, {tip, 2*glow}, sf::Color(color.r, color.g, color.b, 70));
        DrawRect(target, {0, y - 2*p}, {tip, 4*p}, color);
        DrawRect(target, {0, y - p}, {tip, 2*p}, sf::Color::White);
    }
}

void Victory::Draw(sf::RenderTarget &target) const {
    if (!HasStarted())
        return;

    // Everything sits on the same coarse pixel grid as the background
    auto snap = [](sf::Vector2f position) {
        return sf::Vector2f(std::floor(position.x/PIXEL)*PIXEL, std::floor(position.y/PIXEL)*PIXEL);
    };
    const float p = PIXEL;

    for (const Rocket &rocket : rockets) {
        const sf::Vector2f head = snap(rocket.position);
        DrawRect(target, head - sf::Vector2f(p, p), {2*p, 2*p}, sf::Color::White);
        for (int i = 1; i <= 6; i++) {
            const sf::Color tail(color.r, color.g, color.b, 255 - 38*i);
            DrawRect(target, head - sf::Vector2f(p/2, p/2 + direction*i*2*p), {p, 2*p}, tail);
        }
    }

    for (const Spark &spark : sparks) {
        const float left = 1 - spark.age/spark.life;
        sf::Color fading = spark.color;
        fading.a = static_cast<std::uint8_t>(255*std::min(1.0f, 2*left));
        const float size = left > 0.5f ? 2*p : p;
        DrawRect(target, snap(spark.position), {size, size}, fading);
    }

    DrawBanner(target);
}
