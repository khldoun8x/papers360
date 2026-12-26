// Papers360 PC platform layer: SDL3 window + SDL_Renderer (software-friendly) + Dear ImGui.
// All game rules live in game/, all UI drawing lives in ui/; this file only feeds input and time.

#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

#include "imgui.h"
#include "imgui_impl_sdl3.h"
#include "imgui_impl_sdlrenderer3.h"

#include "game/content.h"
#include "game/game.h"
#include "pc/autotest.h"
#include "ui/ui.h"

#include <algorithm>
#include <cstdio>

int main(int, char**) {
    if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMEPAD)) {
        std::fprintf(stderr, "SDL_Init failed: %s\n", SDL_GetError());
        return 1;
    }

    // Fixed 1280x720 window: the UI layout is tuned for this canvas (same as the 360's 720p output).
    SDL_Window* window = SDL_CreateWindow("Border Shift - Papers360", 1280, 720, 0);
    if (!window) {
        std::fprintf(stderr, "SDL_CreateWindow failed: %s\n", SDL_GetError());
        SDL_Quit();
        return 1;
    }

    SDL_Renderer* renderer = SDL_CreateRenderer(window, nullptr);
    if (!renderer) {
        // Fall back to the pure-CPU renderer on machines with no usable GPU driver.
        renderer = SDL_CreateRenderer(window, "software");
    }
    if (!renderer) {
        std::fprintf(stderr, "SDL_CreateRenderer failed: %s\n", SDL_GetError());
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }
    // Scripted smoke test, only active when PAPERS360_AUTOTEST is set (see pc/autotest.cpp).
    autotest::Runner automation;
    if (!automation.active()) SDL_SetRenderVSync(renderer, 1);

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableGamepad;
    io.IniFilename = nullptr;  // Do not write imgui.ini next to the game.
    ui::apply_style();

    ImGui_ImplSDL3_InitForSDLRenderer(window, renderer);
    ImGui_ImplSDLRenderer3_Init(renderer);

    game::Game game(game::make_days());
    ui::State state;
    state.controls_hint = "Mouse, or D-pad / left stick, to choose.  Click, Enter or A to confirm.  Esc quits.";

    const Uint64 perf_freq = SDL_GetPerformanceFrequency();
    Uint64 last_counter = SDL_GetPerformanceCounter();
    int frame = 0;

    bool done = false;
    while (!done) {
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            ImGui_ImplSDL3_ProcessEvent(&event);
            if (event.type == SDL_EVENT_QUIT) {
                done = true;
            } else if (event.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED) {
                if (event.window.windowID == SDL_GetWindowID(window)) done = true;
            } else if (event.type == SDL_EVENT_KEY_DOWN && event.key.key == SDLK_ESCAPE) {
                done = true;
            }
        }

        const Uint64 now = SDL_GetPerformanceCounter();
        float dt = static_cast<float>(now - last_counter) / static_cast<float>(perf_freq);
        last_counter = now;
        dt = std::clamp(dt, 0.0f, 0.1f);
        game.tick(dt);

        ImGui_ImplSDLRenderer3_NewFrame();
        ImGui_ImplSDL3_NewFrame();
        automation.pre_frame(frame);
        ImGui::NewFrame();

        ui::draw(game, state);

        ImGui::Render();
        // During the scripted test only the screenshot frames need actual SDL drawing/presenting.
        if (!automation.active() || automation.shot_due(frame)) {
            SDL_SetRenderDrawColor(renderer, 14, 16, 23, 255);
            SDL_RenderClear(renderer);
            ImGui_ImplSDLRenderer3_RenderDrawData(ImGui::GetDrawData(), renderer);
            automation.post_render(frame, renderer);
            SDL_RenderPresent(renderer);
        }

        if (automation.finished(frame)) done = true;
        ++frame;
    }

    ImGui_ImplSDLRenderer3_Shutdown();
    ImGui_ImplSDL3_Shutdown();
    ImGui::DestroyContext();
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}
