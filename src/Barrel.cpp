#include "../include/Barrel.h"
#include <iostream>

Barrel::Barrel(b2WorldId worldId, float x, float y, float scale)
    : scale(scale)
    , radius(15.0f)
    , active(true)
    , hasTexture(false)
{
    // Try to load texture
    if (texture.loadFromFile("assets/textures/barrel.png")) {
        sprite.setTexture(texture);
        // Auto-escalar al tamaño del barril (diámetro = radius * 2)
        float targetSize = radius * 2.0f;
        float scaleX = targetSize / texture.getSize().x;
        float scaleY = targetSize / texture.getSize().y;
        sprite.setScale(scaleX, scaleY);
        sprite.setOrigin(texture.getSize().x / 2.0f, texture.getSize().y / 2.0f);
        hasTexture = true;
        std::cout << "Barrel texture loaded: " << texture.getSize().x << "x" << texture.getSize().y 
                  << " scaled to: " << targetSize << "x" << targetSize << std::endl;
    }
    
    // Create dynamic Box2D body for barrel
    b2BodyDef bodyDef = b2DefaultBodyDef();
    bodyDef.type = b2_dynamicBody;
    bodyDef.position = {x / scale, y / scale};
    bodyId = b2CreateBody(worldId, &bodyDef);
    
    // Create circle shape
    b2Circle circle = {{0.0f, 0.0f}, radius / scale};
    
    // Create shape def
    b2ShapeDef shapeDef = b2DefaultShapeDef();
    shapeDef.density = 1.0f;
    shapeDef.material.friction = 0.3f;
    shapeDef.material.restitution = 0.4f;
    b2CreateCircleShape(bodyId, &shapeDef, &circle);
    
    // Give initial horizontal velocity
    b2Body_SetLinearVelocity(bodyId, {2.0f, 0.0f});
    
    // Setup SFML shape (fallback)
    shape.setRadius(radius);
    shape.setFillColor(sf::Color(205, 133, 63));
    shape.setOrigin(radius, radius);
}

Barrel::~Barrel() {
    if (B2_IS_NON_NULL(bodyId)) {
        b2DestroyBody(bodyId);
    }
}

void Barrel::update(float dt) {
    // Update position from Box2D body
    b2Vec2 position = b2Body_GetPosition(bodyId);
    float posX = position.x * scale;
    float posY = position.y * scale;
    
    shape.setPosition(posX, posY);
    
    if (hasTexture) {
        sprite.setPosition(posX, posY);
    }
    
    // Rotate based on angular velocity
    b2Rot rotation = b2Body_GetRotation(bodyId);
    float angle = b2Rot_GetAngle(rotation);
    float angleDeg = angle * 180.0f / 3.14159f;
    
    shape.setRotation(angleDeg);
    if (hasTexture) {
        sprite.setRotation(angleDeg);
    }
    
    // Apply some horizontal force to keep barrel rolling
    b2Vec2 velocity = b2Body_GetLinearVelocity(bodyId);
    if (velocity.x > -0.5f && velocity.x < 0.5f) {
        b2Body_ApplyLinearImpulseToCenter(bodyId, {1.0f, 0.0f}, true);
    }
}

void Barrel::render(sf::RenderWindow& window) {
    if (active) {
        if (hasTexture) {
            window.draw(sprite);
        } else {
            window.draw(shape);
        }
    }
}

sf::FloatRect Barrel::getBounds() const {
    return shape.getGlobalBounds();
}
