#ifndef LASER
#define LASER

#include <vector>
#include <SFML/Graphics.hpp>

// Draws a beam that travels along a path of straight segments. The board
// works out the path, the laser only knows how to animate it.
class Laser {
    private:
        struct Segment {
            sf::Vector2f from;
            sf::Vector2f to;
            bool visible;       // False while inside a tunnel, behind the mirror
            bool returning;     // True after bouncing back from a broken turret
        };

        struct Portal {
            sf::Vector2f center;
            float distance;     // How far the beam has traveled when it gets here
        };

        std::vector<Segment> segments;
        std::vector<Portal> portals;
        sf::Color color;
        float scale;            // Size of one sprite pixel on the screen
        float length;
        float traveled;
        float age;
        float arrived_age;

        void AddPortal(sf::Vector2f center);
        float Strength() const;
        void DrawPortal(sf::RenderTarget &target, const Portal &portal) const;
        void DrawBeam(sf::RenderTarget &target, float width, sf::Color beam_color) const;

    public:
        Laser(sf::Color color, float scale);
        void AddSegment(sf::Vector2f from, sf::Vector2f to, bool visible = true);
        void AddPortalPair(sf::Vector2f in, sf::Vector2f out);
        // Sends the beam back along the whole path so far
        void Retrace();

        void Update(float seconds);
        bool HasArrived() const;
        bool IsDone() const;
        void Draw(sf::RenderTarget &target) const;
};

#endif
