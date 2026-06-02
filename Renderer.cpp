#include "Renderer.h"

#include "World.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <limits>

namespace
{
    std::uint32_t packColor(SDL_Color color)
    {
        return (static_cast<std::uint32_t>(color.a) << 24) |
               (static_cast<std::uint32_t>(color.r) << 16) |
               (static_cast<std::uint32_t>(color.g) << 8) |
               static_cast<std::uint32_t>(color.b);
    }

    bool isInsideTriangle(float baryX, float baryY, float baryZ)
    {
        constexpr float edgeEpsilon{-0.0001f};
        return baryX >= edgeEpsilon && baryY >= edgeEpsilon && baryZ >= edgeEpsilon;
    }
}

void clearFramebuffer(SDL_Color clearColor)
{
    if (pixelBuffer.size() != static_cast<std::size_t>(m_width * m_height))
    {
        pixelBuffer.resize(static_cast<std::size_t>(m_width * m_height));
    }

    std::fill(pixelBuffer.begin(), pixelBuffer.end(), packColor(clearColor));
}

void presentFramebuffer()
{
    if (!renderer || !modelTexture || pixelBuffer.empty())
    {
        return;
    }

    SDL_UpdateTexture(modelTexture, nullptr, pixelBuffer.data(), m_width * static_cast<int>(sizeof(std::uint32_t)));
    SDL_RenderCopy(renderer, modelTexture, nullptr, nullptr);
}

void renderModel(Model& model, shaderProgram& shader)
{
    normalizeVertex(lightDirection);
    viewMatrix = lookAt(Camera, Target, Up);
    projection = projectionMatrix(-1.0f / magnitude(Camera - Target));
    shader.uniform_M = projection * viewMatrix;
    shader.uniform_MIT = shader.uniform_M.invertTranspose();
    shader.uniform_Transform = viewportMatrix * shader.uniform_M;

    const auto& faces = model.getFaces();
    const auto& vertices = model.getVertices();
    const auto& vertexNormals = model.getVertexNormals();
    const auto& texCoords = model.getTexCoords();
    float* zbuffer = model.getZBuffer();

    Vertex screenCoord[3]{};

    for (const Face& face : faces)
    {
        for (int i{0}; i < 3; ++i)
        {
            Vertex vertex{vertices[face.vertexIndex[i]]};
            Vertex vertexNormal{vertexNormals[face.vertexIndex[i]]};
            TexCoord uv{texCoords[face.texCoordIndex[i]]};

            normalizeVertex(vertexNormal);
            screenCoord[i] = shader.vertexShader(vertex, vertexNormal, uv, i);
        }

        renderTriangle(screenCoord, shader, zbuffer);
    }

    model.clearZBuffer();
}

void renderTriangle(Vertex screenCoord[3], shaderProgram& shader, float* zbuffer)
{
    int minX{static_cast<int>(std::floor(std::min({screenCoord[0].x, screenCoord[1].x, screenCoord[2].x})))};
    int maxX{static_cast<int>(std::ceil(std::max({screenCoord[0].x, screenCoord[1].x, screenCoord[2].x})))};
    int minY{static_cast<int>(std::floor(std::min({screenCoord[0].y, screenCoord[1].y, screenCoord[2].y})))};
    int maxY{static_cast<int>(std::ceil(std::max({screenCoord[0].y, screenCoord[1].y, screenCoord[2].y})))};

    minX = std::clamp(minX, 0, m_width - 1);
    maxX = std::clamp(maxX, 0, m_width - 1);
    minY = std::clamp(minY, 0, m_height - 1);
    maxY = std::clamp(maxY, 0, m_height - 1);

    const float denom{(screenCoord[1].y - screenCoord[2].y) * (screenCoord[0].x - screenCoord[2].x) +
                      (screenCoord[2].x - screenCoord[1].x) * (screenCoord[0].y - screenCoord[2].y)};

    if (std::abs(denom) < 1e-6f)
    {
        return;
    }

    if (enableBackfaceCulling && -denom <= 0.0f)
    {
        return;
    }

    const float invDenom{1.0f / denom};

    const float dxBaryX{(screenCoord[1].y - screenCoord[2].y) * invDenom};
    const float dyBaryX{(screenCoord[2].x - screenCoord[1].x) * invDenom};
    const float dxBaryY{(screenCoord[2].y - screenCoord[0].y) * invDenom};
    const float dyBaryY{(screenCoord[0].x - screenCoord[2].x) * invDenom};

    const float startX{static_cast<float>(minX) + 0.5f};
    const float startY{static_cast<float>(minY) + 0.5f};

    float baryXStart{((screenCoord[1].y - screenCoord[2].y) * (startX - screenCoord[2].x) +
                      (screenCoord[2].x - screenCoord[1].x) * (startY - screenCoord[2].y)) * invDenom};

    float baryYStart{((screenCoord[2].y - screenCoord[0].y) * (startX - screenCoord[2].x) +
                      (screenCoord[0].x - screenCoord[2].x) * (startY - screenCoord[2].y)) * invDenom};

    const float z0{screenCoord[0].z};
    const float z1{screenCoord[1].z};
    const float z2{screenCoord[2].z};

    for (int y{minY}; y <= maxY; ++y)
    {
        float baryX{baryXStart};
        float baryY{baryYStart};

        for (int x{minX}; x <= maxX; ++x)
        {
            const float baryZ{1.0f - baryX - baryY};

            if (isInsideTriangle(baryX, baryY, baryZ))
            {
                const float z{baryX * z0 + baryY * z1 + baryZ * z2};
                const int index{y * m_width + x};

                if (z > zbuffer[index])
                {
                    Vertex bary{baryX, baryY, baryZ};
                    SDL_Color color{255, 255, 255, 255};

                    if (!shader.fragmentShader(bary, color))
                    {
                        zbuffer[index] = z;
                        pixelBuffer[static_cast<std::size_t>(index)] = packColor(color);
                    }
                }
            }

            baryX += dxBaryX;
            baryY += dxBaryY;
        }

        baryXStart += dyBaryX;
        baryYStart += dyBaryY;
    }
}

void renderWireframe(Model& model)
{
    SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);

    const auto& faces = model.getFaces();
    const auto& vertices = model.getVertices();

    const Matrix transform{viewportMatrix * projection * viewMatrix};

    for (const Face& face : faces)
    {
        Vertex projected[3]{};
        for (int i{0}; i < 3; ++i)
        {
            Matrix p{transform * vertexToMatrix(vertices[face.vertexIndex[i]])};
            projected[i] = {p[0][0] / p[3][0], m_height - (p[1][0] / p[3][0]), p[2][0] / p[3][0]};
        }

        for (int i{0}; i < 3; ++i)
        {
            const Vertex& a{projected[i]};
            const Vertex& b{projected[(i + 1) % 3]};
            renderLine(static_cast<int>(a.x), static_cast<int>(a.y), static_cast<int>(b.x), static_cast<int>(b.y));
        }
    }
}

void renderBlankModel(Model& model, shaderProgram& shader)
{
    const ShadingMode previousMode{shadingMode};
    shadingMode = ShadingMode::FlatLit;
    renderModel(model, shader);
    shadingMode = previousMode;
}

void renderBlankTriangle(Vertex screenCoord[3], shaderProgram& shader, float* zbuffer)
{
    renderTriangle(screenCoord, shader, zbuffer);
}

void renderLine(int x0, int y0, int x1, int y1)
{
    SDL_RenderDrawLine(renderer, x0, y0, x1, y1);
}
