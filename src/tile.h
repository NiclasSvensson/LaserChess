#ifndef TILE
#define TILE

#include <SFML/Graphics.hpp>

// A square on the board that reacts when the mouse hovers over it
class Tile {
    private:
        sf::Sprite sprite;
        sf::FloatRect bound;
        float base_scale;
        float hover;        // 0 = not hovered, 1 = fully hovered
        float brightness;   // 0 = black, 1 = normal

    protected:
        void SetBrightness(float new_brightness);
        void SetTexture(const sf::Texture &texture);
        // Lift is how much bigger the tile is drawn, on top of the hover effect
        void Place(float degrees, float lift);

    public:
        // The scale is the size of one sprite pixel on the screen
        Tile(const sf::Texture &texture, sf::Vector2f center, float scale);
        bool Contains(sf::Vector2f point) const;
        // How far above the board the tile is, higher tiles are drawn on top
        float Height() const;
        void UpdateHover(float seconds, sf::Vector2f mouse);
        void Draw(sf::RenderTarget &target) const;
};

#endif
