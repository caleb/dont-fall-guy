#pragma once

#include <entt/entt.hpp>
#include <box2d/box2d.h>
#include "../components/components.h"

class PhysicsSystem {
public:
    PhysicsSystem(entt::registry& registry, b2WorldId worldId);
    
    // Update physics (falling, etc.)
    void update(float deltaTime);
    
    // Check if player has fallen off screen
    bool hasPlayerFallenOffScreen() const;
    
    // Physics body management
    void activate();  // Create and activate physics for all entities
    
    // Box2D conversion constants and functions
    static constexpr float PIXELS_PER_METER = 10.0f;
    
    static constexpr inline float pixelsToMeters(float pixels) {
        return pixels / PIXELS_PER_METER;
    }
    
    static constexpr inline float metersToPixels(float meters) {
        return meters * PIXELS_PER_METER;
    }
    
    static constexpr inline float metersPerPixel() {
        return 1.0f / PIXELS_PER_METER;
    }
    
    // Physics constants
    static constexpr float GRAVITY = 9.0f;  // Gravity in meters/second²
    
private:
    entt::registry& registry_;
    b2WorldId worldId_;
    
    static constexpr float SCREEN_HEIGHT = 600.0f;
    static constexpr float DEATH_THRESHOLD = SCREEN_HEIGHT + 200.0f;
};
