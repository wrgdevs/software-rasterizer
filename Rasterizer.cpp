#include "imgui.h"
#include "imgui_impl_sdl2.h"
#include "imgui_impl_sdlrenderer2.h"
#include "Model.h"
#include "Renderer.h"
#include "Setup.h"
#include "ShaderProgram.h"
#include "TGAImage.h"
#include "Wireframe.h"
#include "World.h"

#include <SDL.h>
#include <iostream>

int main(int, char**)
{
    SDL_Window* ui_window{nullptr};
    ImGuiIO io{};
    SDL_Renderer* windowRenderer{nullptr};

    if (!SetupWindow())
    {
        return 1;
    }

    if (!SetupExampleModel())
    {
        SDL_Quit();
        return 1;
    }

    if (!SetupAll(window_flags, &ui_window, &windowRenderer, io, "Rasterizer Config", m_width, m_height))
    {
        SDL_Quit();
        return 1;
    }

    Model head{"Model/head.obj", renderer, m_width, m_height};
    renderWindow(ui_window, windowRenderer, io, head);
    Cleanup(ui_window, windowRenderer);

    return 0;
}
