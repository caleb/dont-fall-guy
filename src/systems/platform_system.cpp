#include "platform_system.h"
#include "entity_factory.h"
#include <SDL3/SDL.h>

PlatformSystem::PlatformSystem(entt::registry& registry, EntityFactory* entityFactory)
    : registry_(registry),
      entityFactory_(entityFactory),
      rng_(std::random_device{}()),
      horizontalDist_(MIN_HORIZONTAL_SPACING, MAX_HORIZONTAL_SPACING),
      verticalDist_(MIN_VERTICAL_SPACING, MAX_VERTICAL_SPACING),
      directionDist_(0, 1) {
}

void PlatformSystem::initialize() {
    // Clear any existing platforms
    auto view = registry_.view<Components::Platform>();
    registry_.destroy(view.begin(), view.end());
    
    // Starting position - just above the ground (ground is at y=1000)
    float startX = 100.0f;
    float startY = 950.0f;  // 50 pixels above ground
    
    // Create initial platforms in a staircase pattern
    highestPlatformIndex_ = -1;
    
    for (int i = 0; i < PLATFORMS_AHEAD; ++i) {
        createPlatform(startX, startY, i);
        
        // Alternate left and right for initial platforms
        bool goRight = (i % 2 == 0);
        float horizontalOffset = horizontalDist_(rng_);
        float verticalOffset = verticalDist_(rng_);
        
        startX += goRight ? horizontalOffset : -horizontalOffset;
        startY -= verticalOffset;  // Go up
        
        highestPlatformIndex_ = i;
    }
    
    SDL_Log("Initialized %d platforms", PLATFORMS_AHEAD);
}

void PlatformSystem::update(int currentPlayerPlatformIndex) {
    // Generate platforms ahead if needed
    while (highestPlatformIndex_ < currentPlayerPlatformIndex + PLATFORMS_AHEAD) {
        generateNextPlatform();
    }
    
    // Cleanup old platforms behind the player
    cleanupOldPlatforms(currentPlayerPlatformIndex);
}

int PlatformSystem::getHighestPlatformIndex() const {
    return highestPlatformIndex_;
}

entt::entity PlatformSystem::createPlatform(float x, float y, int index) {
    // Use EntityFactory if available (which adds PhysicsBody component)
    if (entityFactory_) {
        return entityFactory_->spawnPlatform(x, y, index);
    }
    
    // Fallback: create manually (for backward compatibility)
    auto entity = registry_.create();
    
    registry_.emplace<Components::Position>(entity, Components::Position{x, y});
    registry_.emplace<Components::Platform>(entity, Components::Platform{index});
    registry_.emplace<Components::Renderable>(entity, Components::Renderable{
        {34, 139, 34, 255},  // Green color
        PLATFORM_WIDTH,
        PLATFORM_HEIGHT
    });
    
    return entity;
}

void PlatformSystem::generateNextPlatform() {
    // Find the last platform (highest index)
    auto view = registry_.view<Components::Platform, Components::Position>();
    
    float lastX = 0.0f;
    float lastY = 0.0f;
    int lastIndex = -1;
    
    for (auto entity : view) {
        const auto& platform = view.get<Components::Platform>(entity);
        if (platform.index == highestPlatformIndex_) {
            const auto& pos = view.get<Components::Position>(entity);
            lastX = pos.x;
            lastY = pos.y;
            lastIndex = platform.index;
            break;
        }
    }
    
    if (lastIndex == -1) {
        SDL_Log("Warning: Could not find last platform for generation");
        return;
    }
    
    // Generate random direction (0 = left, 1 = right)
    bool goRight = (directionDist_(rng_) == 1);
    
    // Calculate offsets
    float horizontalOffset = horizontalDist_(rng_);
    float verticalOffset = verticalDist_(rng_);
    
    // Apply direction
    float newX = lastX + (goRight ? horizontalOffset : -horizontalOffset);
    float newY = lastY - verticalOffset;  // Always go up
    
    // Create new platform
    int newIndex = lastIndex + 1;
    createPlatform(newX, newY, newIndex);
    highestPlatformIndex_ = newIndex;
    
    SDL_Log("Generated platform %d at (%.1f, %.1f) - direction: %s", 
            newIndex, newX, newY, goRight ? "RIGHT" : "LEFT");
}

void PlatformSystem::cleanupOldPlatforms(int playerPlatformIndex) {
    int minIndexToKeep = playerPlatformIndex - PLATFORMS_BEHIND_TO_KEEP;
    
    auto view = registry_.view<Components::Platform>();
    
    // Collect platforms to remove
    std::vector<entt::entity> toRemove;
    for (auto entity : view) {
        const auto& platform = view.get<Components::Platform>(entity);
        if (platform.index < minIndexToKeep) {
            toRemove.push_back(entity);
        }
    }
    
    // Remove old platforms
    for (auto entity : toRemove) {
        const auto& platform = registry_.get<Components::Platform>(entity);
        SDL_Log("Removing old platform %d", platform.index);
        registry_.destroy(entity);
    }
}
