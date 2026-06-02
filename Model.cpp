#include "Model.h"

#include <algorithm>
#include <iostream>
#include <limits>

Model::Model(const std::string& objFile, SDL_Renderer* renderer, int screenWidth, int screenHeight)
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

const std::vector<Face>& Model::getFaces() const
{
    return faces_;
}

const std::vector<Vertex>& Model::getVertices() const
{
    return vertices_;
}

const std::vector<TexCoord>& Model::getTexCoords() const
{
    return texCoords_;
}

const std::vector<Vertex>& Model::getVertexNormals() const
{
    return vertexNormals_;
}

float* Model::getZBuffer()
{
    return zBuffer_.data();
}

const float* Model::getZBuffer() const
{
    return zBuffer_.data();
}

void Model::clearZBuffer()
{
    std::fill(zBuffer_.begin(), zBuffer_.end(), -std::numeric_limits<float>::max());
}
