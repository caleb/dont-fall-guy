#pragma once

#include <entt/entt.hpp>
#include "../components/components.h"

class EntityFactory {
public:
    EntityFactory(entt::registry& registry);
    
    // Spawn entities
    entt::entity spawnPlayer(float x, float y);
    entt::entity spawnPlatform(float x, float y, int index);
    entt::entity spawnGround();
    entt::entity spawnScore();
    entt::entity spawnCloud(float x, float y, float width, float height);
    
private:
    entt::registry& registry_;
};
