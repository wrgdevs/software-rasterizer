#pragma once

#include "Matrix.h"
#include "Structs.h"
#include "TGAImage.h"

#include <SDL.h>
#include <cstdint>
#include <vector>

// Rendering modes exposed in the ImGui control panel.
enum class ShadingMode
{
    TexturedPhong = 0,
    FlatLit,
    NormalMap,
    SpecularMap,
    Depth
};

// Demo-level global render state. This keeps the old project structure simple.
// A larger engine would move this into a RenderContext/Scene object.
extern float upLight;
extern float downLight;
extern float leftLight;

extern float cameraX;
extern float cameraY;
extern float cameraZ;

extern float ambientStrength;
extern float diffuseStrength;
extern float specularStrength;
extern float exposure;

extern Vertex lightDirection;
extern Vertex Camera;
extern Vertex Target;
extern Vertex Up;

extern Matrix viewMatrix;
extern Matrix projection;
extern Matrix viewportMatrix;

extern int m_width;
extern int m_height;

extern bool drawWireframe;
extern bool drawBlankModel;
extern bool drawWireframeOverlay;
extern bool enableBackfaceCulling;
extern ShadingMode shadingMode;

// Textures
extern TGAImage texture;
extern TGAImage normalMap;
extern TGAImage specularMap;

// SDL
extern SDL_Renderer* renderer;
extern SDL_Window* model_window;
extern SDL_WindowFlags window_flags;
extern SDL_Texture* modelTexture;

// CPU framebuffer. The renderer writes here, then uploads once per frame.
extern std::vector<std::uint32_t> pixelBuffer;
