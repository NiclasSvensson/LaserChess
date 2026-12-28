#ifndef PARTICLES
#define PARTICLES

#include <random>
#include <vector>
#include "models.h"
#include "raylib.h"
#include "renderer.h"

// Sparks, fire, smoke and flying pieces
class Particles {
    private:
        enum class Kind { Spark, Fire, Smoke, Debris };

        struct Particle {
            Kind kind;
            Vector3 position;
            Vector3 velocity;
            Vector3 light;
            float size;
            float life;
            float age;
            float spin;
        };

        struct Flash {
            Vector3 position;
            Vector3 light;
            float reach;
            float life;
            float age;
            bool wave;          // Draws a growing ring
        };

        std::vector<Particle> particles;
        std::vector<Flash> flashes;
        std::mt19937 gen;

        void Add(Kind kind, Vector3 position, Vector3 velocity, Vector3 light, float size, float life);

    public:
        Particles();
        float Random(float low, float high);
        Vector3 RandomDirection();

        void Sparks(Vector3 position, Vector3 light, int count, float speed);
        void Smoke(Vector3 position);
        void Explosion(Vector3 position, Vector3 light);
        void Firework(Vector3 position, Vector3 light);
        void Trail(Vector3 position, Vector3 light);

        void Update(float seconds);
        void Draw(Renderer &renderer, const Models &models) const;
};

#endif
