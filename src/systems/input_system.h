#pragma once

#include <SDL3/SDL.h>

class InputSystem {
public:
    InputSystem() = default;
    
    // Process SDL events
    void processEvent(const SDL_Event& event);
    
    // Check if move forward was requested (S key)
    bool shouldMoveForward() const { return moveForward_; }
    
    // Check if turn and move backward was requested (A key)
    bool shouldTurnAndMoveBackward() const { return turnAndMoveBackward_; }
    
    // Reset input flags (call after processing)
    void reset();
    
private:
    bool moveForward_ = false;
    bool turnAndMoveBackward_ = false;
};
