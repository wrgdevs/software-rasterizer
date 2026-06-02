#pragma once

#include "Matrix.h"
#include "ReadObj.h"
#include "TGAImage.h"
#include "World.h"

#include <SDL.h>
#include <string>
#include <vector>

class Wireframe
{
public:
    Wireframe(const std::string& objFile, SDL_Renderer* renderer, int screenWidth, int screenHeight);
    ~Wireframe() = default;

    Wireframe(const Wireframe&) = delete;
    Wireframe& operator=(const Wireframe&) = delete;

    void printNormals() const;
    void drawLine(int x0, int y0, int x1, int y1) const;
    void renderWireframe() const;

    void renderTriangle(TGAImage& texture,
                        const Vertex& A,
                        const Vertex& B,
                        const Vertex& C,
                        const TexCoord& texA,
                        const TexCoord& texB,
                        const TexCoord& texC,
                        float intensityA,
                        float intensityB,
                        float intensityC);

    void renderMesh(const Vertex& lightDirection, TGAImage& texture, Matrix& projectionMatrix, Matrix& viewModelMatrix);

private:
    std::vector<Vertex> vertices_{};
    std::vector<Face> faces_{};
    std::vector<TexCoord> texCoords_{};
    std::vector<Vertex> vertexNormals_{};
    SDL_Renderer* renderer_{nullptr};
    int width_{0};
    int height_{0};
    std::vector<float> zBuffer_{};
};
