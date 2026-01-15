#include "game.h"
#include <SDL3/SDL.h>
#include <random>

bool Game::init(SDL_Renderer* renderer) {
    renderer_ = renderer;
    
    // Create Box2D world with gravity
    b2WorldDef worldDef = b2DefaultWorldDef();
    worldDef.gravity = {0.0f, PhysicsSystem::GRAVITY};  // Gravity pointing down (positive Y is down in our coordinate system)
    worldId_ = b2CreateWorld(&worldDef);
    
    // Create systems (order matters!)
    entityFactory_ = std::make_unique<EntityFactory>(registry_);
    inputSystem_ = std::make_unique<InputSystem>();
    movementSystem_ = std::make_unique<MovementSystem>(registry_);
    platformSystem_ = std::make_unique<PlatformSystem>(registry_, entityFactory_.get());
    physicsSystem_ = std::make_unique<PhysicsSystem>(registry_, worldId_);
    renderSystem_ = std::make_unique<RenderSystem>(registry_, renderer_);
    
    // Initialize platforms first
    platformSystem_->initialize();
    
    // Spawn entities using factory
    playerEntity_ = entityFactory_->spawnPlayer(100.0f, 500.0f);
    entityFactory_->spawnGround();
    scoreEntity_ = entityFactory_->spawnScore();
    
    // Generate initial clouds (near top of screen and above)
    highestCloudY_ = 200.0f;  // Start near top of screen
    for (int i = 0; i < 20; ++i) {
        float cloudX = rand() % (800 + 200) - 100;  // -100 to 900
        float cloudY = -(rand() % 800);  // Random height from 0 to -800 (above and near screen top)
        float cloudWidth = 60.0f + rand() % 120;  // 60 to 180 pixels
        float cloudHeight = 30.0f + rand() % 50;  // 30 to 80 pixels
        entityFactory_->spawnCloud(cloudX, cloudY, cloudWidth, cloudHeight);
    }
    
    // Position player on ground next to first platform
    auto platformView = registry_.view<Components::Platform, Components::Position, Components::Renderable>();
    for (auto platformEntity : platformView) {
        const auto& platform = platformView.get<Components::Platform>(platformEntity);
        if (platform.index == 0) {
            const auto& platformPos = platformView.get<Components::Position>(platformEntity);
            const auto& platformRenderable = platformView.get<Components::Renderable>(platformEntity);
            
            auto& playerPos = registry_.get<Components::Position>(playerEntity_);
            auto& playerRenderable = registry_.get<Components::Renderable>(playerEntity_);
            auto& player = registry_.get<Components::Player>(playerEntity_);
            
            // Position player on ground, to the left of first platform
            playerPos.x = platformPos.x - playerRenderable.width - 50.0f;  // 50 pixels to the left
            playerPos.y = 1000.0f - playerRenderable.height;  // On ground
            player.currentPlatformIndex = -1;  // Not on a platform yet
            
            // Face the first platform (to the right)
            player.facing = Components::Direction::Right;
            
            break;
        }
    }
    
    // Note: Physics bodies are created only when player dies (on demand)
    // This ensures all platforms, including dynamically generated ones, get physics bodies
    
    gameState_ = GameState::Playing;
    
    SDL_Log("Game initialized successfully");
    return true;
}

void Game::handleEvent(const SDL_Event& event) {
    if (gameState_ == GameState::Playing) {
        inputSystem_->processEvent(event);
        
        // Check for R key to reset when game over
        if (event.type == SDL_EVENT_KEY_DOWN && event.key.key == SDLK_R) {
            reset();
        }
    } else if (gameState_ == GameState::GameOver) {
        // Allow reset in game over state
        if (event.type == SDL_EVENT_KEY_DOWN && event.key.key == SDLK_R) {
            reset();
        }
    }
}

void Game::update(float deltaTime) {
    if (gameState_ == GameState::Playing) {
        // Update movement based on input
        movementSystem_->update(*inputSystem_);
        
        // Reset input after processing
        inputSystem_->reset();
        
        // Get player's current platform index for platform management
        auto playerView = registry_.view<Components::Player>();
        int currentPlatformIndex = 0;
        for (auto entity : playerView) {
            const auto& player = playerView.get<Components::Player>(entity);
            currentPlatformIndex = player.currentPlatformIndex;
            break;
        }
        
        // Update platform generation and cleanup
        platformSystem_->update(currentPlatformIndex);
        
        // Generate clouds as camera moves up
        auto playerPosView = registry_.view<Components::Player, Components::Position>();
        for (auto entity : playerPosView) {
            const auto& playerPos = playerPosView.get<Components::Position>(entity);
            generateClouds(playerPos.y);
            break;
        }
        
        // Update physics (falling, etc.)
        physicsSystem_->update(deltaTime);
        
        // Update camera
        renderSystem_->updateCamera();
        
        // Update score
        updateScore();
        
        // Check for game over
        if (physicsSystem_->hasPlayerFallenOffScreen()) {
            gameState_ = GameState::GameOver;
            physicsSystem_->activate();  // Create and activate physics for all entities
            SDL_Log("GAME OVER! Final score: %d. Press R to restart.", getScoreValue());
        }
    } else if (gameState_ == GameState::GameOver) {
        // Continue simulating physics in game over state
        physicsSystem_->update(deltaTime);
        renderSystem_->updateCamera();
    }
}

void Game::render() {
    renderSystem_->render();
    
    // TODO: Render UI (score, game over message, etc.)
    // For now, score is logged to console
}

void Game::reset() {
    SDL_Log("Resetting game...");
    
    // Destroy Box2D world
    if (B2_IS_NON_NULL(worldId_)) {
        b2DestroyWorld(worldId_);
    }
    
    // Clear all entities
    registry_.clear();
    
    // Recreate Box2D world
    b2WorldDef worldDef = b2DefaultWorldDef();
    worldDef.gravity = {0.0f, PhysicsSystem::GRAVITY};
    worldId_ = b2CreateWorld(&worldDef);
    
    // Recreate physics system with new world
    physicsSystem_ = std::make_unique<PhysicsSystem>(registry_, worldId_);
    
    // Reinitialize platforms
    platformSystem_->initialize();
    
    // Spawn entities using factory
    playerEntity_ = entityFactory_->spawnPlayer(100.0f, 500.0f);
    entityFactory_->spawnGround();
    scoreEntity_ = entityFactory_->spawnScore();
    
    // Generate initial clouds
    highestCloudY_ = 1200.0f;
    for (int i = 0; i < 20; ++i) {
        float cloudX = rand() % (800 + 200) - 100;  // -100 to 900
        float cloudY = rand() % 2000;
        float cloudWidth = 60.0f + rand() % 120;
        float cloudHeight = 30.0f + rand() % 50;
        entityFactory_->spawnCloud(cloudX, cloudY, cloudWidth, cloudHeight);
    }
    
    // Position player on first platform
    auto platformView = registry_.view<Components::Platform, Components::Position, Components::Renderable>();
    for (auto platformEntity : platformView) {
        const auto& platform = platformView.get<Components::Platform>(platformEntity);
        if (platform.index == 0) {
            const auto& platformPos = platformView.get<Components::Position>(platformEntity);
            const auto& platformRenderable = platformView.get<Components::Renderable>(platformEntity);
            
            auto& playerPos = registry_.get<Components::Position>(playerEntity_);
            auto& playerRenderable = registry_.get<Components::Renderable>(playerEntity_);
            auto& player = registry_.get<Components::Player>(playerEntity_);
            
            playerPos.x = platformPos.x + (platformRenderable.width - playerRenderable.width) / 2.0f;
            playerPos.y = platformPos.y - playerRenderable.height;
            player.currentPlatformIndex = 0;
            
            break;
        }
    }
    
    // Note: Physics bodies are created only when player dies (on demand)
    // This ensures all platforms, including dynamically generated ones, get physics bodies
    
    gameState_ = GameState::Playing;
    
    SDL_Log("Game reset complete");
}

int Game::getScoreValue() const {
    if (scoreEntity_ == entt::null) return 0;
    
    const auto* score = registry_.try_get<Components::Score>(scoreEntity_);
    return score ? score->value : 0;
}

void Game::updateScore() {
    if (scoreEntity_ == entt::null) return;
    
    auto playerView = registry_.view<Components::Player>();
    for (auto entity : playerView) {
        const auto& player = playerView.get<Components::Player>(entity);
        
        auto& score = registry_.get<Components::Score>(scoreEntity_);
        // Score is based on highest platform reached
        if (player.currentPlatformIndex > score.value) {
            score.value = player.currentPlatformIndex;
            SDL_Log("Score: %d", score.value);
        }
        break;
    }
}

void Game::generateClouds(float currentCameraY) {
    // Generate clouds ahead of the camera
    const float CLOUD_GENERATION_DISTANCE = 1000.0f;  // Generate clouds 1000 pixels ahead
    
    while (highestCloudY_ > currentCameraY - CLOUD_GENERATION_DISTANCE) {
        float cloudX = rand() % (800 + 200) - 100;  // -100 to 900  // -100 to WINDOW_WIDTH+100
        float cloudY = highestCloudY_ - (rand() % 150 + 50);  // Random spacing
        float cloudWidth = 60.0f + rand() % 120;  // 60 to 180 pixels
        float cloudHeight = 30.0f + rand() % 50;  // 30 to 80 pixels
        
        entityFactory_->spawnCloud(cloudX, cloudY, cloudWidth, cloudHeight);
        
        highestCloudY_ = cloudY;
    }
    
    // Clean up clouds that are far below the camera
    auto cloudView = registry_.view<Components::Cloud, Components::Position>();
    std::vector<entt::entity> cloudsToDestroy;
    
    for (auto entity : cloudView) {
        const auto& pos = cloudView.get<Components::Position>(entity);
        if (pos.y > currentCameraY + 600 + 500) {  // 600 = window height
            cloudsToDestroy.push_back(entity);
        }
    }
    
    for (auto entity : cloudsToDestroy) {
        registry_.destroy(entity);
    }
}
