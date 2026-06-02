#include "ShaderProgram.h"

#include <algorithm>
#include <cmath>

namespace
{
    float saturate(float value)
    {
        return std::clamp(value, 0.0f, 1.0f);
    }

    int textureX(const TGAImage& image, float u)
    {
        return std::clamp(static_cast<int>(saturate(u) * static_cast<float>(image.get_width() - 1)), 0, image.get_width() - 1);
    }

    int textureY(const TGAImage& image, float v)
    {
        return std::clamp(static_cast<int>(saturate(v) * static_cast<float>(image.get_height() - 1)), 0, image.get_height() - 1);
    }

    SDL_Color makeGray(float value)
    {
        const auto channel{static_cast<Uint8>(std::clamp(value, 0.0f, 255.0f))};
        return {channel, channel, channel, 255};
    }

    SDL_Color makeRGB(float r, float g, float b)
    {
        return {
            static_cast<Uint8>(std::clamp(r, 0.0f, 255.0f)),
            static_cast<Uint8>(std::clamp(g, 0.0f, 255.0f)),
            static_cast<Uint8>(std::clamp(b, 0.0f, 255.0f)),
            255
        };
    }
}

shaderProgram::shaderProgram()
{
    uvCoord[0] = {0.0f, 0.0f};
    uvCoord[1] = {0.0f, 0.0f};
    uvCoord[2] = {0.0f, 0.0f};
    depthCoord[0] = 0.0f;
    depthCoord[1] = 0.0f;
    depthCoord[2] = 0.0f;
}

Vertex shaderProgram::vertexShader(Vertex& vertex, Vertex& vertexNormal, TexCoord& uv, int ith)
{
    uvCoord[ith] = uv;

    Matrix mat{uniform_Transform * vertexToMatrix(vertex)};
    const float invW{1.0f / mat[3][0]};
    const float depth{mat[2][0] * invW};
    depthCoord[ith] = depth;
    return {
        mat[0][0] * invW,
        m_height - (mat[1][0] * invW),
        depth
    };
}

bool shaderProgram::fragmentShader(Vertex& bary, SDL_Color& color)
{
    TexCoord uv{interpolateTexCoordinates(uvCoord, bary)};
    uv.u = saturate(uv.u);
    uv.v = saturate(uv.v);

    const int tx{textureX(texture, uv.u)};
    const int ty{textureY(texture, uv.v)};
    const int nx{textureX(normalMap, uv.u)};
    const int ny{textureY(normalMap, uv.v)};
    const int sx{textureX(specularMap, uv.u)};
    const int sy{textureY(specularMap, uv.v)};

    const TGAColor colorTex{texture.get(tx, ty)};
    const TGAColor colorNormal{normalMap.get(nx, ny)};
    const TGAColor colorSpecular{specularMap.get(sx, sy)};

    constexpr float normalScale{1.0f / 127.5f};
    Vertex normal{
        static_cast<float>(colorNormal.r) * normalScale - 1.0f,
        static_cast<float>(colorNormal.g) * normalScale - 1.0f,
        static_cast<float>(colorNormal.b) * normalScale - 1.0f
    };

    normal = transformNormal(normal, uniform_MIT);
    normalizeVertex(normal);

    Vertex lightDir{transformDirection(lightDirection, uniform_M)};
    normalizeVertex(lightDir);

    const float dotNL{std::max(0.0f, dotProduct(normal, lightDir))};

    Vertex reflectedDir{
        normal.x * 2.0f * dotNL - lightDir.x,
        normal.y * 2.0f * dotNL - lightDir.y,
        normal.z * 2.0f * dotNL - lightDir.z
    };
    normalizeVertex(reflectedDir);

    const float specularPower{std::max(1.0f, static_cast<float>(colorSpecular.b))};
    const float spec{std::pow(std::max(reflectedDir.z, 0.0f), specularPower)};

    switch (shadingMode)
    {
    case ShadingMode::FlatLit:
    {
        const float intensity{exposure * (ambientStrength + diffuseStrength * dotNL)};
        color = makeRGB(220.0f * intensity, 220.0f * intensity, 220.0f * intensity);
        return false;
    }
    case ShadingMode::NormalMap:
    {
        color = makeRGB(
            (normal.x * 0.5f + 0.5f) * 255.0f,
            (normal.y * 0.5f + 0.5f) * 255.0f,
            (normal.z * 0.5f + 0.5f) * 255.0f
        );
        return false;
    }
    case ShadingMode::SpecularMap:
    {
        color = makeGray(static_cast<float>(colorSpecular.b));
        return false;
    }
    case ShadingMode::Depth:
    {
        const float depth{bary.x * depthCoord[0] + bary.y * depthCoord[1] + bary.z * depthCoord[2]};
        color = makeGray((depth * 0.5f + 0.5f) * 255.0f);
        return false;
    }
    case ShadingMode::TexturedPhong:
    default:
    {
        const float intensity{exposure * (ambientStrength + diffuseStrength * dotNL)};
        const float specularTerm{specularStrength * spec};
        color = makeRGB(
            5.0f + static_cast<float>(colorTex.r) * intensity + 255.0f * specularTerm,
            5.0f + static_cast<float>(colorTex.g) * intensity + 255.0f * specularTerm,
            5.0f + static_cast<float>(colorTex.b) * intensity + 255.0f * specularTerm
        );
        return false;
    }
    }
}

Vertex shaderProgram::transformNormal(Vertex& normal, Matrix& transform)
{
    return {
        transform[0][0] * normal.x + transform[0][1] * normal.y + transform[0][2] * normal.z,
        transform[1][0] * normal.x + transform[1][1] * normal.y + transform[1][2] * normal.z,
        transform[2][0] * normal.x + transform[2][1] * normal.y + transform[2][2] * normal.z
    };
}

Vertex shaderProgram::transformDirection(Vertex& direction, Matrix& transform)
{
    return {
        transform[0][0] * direction.x + transform[0][1] * direction.y + transform[0][2] * direction.z,
        transform[1][0] * direction.x + transform[1][1] * direction.y + transform[1][2] * direction.z,
        transform[2][0] * direction.x + transform[2][1] * direction.y + transform[2][2] * direction.z
    };
}
