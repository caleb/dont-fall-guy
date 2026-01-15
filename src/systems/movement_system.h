#pragma once

#include <entt/entt.hpp>
#include "input_system.h"
#include "../components/components.h"

class MovementSystem {
public:
    explicit MovementSystem(entt::registry& registry);
    
    // Update player movement based on input
    void update(const InputSystem& input);
    
private:
    entt::registry& registry_;
    
    // Find platform entity by index
    entt::entity findPlatformByIndex(int index);
    
    // Handle move forward (S key)
    void handleMoveForward();
    
    // Handle turn and move backward (A key)
    void handleTurnAndMoveBackward();
};
