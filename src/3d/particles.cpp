#include <algorithm>
#include <cmath>
#include "particles.h"
#include "raymath.h"

const std::size_t MAX_PARTICLES = 2500;
const float GRAVITY = 6;

Particles::Particles() : gen(std::random_device{}()) {}

float Particles::Random(float low, float high) {
    return std::uniform_real_distribution<float>(low, high)(gen);
}

Vector3 Particles::RandomDirection() {
    const float y = Random(-1, 1);
    const float angle = Random(0, 2*PI);
    const float r = std::sqrt(1 - y*y);
    return {r*std::cos(angle), y, r*std::sin(angle)};
}

void Particles::Add(Kind kind, Vector3 position, Vector3 velocity, Vector3 light, float size, float life) {
    if (particles.size() < MAX_PARTICLES)
        particles.push_back({kind, position, velocity, light, size, life, 0, Random(0, 360)});
}

void Particles::Sparks(Vector3 position, Vector3 light, int count, float speed) {
    for (int i = 0; i < count; i++) {
        Vector3 velocity = Vector3Scale(RandomDirection(), speed*Random(0.3f, 1));
        velocity.y = std::abs(velocity.y);
        Add(Kind::Spark, position, velocity, light, Random(0.02f, 0.045f), Random(0.25f, 0.6f));
    }
}

void Particles::Smoke(Vector3 position) {
    const Vector3 velocity = {Random(-0.15f, 0.15f), Random(0.5f, 0.9f), Random(-0.15f, 0.15f)};
    Add(Kind::Smoke, position, velocity, {0, 0, 0}, Random(0.12f, 0.24f), Random(1.0f, 1.8f));
}

void Particles::Explosion(Vector3 position, Vector3 light) {
    flashes.push_back({position, {30, 15, 5}, 7, 0.55f, 0, true});
    for (int i = 0; i < 26; i++)
        Add(Kind::Fire, position, Vector3Scale(RandomDirection(), Random(0.4f, 2.6f)), {9, 3.2f, 0.5f},
            Random(0.25f, 0.6f), Random(0.3f, 0.75f));
    for (int i = 0; i < 12; i++) {
        Vector3 velocity = Vector3Scale(RandomDirection(), Random(0.5f, 1.4f));
        velocity.y += 0.9f;
        Add(Kind::Smoke, position, velocity, {0, 0, 0}, Random(0.3f, 0.6f), Random(0.9f, 1.7f));
    }
    for (int i = 0; i < 16; i++) {
        Vector3 velocity = Vector3Scale(RandomDirection(), Random(1.5f, 4));
        velocity.y = std::abs(velocity.y) + 1.5f;
        Add(Kind::Debris, position, velocity, {0, 0, 0}, Random(0.06f, 0.16f), Random(1.2f, 2));
    }
    Sparks(position, Vector3Scale(light, 9), 30, 6);
    Sparks(position, {9, 5, 1.5f}, 40, 7);
}

void Particles::Firework(Vector3 position, Vector3 light) {
    flashes.push_back({position, Vector3Scale(light, 9), 9, 0.5f, 0, false});
    const Vector3 lights[] = {Vector3Scale(light, 5), Vector3Scale(light, 5), {2.5f, 2.5f, 3}, {4, 2.4f, 0.5f}};
    for (int i = 0; i < 90; i++) {
        const Vector3 velocity = Vector3Scale(RandomDirection(), Random(2.4f, 4.6f));
        Add(Kind::Spark, position, velocity, lights[gen() % 4], Random(0.04f, 0.07f), Random(0.8f, 1.5f));
    }
}

void Particles::Trail(Vector3 position, Vector3 light) {
    Add(Kind::Spark, position, Vector3Scale(RandomDirection(), 0.4f), Vector3Scale(light, 6), 0.06f, 0.35f);
}

void Particles::Update(float seconds) {
    for (Particle &p : particles) {
        p.age += seconds;
        p.position = Vector3Add(p.position, Vector3Scale(p.velocity, seconds));

        const bool falls = p.kind == Kind::Spark || p.kind == Kind::Debris;
        if (falls)
            p.velocity.y -= GRAVITY*seconds*(p.kind == Kind::Debris ? 1.2f : 0.5f);
        else
            p.velocity = Vector3Scale(p.velocity, std::exp(-1.8f*seconds));

        if (p.kind == Kind::Debris && p.position.y < TURRET_FLOOR + p.size/2 && p.velocity.y < 0) {
            p.position.y = TURRET_FLOOR + p.size/2;
            p.velocity = {p.velocity.x*0.5f, -p.velocity.y*0.35f, p.velocity.z*0.5f};
        }
    }
    particles.erase(std::remove_if(particles.begin(), particles.end(),
                                   [](const Particle &p) { return p.age >= p.life; }), particles.end());

    for (Flash &flash : flashes)
        flash.age += seconds;
    flashes.erase(std::remove_if(flashes.begin(), flashes.end(),
                                 [](const Flash &flash) { return flash.age >= flash.life; }), flashes.end());
}

void Particles::Draw(Renderer &renderer, const Models &models) const {
    for (const Particle &p : particles) {
        // Few different strengths, so that many particles can be drawn together
        const float left = 1 - p.age/p.life;
        const float strength = std::ceil(4*left)/4;
        const Matrix place = MatrixTranslate(p.position.x, p.position.y, p.position.z);

        switch (p.kind) {
            case Kind::Spark: {
                // Stretched in the direction it flies
                const float speed = Vector3Length(p.velocity);
                const Vector3 axis = Vector3CrossProduct({0, 0, 1}, Vector3Scale(p.velocity, 1/std::max(speed, 0.001f)));
                const float angle = std::acos(std::clamp(p.velocity.z/std::max(speed, 0.001f), -1.0f, 1.0f));
                const float size = p.size*(0.4f + 0.6f*left);
                Matrix m = MatrixScale(size, size, size*(1 + 0.8f*speed));
                if (Vector3Length(axis) > 0.001f)
                    m = MatrixMultiply(m, MatrixRotate(axis, angle));
                renderer.Add(models.cube, {{0, 0, 0}, 0, 1, Vector3Scale(p.light, strength)}, MatrixMultiply(m, place));
                break;
            }
            case Kind::Fire: {
                const float size = p.size*std::sin(PI*std::min(1.0f, 0.25f + 0.75f*(1 - left)));
                const Vector3 light = {p.light.x*strength, p.light.y*strength*strength, p.light.z*strength*strength};
                renderer.Add(models.ball, {{0.05f, 0.04f, 0.03f}, 0, 1, light}, MatrixMultiply(MatrixScale(size, size, size), place));
                break;
            }
            case Kind::Smoke: {
                const float size = p.size*std::sin(PI*std::min(1.0f, 0.15f + 0.85f*(1 - left)));
                renderer.Add(models.ball, {{0.03f, 0.03f, 0.035f}, 0, 1, {0, 0, 0}}, MatrixMultiply(MatrixScale(size, size, size), place));
                break;
            }
            case Kind::Debris: {
                const float size = p.size*std::min(1.0f, 4*left);
                const float turn = (p.spin + 500*p.age*left)*DEG2RAD;
                Matrix m = MatrixMultiply(MatrixScale(size, size*0.5f, size*1.4f), MatrixRotateXYZ({turn, turn*0.7f, turn*0.4f}));
                renderer.Add(models.cube, {{0.12f, 0.12f, 0.13f}, 0.6f, 0.5f, {0, 0, 0}}, MatrixMultiply(m, place));
                break;
            }
        }
    }

    for (const Flash &flash : flashes) {
        const float left = 1 - flash.age/flash.life;
        renderer.AddLight(flash.position, Vector3Scale(flash.light, left*left), flash.reach);
        if (flash.wave) {
            const float size = 0.4f + 2.6f*(1 - left*left);
            const Matrix flat = MatrixMultiply(MatrixScale(size, size, size), MatrixRotateX(90*DEG2RAD));
            renderer.AddGlow(models.ring, Vector3Scale({3, 1.6f, 0.6f}, left*left),
                             MatrixMultiply(flat, MatrixTranslate(flash.position.x, flash.position.y, flash.position.z)));
        }
    }
}
