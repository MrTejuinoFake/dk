#include "../include/DonkeyKong.h"
#include <iostream>

DonkeyKong::DonkeyKong(float x, float y, float scale)
    : x(x)
    , y(y)
    , scale(scale)
    , throwInterval(3.0f)
    , isAngry(false)
    , currentFrame(0)
    , frameTime(0.2f)
{
    // Try to load texture
    if (!texture.loadFromFile("assets/textures/donkey_kong.png")) {
        std::cerr << "Warning: Could not load Donkey Kong texture" << std::endl;
    }
    else {
        sprite.setTexture(texture);
        // Auto-escalar al tamaño deseado (60x80)
        float targetWidth = 60.0f;
        float targetHeight = 80.0f;
        float scaleX = targetWidth / texture.getSize().x;
        float scaleY = targetHeight / texture.getSize().y;
        sprite.setScale(scaleX, scaleY);
        sprite.setOrigin(texture.getSize().x / 2.0f, texture.getSize().y / 2.0f);
        std::cout << "DonkeyKong texture loaded: " << texture.getSize().x << "x" << texture.getSize().y 
                  << " scaled to: " << targetWidth << "x" << targetHeight << std::endl;
    }
    
    sprite.setPosition(x, y);
}

void DonkeyKong::update(float dt) {
    // Animation
    if (animationClock.getElapsedTime().asSeconds() > frameTime) {
        currentFrame = (currentFrame + 1) % 4;
        animationClock.restart();
        
        // Simple animation by scaling (mantener proporción)
        if (texture.getSize().x > 0) {
            float targetWidth = 60.0f;
            float targetHeight = 80.0f;
            float scaleVar = 1.0f + 0.05f * sin(currentFrame);
            float scaleX = (targetWidth / texture.getSize().x) * scaleVar;
            float scaleY = (targetHeight / texture.getSize().y) * scaleVar;
            sprite.setScale(scaleX, scaleY);
        }
    }
    
    // Check if angry (based on time or events)
    if (throwTimer.getElapsedTime().asSeconds() > throwInterval * 2) {
        isAngry = true;
    }
}

void DonkeyKong::render(sf::RenderWindow& window) {
    // If no texture, draw a simple brown rectangle
    if (texture.getSize().x == 0) {
        sf::RectangleShape rect(sf::Vector2f(60, 80));
        rect.setPosition(x, y);
        rect.setFillColor(sf::Color(101, 67, 33)); // Brown
        rect.setOrigin(30, 40);
        window.draw(rect);
        
        // Draw simple face
        sf::CircleShape eye(3);
        eye.setFillColor(sf::Color::White);
        eye.setPosition(x - 15, y - 10);
        window.draw(eye);
        
        eye.setPosition(x + 10, y - 10);
        window.draw(eye);
    }
    else {
        window.draw(sprite);
    }
}

bool DonkeyKong::shouldThrowBarrel() {
    return throwTimer.getElapsedTime().asSeconds() > throwInterval;
}

void DonkeyKong::resetThrowTimer() {
    throwTimer.restart();
}

sf::FloatRect DonkeyKong::getBounds() const {
    return sf::FloatRect(x - 30, y - 40, 60, 80);
}
