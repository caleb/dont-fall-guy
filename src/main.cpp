#define SDL_MAIN_USE_CALLBACKS
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <SDL3_image/SDL_image.h>
#include <SDL3_ttf/SDL_ttf.h>
#include <entt/entt.hpp>
#include "game.h"

struct AppState {
    SDL_Window* window = nullptr;
    SDL_Renderer* renderer = nullptr;
    Game game;
    Uint64 lastTime = 0;
};

// Called once at the start
SDL_AppResult SDL_AppInit(void** appstate, int argc, char* argv[]) {
    (void)argc;  // Mark unused
    (void)argv;  // Mark unused
    
    // Initialize SDL
    if (!SDL_Init(SDL_INIT_VIDEO)) {
        SDL_Log("SDL_Init Error: %s", SDL_GetError());
        return SDL_APP_FAILURE;
    }

    // Note: SDL3_image and SDL3_ttf don't require explicit init/quit in SDL3
    // They are initialized when first used and cleaned up automatically

    // Create app state
    AppState* state = new AppState();
    *appstate = state;

    // Create window
    state->window = SDL_CreateWindow(
        "Don't Fall Guy",
        800, 600,
        SDL_WINDOW_RESIZABLE
    );

    if (!state->window) {
        SDL_Log("SDL_CreateWindow Error: %s", SDL_GetError());
        delete state;
        SDL_Quit();
        return SDL_APP_FAILURE;
    }

    // Create renderer
    state->renderer = SDL_CreateRenderer(state->window, nullptr);
    if (!state->renderer) {
        SDL_Log("SDL_CreateRenderer Error: %s", SDL_GetError());
        SDL_DestroyWindow(state->window);
        delete state;
        SDL_Quit();
        return SDL_APP_FAILURE;
    }

    // Initialize game
    if (!state->game.init(state->renderer)) {
        SDL_Log("Failed to initialize game");
        SDL_DestroyRenderer(state->renderer);
        SDL_DestroyWindow(state->window);
        delete state;
        SDL_Quit();
        return SDL_APP_FAILURE;
    }

    // Initialize timing
    state->lastTime = SDL_GetTicks();

    SDL_Log("Game initialized successfully!");

    return SDL_APP_CONTINUE;
}

// Called for each event
SDL_AppResult SDL_AppEvent(void* appstate, SDL_Event* event) {
    AppState* state = static_cast<AppState*>(appstate);
    
    if (event->type == SDL_EVENT_QUIT) {
        return SDL_APP_SUCCESS;
    }
    
    if (event->type == SDL_EVENT_KEY_DOWN && event->key.key == SDLK_ESCAPE) {
        return SDL_APP_SUCCESS;
    }

    // Pass event to game
    state->game.handleEvent(*event);

    return SDL_APP_CONTINUE;
}

// Called once per frame
SDL_AppResult SDL_AppIterate(void* appstate) {
    AppState* state = static_cast<AppState*>(appstate);

    // Calculate delta time
    Uint64 currentTime = SDL_GetTicks();
    float deltaTime = (currentTime - state->lastTime) / 1000.0f;
    state->lastTime = currentTime;

    // Cap delta time to prevent huge jumps
    if (deltaTime > 0.1f) {
        deltaTime = 0.1f;
    }

    // Update game logic
    state->game.update(deltaTime);

    // Render game
    state->game.render();

    return SDL_APP_CONTINUE;
}

// Called once at shutdown
void SDL_AppQuit(void* appstate, SDL_AppResult result) {
    AppState* state = static_cast<AppState*>(appstate);

    if (state) {
        if (state->renderer) {
            SDL_DestroyRenderer(state->renderer);
        }
        if (state->window) {
            SDL_DestroyWindow(state->window);
        }
        delete state;
    }

    SDL_Quit();

    SDL_Log("Application quit with result: %d", result);
}
