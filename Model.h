#pragma once

#include "Matrix.h"
#include "ReadObj.h"

#include <SDL.h>
#include <string>
#include <vector>

class Model
{
public:
    Model(const std::string& objFile, SDL_Renderer* renderer, int screenWidth, int screenHeight);
    ~Model() = default;

    Model(const Model&) = delete;
    Model& operator=(const Model&) = delete;
    Model(Model&&) noexcept = default;
    Model& operator=(Model&&) noexcept = default;

    const std::vector<Face>& getFaces() const;
    const std::vector<Vertex>& getVertices() const;
    const std::vector<TexCoord>& getTexCoords() const;
    const std::vector<Vertex>& getVertexNormals() const;

    float* getZBuffer();
    const float* getZBuffer() const;
    void clearZBuffer();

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
