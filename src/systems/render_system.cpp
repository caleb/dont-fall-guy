#include "render_system.h"

RenderSystem::RenderSystem(entt::registry& registry, SDL_Renderer* renderer)
    : registry_(registry), renderer_(renderer) {
}

void RenderSystem::updateCamera() {
    // Find player position
    auto playerView = registry_.view<Components::Player, Components::Position>();
    
    for (auto entity : playerView) {
        const auto& playerPos = playerView.get<Components::Position>(entity);
        
        // Target camera position (keep player in left-center of screen)
        float targetCameraX = playerPos.x - PLAYER_SCREEN_X_OFFSET;
        float targetCameraY = playerPos.y - SCREEN_HEIGHT / 2.0f;
        
        // Smooth camera movement
        cameraX_ += (targetCameraX - cameraX_) * CAMERA_SMOOTHING;
        cameraY_ += (targetCameraY - cameraY_) * CAMERA_SMOOTHING;
        
        break;  // Only one player
    }
}

void RenderSystem::render() {
    // Clear screen with sky blue background
    SDL_SetRenderDrawColor(renderer_, 135, 206, 235, 255);  // Sky blue
    SDL_RenderClear(renderer_);
    
    // Render clouds first (background layer)
    auto cloudView = registry_.view<Components::Cloud, Components::Position, Components::Renderable>();
    for (auto entity : cloudView) {
        const auto& pos = cloudView.get<Components::Position>(entity);
        const auto& renderable = cloudView.get<Components::Renderable>(entity);
        
        // Apply camera offset
        SDL_FRect rect;
        rect.x = pos.x - cameraX_;
        rect.y = pos.y - cameraY_;
        rect.w = renderable.width;
        rect.h = renderable.height;
        
        // Simple culling
        if (rect.y + rect.h < 0 || rect.y > 600) {
            continue;
        }
        
        // Enable alpha blending for semi-transparency
        SDL_SetRenderDrawBlendMode(renderer_, SDL_BLENDMODE_BLEND);
        
        // Draw cloud as semi-transparent rectangle
        SDL_SetRenderDrawColor(renderer_, 
            renderable.color.r, 
            renderable.color.g, 
            renderable.color.b, 
            renderable.color.a);
        SDL_RenderFillRect(renderer_, &rect);
    }
    
    // Render ground
    auto groundView = registry_.view<Components::Ground, Components::Position, Components::Renderable>();
    for (auto entity : groundView) {
        const auto& pos = groundView.get<Components::Position>(entity);
        const auto& renderable = groundView.get<Components::Renderable>(entity);
        
        // Apply camera offset
        SDL_FRect rect;
        rect.x = pos.x - cameraX_;
        rect.y = pos.y - cameraY_;
        rect.w = renderable.width;
        rect.h = renderable.height;
        
        // Set color and draw
        SDL_SetRenderDrawColor(renderer_, 
                               renderable.color.r, 
                               renderable.color.g, 
                               renderable.color.b, 
                               renderable.color.a);
        SDL_RenderFillRect(renderer_, &rect);
    }
    
    // Render all platforms
    auto platformView = registry_.view<Components::Platform, Components::Position, Components::Renderable>();
    for (auto entity : platformView) {
        const auto& pos = platformView.get<Components::Position>(entity);
        const auto& renderable = platformView.get<Components::Renderable>(entity);
        const auto* rotation = registry_.try_get<Components::Rotation>(entity);
        
        // Apply camera offset
        SDL_FRect rect;
        rect.x = pos.x - cameraX_;
        rect.y = pos.y - cameraY_;
        rect.w = renderable.width;
        rect.h = renderable.height;
        
        // Set color
        SDL_SetRenderDrawColor(renderer_, 
                               renderable.color.r, 
                               renderable.color.g, 
                               renderable.color.b, 
                               renderable.color.a);
        
        // Draw rotated if rotation component exists
        if (rotation && rotation->angle != 0.0f) {
            // Render rotated rect using SDL_RenderGeometry
            float cx = rect.x + rect.w / 2.0f;
            float cy = rect.y + rect.h / 2.0f;
            float angle = rotation->angle;
            float cosA = SDL_cosf(angle);
            float sinA = SDL_sinf(angle);
            
            // Calculate rotated corners
            SDL_Vertex vertices[4];
            float hw = rect.w / 2.0f;
            float hh = rect.h / 2.0f;
            
            // Top-left
            float x = -hw, y = -hh;
            vertices[0].position.x = cx + x * cosA - y * sinA;
            vertices[0].position.y = cy + x * sinA + y * cosA;
            vertices[0].color = {renderable.color.r / 255.0f, renderable.color.g / 255.0f, renderable.color.b / 255.0f, renderable.color.a / 255.0f};
            
            // Top-right
            x = hw; y = -hh;
            vertices[1].position.x = cx + x * cosA - y * sinA;
            vertices[1].position.y = cy + x * sinA + y * cosA;
            vertices[1].color = {renderable.color.r / 255.0f, renderable.color.g / 255.0f, renderable.color.b / 255.0f, renderable.color.a / 255.0f};
            
            // Bottom-right
            x = hw; y = hh;
            vertices[2].position.x = cx + x * cosA - y * sinA;
            vertices[2].position.y = cy + x * sinA + y * cosA;
            vertices[2].color = {renderable.color.r / 255.0f, renderable.color.g / 255.0f, renderable.color.b / 255.0f, renderable.color.a / 255.0f};
            
            // Bottom-left
            x = -hw; y = hh;
            vertices[3].position.x = cx + x * cosA - y * sinA;
            vertices[3].position.y = cy + x * sinA + y * cosA;
            vertices[3].color = {renderable.color.r / 255.0f, renderable.color.g / 255.0f, renderable.color.b / 255.0f, renderable.color.a / 255.0f};
            
            int indices[] = {0, 1, 2, 0, 2, 3};
            SDL_RenderGeometry(renderer_, nullptr, vertices, 4, indices, 6);
        } else {
            SDL_RenderFillRect(renderer_, &rect);
        }
    }
    
    // Render player
    auto playerView = registry_.view<Components::Player, Components::Position, Components::Renderable>();
    for (auto entity : playerView) {
        const auto& player = playerView.get<Components::Player>(entity);
        const auto& pos = playerView.get<Components::Position>(entity);
        const auto& renderable = playerView.get<Components::Renderable>(entity);
        const auto* rotation = registry_.try_get<Components::Rotation>(entity);
        
        // Apply camera offset
        SDL_FRect rect;
        rect.x = pos.x - cameraX_;
        rect.y = pos.y - cameraY_;
        rect.w = renderable.width;
        rect.h = renderable.height;
        
        // Change color based on player state
        SDL_Color color = renderable.color;
        if (player.state == Components::PlayerState::Falling || 
            player.state == Components::PlayerState::Dead) {
            color = {255, 0, 0, 255};  // Red when falling
        }
        
        SDL_SetRenderDrawColor(renderer_, color.r, color.g, color.b, color.a);
        
        // Draw rotated if rotation component exists
        if (rotation && rotation->angle != 0.0f) {
            // Render rotated rect using SDL_RenderGeometry
            float cx = rect.x + rect.w / 2.0f;
            float cy = rect.y + rect.h / 2.0f;
            float angle = rotation->angle;
            float cosA = SDL_cosf(angle);
            float sinA = SDL_sinf(angle);
            
            // Calculate rotated corners
            SDL_Vertex vertices[4];
            float hw = rect.w / 2.0f;
            float hh = rect.h / 2.0f;
            
            // Top-left
            float x = -hw, y = -hh;
            vertices[0].position.x = cx + x * cosA - y * sinA;
            vertices[0].position.y = cy + x * sinA + y * cosA;
            vertices[0].color = {color.r / 255.0f, color.g / 255.0f, color.b / 255.0f, color.a / 255.0f};
            
            // Top-right
            x = hw; y = -hh;
            vertices[1].position.x = cx + x * cosA - y * sinA;
            vertices[1].position.y = cy + x * sinA + y * cosA;
            vertices[1].color = {color.r / 255.0f, color.g / 255.0f, color.b / 255.0f, color.a / 255.0f};
            
            // Bottom-right
            x = hw; y = hh;
            vertices[2].position.x = cx + x * cosA - y * sinA;
            vertices[2].position.y = cy + x * sinA + y * cosA;
            vertices[2].color = {color.r / 255.0f, color.g / 255.0f, color.b / 255.0f, color.a / 255.0f};
            
            // Bottom-left
            x = -hw; y = hh;
            vertices[3].position.x = cx + x * cosA - y * sinA;
            vertices[3].position.y = cy + x * sinA + y * cosA;
            vertices[3].color = {color.r / 255.0f, color.g / 255.0f, color.b / 255.0f, color.a / 255.0f};
            
            int indices[] = {0, 1, 2, 0, 2, 3};
            SDL_RenderGeometry(renderer_, nullptr, vertices, 4, indices, 6);
        } else {
            SDL_RenderFillRect(renderer_, &rect);
        }
        
        // Draw facing direction indicator (small arrow)
        SDL_SetRenderDrawColor(renderer_, 255, 255, 255, 255);
        if (player.facing == Components::Direction::Right) {
            // Draw right arrow
            SDL_FRect arrow;
            arrow.x = rect.x + rect.w;
            arrow.y = rect.y + rect.h / 2.0f - 2.0f;
            arrow.w = 10.0f;
            arrow.h = 4.0f;
            SDL_RenderFillRect(renderer_, &arrow);
        } else {
            // Draw left arrow
            SDL_FRect arrow;
            arrow.x = rect.x - 10.0f;
            arrow.y = rect.y + rect.h / 2.0f - 2.0f;
            arrow.w = 10.0f;
            arrow.h = 4.0f;
            SDL_RenderFillRect(renderer_, &arrow);
        }
    }
    
    // Present the rendered frame
    SDL_RenderPresent(renderer_);
}
