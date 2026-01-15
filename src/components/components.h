#pragma once

#include <SDL3/SDL.h>
#include <box2d/box2d.h>

namespace Components {

// Position component - x, y coordinates
struct Position {
    float x = 0.0f;
    float y = 0.0f;
};

struct Rotation {
    float angle = 0.0f;  // Rotation angle in radians
};

// Velocity component - for falling animation
struct Velocity {
    float vx = 0.0f;
    float vy = 0.0f;
};

// Player direction enum
enum class Direction {
    Left,
    Right
};

// Player state enum
enum class PlayerState {
    Idle,
    Falling,
    Dead
};

// Player component
struct Player {
    Direction facing = Direction::Right;
    int currentPlatformIndex = 0;
    PlayerState state = PlayerState::Idle;
};

// Platform component - tracks platform position in sequence
struct Platform {
    int index = 0;  // Position in the platform sequence
};

// Renderable component - visual representation
struct Renderable {
    SDL_Color color = {255, 255, 255, 255};
    float width = 50.0f;
    float height = 20.0f;
};

// Falling component - marks entity as falling (for death animation)
struct Falling {
    float fallSpeed = 0.0f;
};

// Box2D Physics Body component
struct PhysicsBody {
    b2BodyId bodyId = b2_nullBodyId;
    b2ShapeId shapeId = b2_nullShapeId;
    bool isActive = false;  // Whether physics simulation is active
    b2BodyType bodyType = b2_dynamicBody;  // Body type (static, kinematic, dynamic)
    float restitution = 0.3f;  // Bounciness (0.0 = no bounce, 1.0 = perfect bounce)
    float friction = 0.3f;  // Friction (0.0 = ice, 1.0 = rubber)
    bool isSensor = false;  // Whether the shape is a sensor (no collision response)
};

// Ground component - tag for ground entity
struct Ground {
};

// Score component
struct Score {
    int value = 0;
};

// Cloud component - tag for background cloud entities
struct Cloud {
};

} // namespace Components
