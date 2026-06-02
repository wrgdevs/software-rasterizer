#include "Wireframe.h"

#include <algorithm>
#include <iostream>
#include <limits>

Wireframe::Wireframe(const std::string& objFile, SDL_Renderer* renderer, int screenWidth, int screenHeight)
    : vertices_{ObjReader::readVertices(objFile)},
      faces_{ObjReader::readFaces(objFile)},
      texCoords_{ObjReader::readTexCoords(objFile)},
      vertexNormals_{ObjReader::readVertexNormals(objFile)},
      renderer_{renderer},
      width_{screenWidth},
      height_{screenHeight},
      zBuffer_(static_cast<std::size_t>(screenWidth) * static_cast<std::size_t>(screenHeight), -std::numeric_limits<float>::max())
{
    std::cout << "Loaded OBJ file: " << objFile << '\n';
    std::cout << "Vertices: " << vertices_.size() << '\n';
    std::cout << "Faces: " << faces_.size() << '\n';
    std::cout << "Texture coordinates: " << texCoords_.size() << '\n';
    std::cout << "Vertex normals: " << vertexNormals_.size() << '\n';
}

void Wireframe::printNormals() const
{
    for (std::size_t i{0}; i < vertexNormals_.size(); ++i)
    {
        std::cout << "Normal " << i << ": (" << vertexNormals_[i].x << ", "
                  << vertexNormals_[i].y << ", " << vertexNormals_[i].z << ")\n";
    }
}

void Wireframe::renderTriangle(TGAImage& texture,
                               const Vertex& A,
                               const Vertex& B,
                               const Vertex& C,
                               const TexCoord& texA,
                               const TexCoord& texB,
                               const TexCoord& texC,
                               float intensityA,
                               float intensityB,
                               float intensityC)
{
    int minX{static_cast<int>(std::min({A.x, B.x, C.x}))};
    int maxX{static_cast<int>(std::max({A.x, B.x, C.x}))};
    int minY{static_cast<int>(std::min({A.y, B.y, C.y}))};
    int maxY{static_cast<int>(std::max({A.y, B.y, C.y}))};

    minX = std::clamp(minX, 0, width_ - 1);
    maxX = std::clamp(maxX, 0, width_ - 1);
    minY = std::clamp(minY, 0, height_ - 1);
    maxY = std::clamp(maxY, 0, height_ - 1);

    const TexCoord uv[3]{texA, texB, texC};
    intensityA = std::clamp(intensityA, 0.0f, 1.0f);
    intensityB = std::clamp(intensityB, 0.0f, 1.0f);
    intensityC = std::clamp(intensityC, 0.0f, 1.0f);

    for (int y{minY}; y <= maxY; ++y)
    {
        for (int x{minX}; x <= maxX; ++x)
        {
            const Vertex P{static_cast<float>(x), static_cast<float>(y), 0.0f};
            const Vertex bary{computeBarycentricCoord(A, B, C, P)};

            if (bary.x < 0.0f || bary.y < 0.0f || bary.z < 0.0f)
            {
                continue;
            }

            const float z{bary.x * A.z + bary.y * B.z + bary.z * C.z};
            const int index{y * width_ + x};

            if (z <= zBuffer_[static_cast<std::size_t>(index)])
            {
                continue;
            }

            zBuffer_[static_cast<std::size_t>(index)] = z;

            TexCoord texP{interpolateTexCoordinates(uv, bary)};
            texP.u = std::clamp(texP.u, 0.0f, 1.0f);
            texP.v = std::clamp(texP.v, 0.0f, 1.0f);

            const int texX{std::clamp(static_cast<int>(texP.u * static_cast<float>(texture.get_width() - 1)), 0, texture.get_width() - 1)};
            const int texY{std::clamp(static_cast<int>(texP.v * static_cast<float>(texture.get_height() - 1)), 0, texture.get_height() - 1)};

            const float intensity{intensityA * bary.x + intensityB * bary.y + intensityC * bary.z};
            TGAColor color{texture.get(texX, texY)};
            SDL_Color sdlColor{convertTGAColorToSDLColor(color)};
            sdlColor.r = static_cast<Uint8>(static_cast<float>(sdlColor.r) * intensity);
            sdlColor.g = static_cast<Uint8>(static_cast<float>(sdlColor.g) * intensity);
            sdlColor.b = static_cast<Uint8>(static_cast<float>(sdlColor.b) * intensity);
            sdlColor.a = 255;

            SDL_SetRenderDrawColor(renderer_, sdlColor.r, sdlColor.g, sdlColor.b, sdlColor.a);
            SDL_RenderDrawPoint(renderer_, x, y);
        }
    }
}

void Wireframe::renderMesh(const Vertex& lightDirection, TGAImage& texture, Matrix& projectionMatrix, Matrix& viewModelMatrix)
{
    std::fill(zBuffer_.begin(), zBuffer_.end(), -std::numeric_limits<float>::max());

    for (const Face& face : faces_)
    {
        const Vertex v0{vertices_[face.vertexIndex[0]]};
        const Vertex v1{vertices_[face.vertexIndex[1]]};
        const Vertex v2{vertices_[face.vertexIndex[2]]};

        const TexCoord texA{texCoords_[face.texCoordIndex[0]]};
        const TexCoord texB{texCoords_[face.texCoordIndex[1]]};
        const TexCoord texC{texCoords_[face.texCoordIndex[2]]};

        Vertex norm1{vertexNormals_[face.vertexIndex[0]]};
        Vertex norm2{vertexNormals_[face.vertexIndex[1]]};
        Vertex norm3{vertexNormals_[face.vertexIndex[2]]};
        normalizeVertex(norm1);
        normalizeVertex(norm2);
        normalizeVertex(norm3);

        Matrix mat1{projectionMatrix * (viewModelMatrix * vertexToMatrix(v0))};
        Matrix mat2{projectionMatrix * (viewModelMatrix * vertexToMatrix(v1))};
        Matrix mat3{projectionMatrix * (viewModelMatrix * vertexToMatrix(v2))};

        mat1 = viewportMatrix * mat1;
        mat2 = viewportMatrix * mat2;
        mat3 = viewportMatrix * mat3;

        const Vertex v0Screen{mat1[0][0] / mat1[3][0], height_ - (mat1[1][0] / mat1[3][0]), mat1[2][0] / mat1[3][0]};
        const Vertex v1Screen{mat2[0][0] / mat2[3][0], height_ - (mat2[1][0] / mat2[3][0]), mat2[2][0] / mat2[3][0]};
        const Vertex v2Screen{mat3[0][0] / mat3[3][0], height_ - (mat3[1][0] / mat3[3][0]), mat3[2][0] / mat3[3][0]};

        const float intensityA{dotProduct(norm1, lightDirection)};
        const float intensityB{dotProduct(norm2, lightDirection)};
        const float intensityC{dotProduct(norm3, lightDirection)};

        renderTriangle(texture, v0Screen, v1Screen, v2Screen, texA, texB, texC, intensityA, intensityB, intensityC);
    }
}

void Wireframe::renderWireframe() const
{
    for (const Face& face : faces_)
    {
        for (int i{0}; i < 3; ++i)
        {
            const Vertex v0{vertices_[face.vertexIndex[i]]};
            const Vertex v1{vertices_[face.vertexIndex[(i + 1) % 3]]};

            const int x0{static_cast<int>(((v0.x + 1.0f) * static_cast<float>(width_)) / 2.0f)};
            const int y0{static_cast<int>(((1.0f - v0.y) * static_cast<float>(height_)) / 2.0f)};
            const int x1{static_cast<int>(((v1.x + 1.0f) * static_cast<float>(width_)) / 2.0f)};
            const int y1{static_cast<int>(((1.0f - v1.y) * static_cast<float>(height_)) / 2.0f)};

            drawLine(x0, y0, x1, y1);
        }
    }
}

void Wireframe::drawLine(int x0, int y0, int x1, int y1) const
{
    SDL_RenderDrawLine(renderer_, x0, y0, x1, y1);
}
