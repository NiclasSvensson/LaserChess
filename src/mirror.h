#ifndef MIRROR
#define MIRROR

#include <SFML/Graphics.hpp>

class Mirror {
    private:
        sf::Sprite sprite;
        sf::FloatRect bound;
        float base_scale;
        int turns;          // Finished quarter turns clockwise, 0-3
        int pending;        // Quarter turns left to animate
        float progress;     // 0-1 through the current quarter turn

    public:
        // The scale is the size of one sprite pixel on the screen
        Mirror(const sf::Texture &texture, sf::Vector2f center, float scale);
        bool Contains(sf::Vector2f point) const;
        void Rotate();
        bool IsRotating() const;
        void Update(float seconds);
        void Draw(sf::RenderTarget &target) const;
};

#endif
