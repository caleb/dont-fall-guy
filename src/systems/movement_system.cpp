#include "movement_system.h"
#include "physics_system.h"
#include <SDL3/SDL.h>
#include <box2d/box2d.h>

MovementSystem::MovementSystem(entt::registry& registry)
    : registry_(registry) {
}

void MovementSystem::update(const InputSystem& input) {
    if (input.shouldMoveForward()) {
        handleMoveForward();
    }
    
    if (input.shouldTurnAndMoveBackward()) {
        handleTurnAndMoveBackward();
    }
}

entt::entity MovementSystem::findPlatformByIndex(int index) {
    auto view = registry_.view<Components::Platform, Components::Position>();
    
    for (auto entity : view) {
        const auto& platform = view.get<Components::Platform>(entity);
        if (platform.index == index) {
            return entity;
        }
    }
    
    return entt::null;
}

void MovementSystem::handleMoveForward() {
    auto playerView = registry_.view<Components::Player, Components::Position>();
    
    for (auto playerEntity : playerView) {
        auto& player = playerView.get<Components::Player>(playerEntity);
        auto& playerPos = playerView.get<Components::Position>(playerEntity);
        
        // Only process if player is idle
        if (player.state != Components::PlayerState::Idle) {
            continue;
        }
        
        // Always move to next higher platform (never move down)
        int targetIndex = player.currentPlatformIndex + 1;
        
        // Find the target platform
        entt::entity targetPlatform = findPlatformByIndex(targetIndex);
        
        if (targetPlatform != entt::null) {
            // Platform exists - check if it's in the direction we're facing
            const auto& targetPos = registry_.get<Components::Position>(targetPlatform);
            
            // Check if platform is in front of us based on facing direction
            bool platformIsInFront = false;
            if (player.facing == Components::Direction::Right) {
                platformIsInFront = (targetPos.x > playerPos.x);
            } else {
                platformIsInFront = (targetPos.x < playerPos.x);
            }
            
            if (platformIsInFront) {
                // Platform is in the correct direction - teleport player to it
                const auto& targetRenderable = registry_.get<Components::Renderable>(targetPlatform);
                const auto& playerRenderable = registry_.get<Components::Renderable>(playerEntity);
                
                // Position player on top of platform (centered)
                playerPos.x = targetPos.x + (targetRenderable.width - playerRenderable.width) / 2.0f;
                playerPos.y = targetPos.y - playerRenderable.height;
                
                // Sync position to Box2D body if it exists
                if (registry_.all_of<Components::PhysicsBody>(playerEntity)) {
                    auto& physicsBody = registry_.get<Components::PhysicsBody>(playerEntity);
                    if (B2_IS_NON_NULL(physicsBody.bodyId)) {
                        // Box2D uses center, Position is top-left, so add half width/height
                        b2Body_SetTransform(physicsBody.bodyId, 
                            {PhysicsSystem::pixelsToMeters(playerPos.x + playerRenderable.width * 0.5f), 
                             PhysicsSystem::pixelsToMeters(playerPos.y + playerRenderable.height * 0.5f)}, 
                            b2Body_GetRotation(physicsBody.bodyId));
                    }
                }
                
                // Update player's current platform index
                player.currentPlatformIndex = targetIndex;
                
                SDL_Log("Player moved forward to platform %d", targetIndex);
            } else {
                // Platform exists but is behind us
                if (player.currentPlatformIndex == -1) {
                    // On ground - do nothing (wrong direction)
                    SDL_Log("Platform is behind - ignoring input (on ground)");
                } else {
                    // On a platform - player dies for wrong move
                    player.state = Components::PlayerState::Dead;
                    SDL_Log("Platform is behind - player died (wrong move)");
                }
            }
        } else {
            // No platform
            if (player.currentPlatformIndex == -1) {
                // On ground - do nothing (wrong direction)
                SDL_Log("No platform ahead - ignoring input (on ground)");
            } else {
                // On a platform - player dies for wrong move
                player.state = Components::PlayerState::Dead;
                SDL_Log("No platform ahead - player died (wrong move)");
            }
        }
    }
}

void MovementSystem::handleTurnAndMoveBackward() {
    auto playerView = registry_.view<Components::Player, Components::Position>();
    
    for (auto playerEntity : playerView) {
        auto& player = playerView.get<Components::Player>(playerEntity);
        auto& playerPos = playerView.get<Components::Position>(playerEntity);
        
        // Only process if player is idle
        if (player.state != Components::PlayerState::Idle) {
            continue;
        }
        
        // Store original facing direction before flipping
        Components::Direction originalFacing = player.facing;
        
        // Flip direction
        player.facing = (player.facing == Components::Direction::Right) 
            ? Components::Direction::Left 
            : Components::Direction::Right;
        
        SDL_Log("Player turned to face %s", 
                player.facing == Components::Direction::Right ? "RIGHT" : "LEFT");
        
        // Always move to next higher platform (turn around and continue upward)
        int targetIndex = player.currentPlatformIndex + 1;
        
        // Find the target platform
        entt::entity targetPlatform = findPlatformByIndex(targetIndex);
        
        if (targetPlatform != entt::null) {
            // Platform exists - check if it was behind us (before we turned)
            const auto& targetPos = registry_.get<Components::Position>(targetPlatform);
            
            // Check if platform was behind us based on original facing direction
            bool platformWasBehind = false;
            if (originalFacing == Components::Direction::Right) {
                platformWasBehind = (targetPos.x < playerPos.x);
            } else {
                platformWasBehind = (targetPos.x > playerPos.x);
            }
            
            if (platformWasBehind) {
                // Platform was behind us - teleport player to it
                const auto& targetRenderable = registry_.get<Components::Renderable>(targetPlatform);
                const auto& playerRenderable = registry_.get<Components::Renderable>(playerEntity);
                
                // Position player on top of platform (centered)
                playerPos.x = targetPos.x + (targetRenderable.width - playerRenderable.width) / 2.0f;
                playerPos.y = targetPos.y - playerRenderable.height;
                
                // Sync position to Box2D body if it exists
                if (registry_.all_of<Components::PhysicsBody>(playerEntity)) {
                    auto& physicsBody = registry_.get<Components::PhysicsBody>(playerEntity);
                    if (B2_IS_NON_NULL(physicsBody.bodyId)) {
                        // Box2D uses center, Position is top-left, so add half width/height
                        b2Body_SetTransform(physicsBody.bodyId, 
                            {PhysicsSystem::pixelsToMeters(playerPos.x + playerRenderable.width * 0.5f), 
                             PhysicsSystem::pixelsToMeters(playerPos.y + playerRenderable.height * 0.5f)}, 
                            b2Body_GetRotation(physicsBody.bodyId));
                    }
                }
                
                // Update player's current platform index
                player.currentPlatformIndex = targetIndex;
                
                SDL_Log("Player turned and moved to platform %d", targetIndex);
            } else {
                // Platform exists but is in front (not behind)
                player.facing = originalFacing;  // Restore original facing
                if (player.currentPlatformIndex == -1) {
                    // On ground - do nothing (wrong direction)
                    SDL_Log("Platform is in front - ignoring input (on ground)");
                } else {
                    // On a platform - player dies for wrong move
                    player.state = Components::PlayerState::Dead;
                    SDL_Log("Platform is in front - player died (wrong move)");
                }
            }
        } else {
            // No platform
            player.facing = originalFacing;  // Restore original facing
            if (player.currentPlatformIndex == -1) {
                // On ground - do nothing (wrong direction)
                SDL_Log("No platform behind - ignoring input (on ground)");
            } else {
                // On a platform - player dies for wrong move
                player.state = Components::PlayerState::Dead;
                SDL_Log("No platform behind - player died (wrong move)");
            }
        }
    }
}
