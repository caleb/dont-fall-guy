#include "input_system.h"

void InputSystem::processEvent(const SDL_Event& event) {
    if (event.type == SDL_EVENT_KEY_DOWN) {
        switch (event.key.key) {
            case SDLK_S:
                moveForward_ = true;
                break;
            case SDLK_A:
                turnAndMoveBackward_ = true;
                break;
        }
    }
}

void InputSystem::reset() {
    moveForward_ = false;
    turnAndMoveBackward_ = false;
}
