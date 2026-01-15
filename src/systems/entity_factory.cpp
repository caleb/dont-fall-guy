#include "entity_factory.h"

EntityFactory::EntityFactory(entt::registry& registry)
    : registry_(registry) {
}

entt::entity EntityFactory::spawnPlayer(float x, float y) {
    auto entity = registry_.create();
    
    // Player component
    registry_.emplace<Components::Player>(entity, Components::Player{
        Components::Direction::Right,
        0,  // Start on platform 0
        Components::PlayerState::Idle
    });
    
    // Position
    registry_.emplace<Components::Position>(entity, Components::Position{x, y});
    
    // Renderable
    registry_.emplace<Components::Renderable>(entity, Components::Renderable{
        {0, 255, 255, 255},  // Cyan color
        30.0f,  // width
        40.0f   // height
    });
    registry_.emplace<Components::Rotation>(entity, Components::Rotation{0.0f});
    
    // Physics body component (body will be created by PhysicsSystem when needed)
    registry_.emplace<Components::PhysicsBody>(entity, Components::PhysicsBody{
        b2_nullBodyId,
        b2_nullShapeId,
        false,              // Not active yet
        b2_dynamicBody,     // Dynamic body type
        0.8f,               // High bounce for player
        0.5f,               // Medium friction
        false               // Solid (not sensor)
    });
    
    return entity;
}

entt::entity EntityFactory::spawnPlatform(float x, float y, int index) {
    auto entity = registry_.create();
    
    registry_.emplace<Components::Position>(entity, Components::Position{x, y});
    registry_.emplace<Components::Platform>(entity, Components::Platform{index});
    registry_.emplace<Components::Renderable>(entity, Components::Renderable{
        {34, 139, 34, 255},  // Green color
        80.0f,   // width
        20.0f    // height
    });
    registry_.emplace<Components::Rotation>(entity, Components::Rotation{0.0f});
    
    // Physics body component (body will be created by PhysicsSystem when needed)
    registry_.emplace<Components::PhysicsBody>(entity, Components::PhysicsBody{
        b2_nullBodyId,
        b2_nullShapeId,
        false,              // Not active yet
        b2_dynamicBody,     // Dynamic body type
        0.2f,               // Low bounce for platforms
        0.5f,               // Medium friction
        true                // Sensor (pass through) initially
    });
    
    return entity;
}

entt::entity EntityFactory::spawnGround() {
    auto entity = registry_.create();
    
    // Ground spans entire screen width and extends down to fill the bottom
    constexpr float GROUND_Y = 1000.0f;  // Top of ground
    constexpr float GROUND_WIDTH = 10000.0f;  // Very wide to cover all camera positions
    constexpr float GROUND_HEIGHT = 2000.0f;  // Tall enough to always reach bottom of screen
    
    registry_.emplace<Components::Position>(entity, Components::Position{-5000.0f, GROUND_Y});
    registry_.emplace<Components::Renderable>(entity, Components::Renderable{
        {139, 69, 19, 255},  // Brown color
        GROUND_WIDTH,
        GROUND_HEIGHT
    });
    registry_.emplace<Components::Ground>(entity);
    
    // Physics body component (body will be created by PhysicsSystem when needed)
    registry_.emplace<Components::PhysicsBody>(entity, Components::PhysicsBody{
        b2_nullBodyId,
        b2_nullShapeId,
        false,              // Not active (ground is static)
        b2_staticBody,      // Static body type
        0.0f,               // No bounce for ground
        0.8f,               // High friction to stop sliding
        false               // Solid (not sensor)
    });
    
    return entity;
}

entt::entity EntityFactory::spawnScore() {
    auto entity = registry_.create();
    registry_.emplace<Components::Score>(entity, Components::Score{0});
    return entity;
}

entt::entity EntityFactory::spawnCloud(float x, float y, float width, float height) {
    entt::entity cloudEntity = registry_.create();
    
    // Random transparency between 100 and 200 (more variation in cloud opacity)
    uint8_t alpha = 100 + rand() % 101;  // 100 to 200
    
    registry_.emplace<Components::Position>(cloudEntity, Components::Position{x, y});
    registry_.emplace<Components::Renderable>(cloudEntity, Components::Renderable{
        {255, 255, 255, alpha},  // Semi-transparent white with random alpha
        width,
        height
    });
    registry_.emplace<Components::Cloud>(cloudEntity);
    
    return cloudEntity;
}
