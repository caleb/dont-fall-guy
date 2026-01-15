#pragma once

#include <SDL3/SDL.h>
#include <entt/entt.hpp>
#include <box2d/box2d.h>
#include <memory>
#include "systems/input_system.h"
#include "systems/movement_system.h"
#include "systems/platform_system.h"
#include "systems/physics_system.h"
#include "systems/render_system.h"
#include "systems/entity_factory.h"
#include "components/components.h"

enum class GameState {
    Playing,
    GameOver
};

class Game {
public:
    Game() = default;
    ~Game() = default;
    
    // Initialize game systems and create initial entities
    bool init(SDL_Renderer* renderer);
    
    // Handle input events
    void handleEvent(const SDL_Event& event);
    
    // Update game logic
    void update(float deltaTime);
    
    // Render game
    void render();
    
    // Reset game to initial state
    void reset();
    
    // Get current game state
    GameState getState() const { return gameState_; }
    
    // Get current score
    int getScore() const { return getScoreValue(); }
    
private:
    entt::registry registry_;
    b2WorldId worldId_ = b2_nullWorldId;
    
    std::unique_ptr<InputSystem> inputSystem_;
    std::unique_ptr<MovementSystem> movementSystem_;
    std::unique_ptr<PlatformSystem> platformSystem_;
    std::unique_ptr<PhysicsSystem> physicsSystem_;
    std::unique_ptr<RenderSystem> renderSystem_;
    std::unique_ptr<EntityFactory> entityFactory_;
    
    SDL_Renderer* renderer_ = nullptr;
    GameState gameState_ = GameState::Playing;
    
    entt::entity playerEntity_ = entt::null;
    entt::entity scoreEntity_ = entt::null;
    
    float highestCloudY_ = 0.0f;  // Track highest cloud position for generation
    
    // Helper to get score value
    int getScoreValue() const;
    
    // Helper to update score
    void updateScore();
    
    // Helper to generate clouds
    void generateClouds(float currentCameraY);
};
