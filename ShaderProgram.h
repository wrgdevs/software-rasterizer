#pragma once

#include "Matrix.h"
#include "Structs.h"
#include "World.h"

#include <SDL.h>

class shaderProgram
{
public:
    Matrix uniform_M{};
    Matrix uniform_MIT{};
    Matrix uniform_Transform{};

    TexCoord uvCoord[3]{};
    float depthCoord[3]{};

    shaderProgram();

    virtual Vertex vertexShader(Vertex& vertex, Vertex& vertexNormal, TexCoord& uv, int ith);
    virtual bool fragmentShader(Vertex& bary, SDL_Color& color);
    virtual Vertex transformNormal(Vertex& normal, Matrix& transform);
    virtual Vertex transformDirection(Vertex& direction, Matrix& transform);
};
