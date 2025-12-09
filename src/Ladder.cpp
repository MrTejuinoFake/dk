#include "../include/Ladder.h"
#include <iostream>

Ladder::Ladder(float x, float y, float width, float height, float scale)
    : x(x)
    , y(y)
    , width(width)
    , height(height)
    , scale(scale)
    , hasTexture(false)
{
    // Try to load texture
    if (texture.loadFromFile("assets/textures/ladder.png")) {
        sprite.setTexture(texture);
        texture.setRepeated(true); // Permitir repetición vertical para escaleras
        sprite.setTextureRect(sf::IntRect(0, 0, width, height));
        sprite.setPosition(x, y);
        hasTexture = true;
        std::cout << "Ladder texture loaded: " << texture.getSize().x << "x" << texture.getSize().y 
                  << " for ladder: " << width << "x" << height << std::endl;
    }
    
    // Setup SFML shape (fallback)
    shape.setSize(sf::Vector2f(width, height));
    shape.setFillColor(sf::Color(255, 215, 0));
    shape.setPosition(x, y);
}

void Ladder::render(sf::RenderWindow& window) {
    if (hasTexture) {
        window.draw(sprite);
    } else {
        window.draw(shape);
    }
}

sf::FloatRect Ladder::getBounds() const {
    return shape.getGlobalBounds();
}
