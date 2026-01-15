#pragma once

#include <entt/entt.hpp>
#include <random>
#include "../components/components.h"

class EntityFactory;

class PlatformSystem {
public:
    explicit PlatformSystem(entt::registry& registry, EntityFactory* entityFactory = nullptr);
    
    // Initialize starting platforms
    void initialize();
    
    // Update platform generation and cleanup
    void update(int currentPlayerPlatformIndex);
    
    // Get the highest platform index currently in the registry
    int getHighestPlatformIndex() const;
    
private:
    entt::registry& registry_;
    EntityFactory* entityFactory_;  // Not owned
    std::mt19937 rng_;
    std::uniform_real_distribution<float> horizontalDist_;
    std::uniform_real_distribution<float> verticalDist_;
    std::uniform_int_distribution<int> directionDist_;
    
    int highestPlatformIndex_ = -1;
    
    // Platform constants
    static constexpr float PLATFORM_WIDTH = 80.0f;
    static constexpr float PLATFORM_HEIGHT = 20.0f;
    static constexpr float MIN_HORIZONTAL_SPACING = 100.0f;
    static constexpr float MAX_HORIZONTAL_SPACING = 150.0f;
    static constexpr float MIN_VERTICAL_SPACING = 80.0f;
    static constexpr float MAX_VERTICAL_SPACING = 120.0f;
    static constexpr int PLATFORMS_AHEAD = 7;
    static constexpr int PLATFORMS_BEHIND_TO_KEEP = 10;
    
    // Create a platform at specific position
    entt::entity createPlatform(float x, float y, int index);
    
    // Generate next platform based on last platform position
    void generateNextPlatform();
    
    // Remove platforms that are too far behind the player
    void cleanupOldPlatforms(int playerPlatformIndex);
};
