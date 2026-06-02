#pragma once

#include "Model.h"
#include "ShaderProgram.h"
#include "Structs.h"

#include <SDL.h>

void clearFramebuffer(SDL_Color clearColor);
void presentFramebuffer();

void renderModel(Model& model, shaderProgram& shader);
void renderTriangle(Vertex screenCoord[3], shaderProgram& shader, float* zbuffer);

void renderWireframe(Model& model);
void renderBlankModel(Model& model, shaderProgram& shader);
void renderBlankTriangle(Vertex screenCoord[3], shaderProgram& shader, float* zbuffer);

void renderLine(int x0, int y0, int x1, int y1);
