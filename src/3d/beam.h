#ifndef BEAM
#define BEAM

#include <vector>
#include "models.h"
#include "particles.h"
#include "raylib.h"
#include "renderer.h"

// A laser that travels along straight lines. The match works out the lines,
// the beam only knows how to animate them.
class Beam {
    private:
        struct Segment {
            Vector3 from;
            Vector3 to;
            bool visible;       // False inside a tunnel
            bool returning;     // True after bouncing back from a broken turret
        };

        struct Portal {
            Vector3 center;
            float distance;     // How far the beam has traveled when it gets here
        };

        // Where the beam hits something and makes sparks
        struct Corner {
            Vector3 position;
            float distance;
            bool reached;
        };

        std::vector<Segment> segments;
        std::vector<Portal> portals;
        std::vector<Corner> corners;
        Vector3 light;
        float length;
        float traveled;
        float age;
        float arrived_age;

        void AddPortal(Vector3 center);
        float Strength() const;

    public:
        explicit Beam(Vector3 light);
        void AddSegment(Vector3 from, Vector3 to, bool visible = true);
        // Marks the end of the last segment
        void AddCorner();
        void AddPortalPair(Vector3 in, Vector3 out);
        // Sends the beam back along the whole path so far
        void Retrace();

        void Update(float seconds, Particles &particles);
        bool HasArrived() const;
        bool IsDone() const;
        void Draw(Renderer &renderer, const Models &models) const;
};

#endif
