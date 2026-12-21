// Starts the window (SDL2) and runs the Dear ImGui loop.
#include <SDL.h>

#include <fstream>
#include <string>
#include <vector>

#include "gui_app.h"
#include "imgui.h"
#include "imgui_impl_sdl2.h"
#include "imgui_impl_sdlrenderer2.h"

// looks for the font file in a few places
static std::string findFont() {
    std::vector<std::string> places = {
        "assets/Roboto-Medium.ttf", "../assets/Roboto-Medium.ttf"
    };

    for (const std::string& place : places) {
        if (std::ifstream(place).good()) {
            return place;
        }
    }

    return "";
}

int main(int argc, char** argv) {
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) != 0) {
        SDL_Log("Could not start SDL: %s", SDL_GetError());
        return 1;
    }

    SDL_Window* window = SDL_CreateWindow(
        "File System Simulator", SDL_WINDOWPOS_CENTERED,
        SDL_WINDOWPOS_CENTERED, 1280, 780,
        SDL_WINDOW_RESIZABLE | SDL_WINDOW_ALLOW_HIGHDPI);

    if (!window) {
        SDL_Log("Could not create window: %s", SDL_GetError());
        return 1;
    }
    SDL_SetWindowMinimumSize(window, 1000, 640);

    // try the graphics card first, then fall back to software drawing
    SDL_Renderer* renderer = SDL_CreateRenderer(
        window, -1, SDL_RENDERER_PRESENTVSYNC | SDL_RENDERER_ACCELERATED);
    if (!renderer) {
        renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_SOFTWARE);
    }
    if (!renderer) {
        SDL_Log("Could not create renderer: %s", SDL_GetError());
        return 1;
    }

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.IniFilename = nullptr;   // don't save window layout

    // fonts: normal text and a bigger one for the title
    ImFont* titleFont = nullptr;
    std::string fontPath = findFont();

    if (!fontPath.empty()) {
        io.Fonts->AddFontFromFileTTF(fontPath.c_str(), 17.0f);
        titleFont = io.Fonts->AddFontFromFileTTF(fontPath.c_str(), 28.0f);
    }

    GuiApp::applyTheme();

    ImGui_ImplSDL2_InitForSDLRenderer(window, renderer);
    ImGui_ImplSDLRenderer2_Init(renderer);

    GuiApp app;
    app.setTitleFont(titleFont);

    // "./fs_gui --demo" starts with example files already on the disk
    if (argc > 1 && std::string(argv[1]) == "--demo") {
        app.loadDemoData();
    }

    bool running = true;

    while (running) {
        SDL_Event event;

        while (SDL_PollEvent(&event)) {
            ImGui_ImplSDL2_ProcessEvent(&event);

            if (event.type == SDL_QUIT) {
                running = false;
            }
        }

        ImGui_ImplSDLRenderer2_NewFrame();
        ImGui_ImplSDL2_NewFrame();
        ImGui::NewFrame();

        app.draw(io.DisplaySize.x, io.DisplaySize.y);

        ImGui::Render();
        SDL_SetRenderDrawColor(renderer, 22, 25, 34, 255);
        SDL_RenderClear(renderer);
        ImGui_ImplSDLRenderer2_RenderDrawData(ImGui::GetDrawData(), renderer);
        SDL_RenderPresent(renderer);
    }

    ImGui_ImplSDLRenderer2_Shutdown();
    ImGui_ImplSDL2_Shutdown();
    ImGui::DestroyContext();
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}
