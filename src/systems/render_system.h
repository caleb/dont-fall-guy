#pragma once

#include <SDL3/SDL.h>
#include <entt/entt.hpp>
#include "../components/components.h"

class RenderSystem {
public:
    RenderSystem(entt::registry& registry, SDL_Renderer* renderer);
    
    // Render all entities
    void render();
    
    // Update camera to follow player
    void updateCamera();
    
private:
    entt::registry& registry_;
    SDL_Renderer* renderer_;
    
    float cameraX_ = 0.0f;
    float cameraY_ = 0.0f;
    
    static constexpr float CAMERA_SMOOTHING = 0.1f;
    static constexpr float SCREEN_WIDTH = 800.0f;
    static constexpr float SCREEN_HEIGHT = 600.0f;
    static constexpr float PLAYER_SCREEN_X_OFFSET = 200.0f;  // Keep player left of center
};
