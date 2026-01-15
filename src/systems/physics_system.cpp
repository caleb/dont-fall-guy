#include "physics_system.h"
#include <SDL3/SDL.h>
#include <random>

PhysicsSystem::PhysicsSystem(entt::registry& registry, b2WorldId worldId)
    : registry_(registry), worldId_(worldId) {
}

void PhysicsSystem::update(float deltaTime) {
    (void)deltaTime;  // Unused - we use fixed timestep
    
    // Step the Box2D world
    if (B2_IS_NON_NULL(worldId_)) {
        // Use fixed timestep for stability
        constexpr float timeStep = 1.0f / 60.0f;
        constexpr int subStepCount = 4;
        
        b2World_Step(worldId_, timeStep, subStepCount);
        
        // Find the ground's top surface for ejection checks
        float groundSurfaceY = 1000.0f;  // Default ground position
        auto groundView = registry_.view<Components::Ground, Components::Position>();
        for (auto groundEntity : groundView) {
            auto& groundPos = groundView.get<Components::Position>(groundEntity);
            groundSurfaceY = groundPos.y;
            break;  // Only one ground
        }
        
        // Sync Box2D positions back to ECS Position components
        auto physicsView = registry_.view<Components::PhysicsBody, Components::Position, Components::Renderable>();
        
        for (auto entity : physicsView) {
            auto& physicsBody = physicsView.get<Components::PhysicsBody>(entity);
            auto& position = physicsView.get<Components::Position>(entity);
            auto& renderable = physicsView.get<Components::Renderable>(entity);
            
            // Only sync if physics is active for this body
            if (physicsBody.isActive && B2_IS_NON_NULL(physicsBody.bodyId)) {
                b2Vec2 bodyPos = b2Body_GetPosition(physicsBody.bodyId);
                b2Rot bodyRot = b2Body_GetRotation(physicsBody.bodyId);
                
                // Convert from meters back to pixels
                // Box2D position is center, Position component is top-left, so subtract half width/height
                position.x = PhysicsSystem::metersToPixels(bodyPos.x) - renderable.width * 0.5f;
                position.y = PhysicsSystem::metersToPixels(bodyPos.y) - renderable.height * 0.5f;
                
                // Sync rotation to Rotation component if it exists
                if (registry_.all_of<Components::Rotation>(entity)) {
                    auto& rotation = registry_.get<Components::Rotation>(entity);
                    rotation.angle = b2Rot_GetAngle(bodyRot);
                }
                
                // Eject from ground if entity is below surface
                if (!registry_.all_of<Components::Ground>(entity)) {
                    float bottomY = position.y + renderable.height;
                    if (bottomY > groundSurfaceY) {
                        // Entity is below ground - eject it upwards
                        float correction = bottomY - groundSurfaceY;
                        position.y -= correction;
                        
                        // Update Box2D body position
                        b2Body_SetTransform(
                            physicsBody.bodyId,
                            {pixelsToMeters(position.x + renderable.width * 0.5f),
                             pixelsToMeters(position.y + renderable.height * 0.5f)},
                            b2Body_GetRotation(physicsBody.bodyId)
                        );
                        
                        // Also zero out downward velocity to prevent further sinking
                        b2Vec2 velocity = b2Body_GetLinearVelocity(physicsBody.bodyId);
                        if (velocity.y > 0.0f) {  // Moving downward (positive Y)
                            velocity.y = 0.0f;
                            b2Body_SetLinearVelocity(physicsBody.bodyId, velocity);
                        }
                    }
                }
            }
        }
    }
}

bool PhysicsSystem::hasPlayerFallenOffScreen() const {
    // Check if player is dead
    auto view = registry_.view<Components::Player>();
    for (auto entity : view) {
        const auto& player = view.get<Components::Player>(entity);
        if (player.state == Components::PlayerState::Dead) {
            return true;
        }
    }
    return false;
}

void PhysicsSystem::activate() {
    // Iterate through all entities with PhysicsBody component
    auto view = registry_.view<Components::PhysicsBody, Components::Position, Components::Renderable>();
    
    // Random number generator for angular velocity
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_real_distribution<float> platformRotationDist(-2.0f, 2.0f);  // Slight rotation
    std::uniform_real_distribution<float> playerRotationDist(-4.0f, 4.0f);    // More rotation
    
    for (auto entity : view) {
        auto& physicsBody = view.get<Components::PhysicsBody>(entity);
        auto& pos = view.get<Components::Position>(entity);
        auto& renderable = view.get<Components::Renderable>(entity);
        
        // Create Box2D body if it doesn't exist yet
        if (B2_IS_NULL(physicsBody.bodyId)) {
            // Create body using properties from PhysicsBody component
            b2BodyDef bodyDef = b2DefaultBodyDef();
            bodyDef.type = physicsBody.bodyType;
            bodyDef.position = {
                pixelsToMeters(pos.x + renderable.width * 0.5f),
                pixelsToMeters(pos.y + renderable.height * 0.5f)
            };
            bodyDef.gravityScale = 0.0f;  // Will be set to 1.0 below
            
            physicsBody.bodyId = b2CreateBody(worldId_, &bodyDef);
            
            // Create shape using properties from PhysicsBody component
            b2Polygon box = b2MakeBox(
                pixelsToMeters(renderable.width * 0.5f),
                pixelsToMeters(renderable.height * 0.5f)
            );
            
            b2ShapeDef shapeDef = b2DefaultShapeDef();
            shapeDef.density = 1.0f;
            shapeDef.restitution = physicsBody.restitution;
            shapeDef.friction = physicsBody.friction;
            shapeDef.isSensor = physicsBody.isSensor;
            
            physicsBody.shapeId = b2CreatePolygonShape(physicsBody.bodyId, &shapeDef, &box);
            
            // Add damping to help bodies settle down after bouncing
            if (physicsBody.bodyType == b2_dynamicBody) {
                b2Body_SetLinearDamping(physicsBody.bodyId, 0.1f);   // Light air resistance
                b2Body_SetAngularDamping(physicsBody.bodyId, 0.2f);  // Light rotation slowdown
            }
        }
        
        // Skip if already active
        if (physicsBody.isActive) {
            continue;
        }
        
        // Skip ground (it's static)
        if (registry_.all_of<Components::Ground>(entity)) {
            continue;
        }
        
        // Enable gravity for this body
        b2Body_SetGravityScale(physicsBody.bodyId, 1.0f);
        b2Body_SetAwake(physicsBody.bodyId, true);
        
        // Recreate shape as solid (not sensor) so they collide with ground and each other
        if (B2_IS_NON_NULL(physicsBody.shapeId) && b2Shape_IsSensor(physicsBody.shapeId)) {
            float density = b2Shape_GetDensity(physicsBody.shapeId);
            b2Polygon polygon = b2Shape_GetPolygon(physicsBody.shapeId);
            
            b2DestroyShape(physicsBody.shapeId);
            
            b2ShapeDef shapeDef = b2DefaultShapeDef();
            shapeDef.density = density;
            shapeDef.restitution = physicsBody.restitution;
            shapeDef.friction = physicsBody.friction;
            shapeDef.isSensor = false;
            
            physicsBody.shapeId = b2CreatePolygonShape(physicsBody.bodyId, &shapeDef, &polygon);
        }
        
        // Apply rotational force AFTER shape recreation
        float angularVelocity = 0.0f;
        if (registry_.all_of<Components::Player>(entity)) {
            angularVelocity = playerRotationDist(gen);
        } else if (registry_.all_of<Components::Platform>(entity)) {
            angularVelocity = platformRotationDist(gen);
        }
        
        if (angularVelocity != 0.0f) {
            b2Body_SetAngularVelocity(physicsBody.bodyId, angularVelocity);
        }
        
        physicsBody.isActive = true;
    }
    
    // Eject entities from ground if they're below its surface
    // Find the ground's top surface
    float groundSurfaceY = 1000.0f;  // Default ground position
    auto groundView = registry_.view<Components::Ground, Components::Position>();
    for (auto groundEntity : groundView) {
        auto& groundPos = groundView.get<Components::Position>(groundEntity);
        groundSurfaceY = groundPos.y;
        break;  // Only one ground
    }
    
    // Check all platforms and player
    for (auto entity : view) {
        auto& physicsBody = view.get<Components::PhysicsBody>(entity);
        auto& pos = view.get<Components::Position>(entity);
        auto& renderable = view.get<Components::Renderable>(entity);
        
        // Skip ground itself
        if (registry_.all_of<Components::Ground>(entity)) {
            continue;
        }
        
        // Check if bottom edge is below ground surface
        float bottomY = pos.y + renderable.height;
        if (bottomY > groundSurfaceY) {
            // Eject entity - move it so its bottom is at the ground surface
            float correction = bottomY - groundSurfaceY;
            pos.y -= correction;
            
            // Update Box2D body position if it exists
            if (B2_IS_NON_NULL(physicsBody.bodyId)) {
                b2Body_SetTransform(
                    physicsBody.bodyId,
                    {pixelsToMeters(pos.x + renderable.width * 0.5f),
                     pixelsToMeters(pos.y + renderable.height * 0.5f)},
                    b2Body_GetRotation(physicsBody.bodyId)
                );
                SDL_Log("Ejected entity from ground (moved up %.1f pixels)", correction);
            }
        }
    }
    
    SDL_Log("Physics activated for all entities");
}
