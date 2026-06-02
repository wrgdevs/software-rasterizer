#include "Setup.h"

#include <algorithm>
#include <cstdint>
#include <iostream>

bool SetupWindow()
{
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER | SDL_INIT_GAMECONTROLLER) != 0)
    {
        std::cout << "Error: SDL_Init failed: " << SDL_GetError() << '\n';
        return false;
    }

#ifdef SDL_HINT_IME_SHOW_UI
    SDL_SetHint(SDL_HINT_IME_SHOW_UI, "1");
#endif
    std::cout << "SDL initialized successfully.\n";
    return true;
}

bool SetupExampleModel()
{
    const bool textureLoaded{texture.read_tga_file("Model/head.tga")};
    const bool normalLoaded{normalMap.read_tga_file("Model/head_nm.tga")};
    const bool specularLoaded{specularMap.read_tga_file("Model/head_spec.tga")};

    if (!textureLoaded || !normalLoaded || !specularLoaded)
    {
        std::cout << "Error: failed to load one or more model textures.\n";
        return false;
    }

    texture.flip_vertically();
    normalMap.flip_vertically();
    specularMap.flip_vertically();
    return true;
}

bool SetupAll(SDL_WindowFlags& window_flags, SDL_Window** ui_window, SDL_Renderer** windowRenderer, ImGuiIO& io, const char* title, int width, int height)
{
    window_flags = static_cast<SDL_WindowFlags>(SDL_WINDOW_RESIZABLE | SDL_WINDOW_ALLOW_HIGHDPI);

    *ui_window = SDL_CreateWindow(title, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, 620, 680, window_flags);
    if (*ui_window == nullptr)
    {
        std::cout << "Error: SDL_CreateWindow() failed: " << SDL_GetError() << '\n';
        return false;
    }

    model_window = SDL_CreateWindow("Software Rasterizer", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, width, height, window_flags);
    if (model_window == nullptr)
    {
        std::cout << "Error: SDL_CreateWindow() failed: " << SDL_GetError() << '\n';
        SDL_DestroyWindow(*ui_window);
        return false;
    }

    *windowRenderer = SDL_CreateRenderer(*ui_window, -1, SDL_RENDERER_PRESENTVSYNC | SDL_RENDERER_ACCELERATED);
    if (*windowRenderer == nullptr)
    {
        std::cout << "Error: SDL_CreateRenderer() failed: " << SDL_GetError() << '\n';
        SDL_DestroyWindow(*ui_window);
        SDL_DestroyWindow(model_window);
        return false;
    }

    renderer = SDL_CreateRenderer(model_window, -1, SDL_RENDERER_PRESENTVSYNC | SDL_RENDERER_ACCELERATED);
    if (renderer == nullptr)
    {
        std::cout << "Error: SDL_CreateRenderer() failed: " << SDL_GetError() << '\n';
        SDL_DestroyRenderer(*windowRenderer);
        SDL_DestroyWindow(*ui_window);
        SDL_DestroyWindow(model_window);
        return false;
    }

    modelTexture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING, m_width, m_height);
    if (modelTexture == nullptr)
    {
        std::cout << "Error: SDL_CreateTexture() failed: " << SDL_GetError() << '\n';
        return false;
    }

    pixelBuffer.resize(static_cast<std::size_t>(m_width * m_height));

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableGamepad;
    io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;

    ImGui::StyleColorsDark();

    if (!ImGui_ImplSDL2_InitForSDLRenderer(*ui_window, *windowRenderer))
    {
        std::cout << "Error: ImGui_ImplSDL2_InitForSDLRenderer() failed\n";
        return false;
    }

    if (!ImGui_ImplSDLRenderer2_Init(*windowRenderer))
    {
        std::cout << "Error: ImGui_ImplSDLRenderer2_Init() failed\n";
        return false;
    }

    std::cout << "Renderer initialized successfully.\n";
    return true;
}

void renderWindow(SDL_Window* ui_window, SDL_Renderer* windowRenderer, ImGuiIO& io, Model& model)
{
    bool done{false};
    ImVec4 clearColor{0.05f, 0.06f, 0.08f, 1.00f};
    shaderProgram shader{};

    while (!done)
    {
        SDL_Event event{};
        while (SDL_PollEvent(&event))
        {
            ImGui_ImplSDL2_ProcessEvent(&event);
            if (event.type == SDL_QUIT)
            {
                done = true;
            }
            if (event.type == SDL_WINDOWEVENT && event.window.event == SDL_WINDOWEVENT_CLOSE && event.window.windowID == SDL_GetWindowID(model_window))
            {
                done = true;
            }
        }

        if (SDL_GetWindowFlags(ui_window) & SDL_WINDOW_MINIMIZED)
        {
            SDL_Delay(10);
            continue;
        }

        ImGui_ImplSDLRenderer2_NewFrame();
        ImGui_ImplSDL2_NewFrame();
        ImGui::NewFrame();

        ImGui::Begin("Rasterizer Controls");
        ImGui::Text("Camera: %.2f %.2f %.2f", Camera.x, Camera.y, Camera.z);
        ImGui::SliderFloat("Camera X", &cameraX, -10.0f, 100.0f);
        ImGui::SliderFloat("Camera Y", &cameraY, -10.0f, 100.0f);
        ImGui::SliderFloat("Camera Z", &cameraZ, 0.5f, 100.0f);

        ImGui::SeparatorText("Display");
        ImGui::ColorEdit3("Background", reinterpret_cast<float*>(&clearColor));
        ImGui::Checkbox("Wireframe only", &drawWireframe);
        ImGui::Checkbox("Wireframe overlay", &drawWireframeOverlay);
        ImGui::Checkbox("Backface culling", &enableBackfaceCulling);

        const char* shadingLabels[]{"Textured Phong", "Flat Lit", "Normal Map Debug", "Specular Map Debug", "Depth Debug"};
        int shadingIndex{static_cast<int>(shadingMode)};
        if (ImGui::Combo("Shading mode", &shadingIndex, shadingLabels, IM_ARRAYSIZE(shadingLabels)))
        {
            shadingMode = static_cast<ShadingMode>(shadingIndex);
        }

        ImGui::SeparatorText("Lighting");
        ImGui::Text("Light: %.2f %.2f %.2f", lightDirection.x, lightDirection.y, lightDirection.z);
        ImGui::SliderFloat("Light X", &upLight, -10.0f, 10.0f);
        ImGui::SliderFloat("Light Y", &downLight, -10.0f, 10.0f);
        ImGui::SliderFloat("Light Z", &leftLight, -10.0f, 10.0f);
        ImGui::SliderFloat("Ambient", &ambientStrength, 0.0f, 1.0f);
        ImGui::SliderFloat("Diffuse", &diffuseStrength, 0.0f, 3.0f);
        ImGui::SliderFloat("Specular", &specularStrength, 0.0f, 3.0f);
        ImGui::SliderFloat("Exposure", &exposure, 0.1f, 3.0f);

        ImGui::SeparatorText("Performance");
        ImGui::Text("%.1f FPS (%.3f ms/frame)", ImGui::GetIO().Framerate, 1000.0f / std::max(ImGui::GetIO().Framerate, 1.0f));
        ImGui::Text("Framebuffer: %d x %d", m_width, m_height);
        ImGui::End();

        lightDirection = {upLight, downLight, leftLight};
        Camera = {cameraX, cameraY, cameraZ};

        ImGui::Render();

        SDL_RenderSetScale(windowRenderer, io.DisplayFramebufferScale.x, io.DisplayFramebufferScale.y);
        SDL_SetRenderDrawColor(windowRenderer,
                               static_cast<Uint8>(clearColor.x * 255),
                               static_cast<Uint8>(clearColor.y * 255),
                               static_cast<Uint8>(clearColor.z * 255),
                               static_cast<Uint8>(clearColor.w * 255));
        SDL_RenderClear(windowRenderer);
        ImGui_ImplSDLRenderer2_RenderDrawData(ImGui::GetDrawData(), windowRenderer);
        SDL_RenderPresent(windowRenderer);

        SDL_SetRenderDrawColor(renderer,
                               static_cast<Uint8>(clearColor.x * 255),
                               static_cast<Uint8>(clearColor.y * 255),
                               static_cast<Uint8>(clearColor.z * 255),
                               static_cast<Uint8>(clearColor.w * 255));
        SDL_RenderClear(renderer);

        clearFramebuffer({static_cast<Uint8>(clearColor.x * 255), static_cast<Uint8>(clearColor.y * 255), static_cast<Uint8>(clearColor.z * 255), 255});

        if (drawWireframe)
        {
            viewMatrix = lookAt(Camera, Target, Up);
            projection = projectionMatrix(-1.0f / magnitude(Camera - Target));
            renderWireframe(model);
        }
        else
        {
            renderModel(model, shader);
            presentFramebuffer();

            if (drawWireframeOverlay)
            {
                SDL_SetRenderDrawColor(renderer, 255, 255, 255, 180);
                renderWireframe(model);
            }
        }

        SDL_RenderPresent(renderer);
    }
}

void Cleanup(SDL_Window* ui_window, SDL_Renderer* windowRenderer)
{
    ImGui_ImplSDLRenderer2_Shutdown();
    ImGui_ImplSDL2_Shutdown();
    ImGui::DestroyContext();

    if (modelTexture)
    {
        SDL_DestroyTexture(modelTexture);
        modelTexture = nullptr;
    }

    pixelBuffer.clear();
    pixelBuffer.shrink_to_fit();

    if (renderer)
    {
        SDL_DestroyRenderer(renderer);
        renderer = nullptr;
    }
    if (model_window)
    {
        SDL_DestroyWindow(model_window);
        model_window = nullptr;
    }
    if (windowRenderer)
    {
        SDL_DestroyRenderer(windowRenderer);
    }
    if (ui_window)
    {
        SDL_DestroyWindow(ui_window);
    }

    SDL_Quit();
}
