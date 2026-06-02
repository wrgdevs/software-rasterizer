#pragma once

#include "ReadObj.h"

// Function to read vertices from an OBJ file
std::vector<Vertex> ObjReader::readVertices(const std::string& filename) {
    std::vector<Vertex> vertices;
    std::ifstream file(filename);
    if (!file.is_open()) throw std::runtime_error("Could not open file: " + filename);
    std::string line;
    while (std::getline(file, line)) {
        if (line.rfind("v ", 0) == 0) vertices.push_back(parseVertex(line));
    }
    file.close();
    return vertices;
}

// Helper function to parse a vertex line
Vertex ObjReader::parseVertex(const std::string& line) {
    std::istringstream iss(line.substr(2)); // Skip the "v "
    Vertex vertex;

    if (!(iss >> vertex.x >> vertex.y >> vertex.z)) {
        throw std::runtime_error("Error parsing vertex: " + line);
    }

    return vertex;
}

// Function to read faces from an OBJ file
std::vector<Face> ObjReader::readFaces(const std::string& filename) {
    std::vector<Face> faces;
    std::ifstream file(filename);
    if (!file.is_open()) throw std::runtime_error("Could not open file: " + filename);
    std::string line;
    while (std::getline(file, line)) {
        if (line.rfind("f ", 0) == 0) {
            parseFaceLine(line, faces);
        }
    }
    file.close();
    std::cout << "faces read (triangulated): " << faces.size() << "\n";
    return faces;
}

// Helper function to parse a face line
void ObjReader::parseFaceLine(const std::string& line, std::vector<Face>& faces) {
    std::istringstream iss(line.substr(2));
    std::vector<int> vIndices, vtIndices;
    std::string token;
    while (iss >> token) {
        size_t pos1 = token.find('/');
        int v = std::stoi(token.substr(0, pos1)) - 1;
        vIndices.push_back(v);

        if (pos1 != std::string::npos) {
            size_t pos2 = token.find('/', pos1 + 1);
            int vt = (pos2 != std::string::npos && pos2 > pos1 + 1) ? std::stoi(token.substr(pos1 + 1, pos2 - pos1 - 1)) - 1 : -1;
            vtIndices.push_back(vt);
        }
        else {
            vtIndices.push_back(-1);
        }
    }

    if (vIndices.size() < 3) return;

    // Fan triangulation (works for triangles and quads)
    for (size_t i = 1; i < vIndices.size() - 1; ++i) {
        Face f{};
        f.vertexIndex[0] = vIndices[0];     f.texCoordIndex[0] = vtIndices[0];
        f.vertexIndex[1] = vIndices[i];     f.texCoordIndex[1] = vtIndices[i];
        f.vertexIndex[2] = vIndices[i + 1]; f.texCoordIndex[2] = vtIndices[i + 1];
        faces.push_back(f);
    }
}

// Function to read texture coordinates from an OBJ file
std::vector<TexCoord> ObjReader::readTexCoords(const std::string& filename) {
    std::cout << "reading texture coordinates\n";
    std::vector<TexCoord> texCoords;
    std::ifstream file(filename);

    if (!file.is_open()) {
        throw std::runtime_error("Could not open file: " + filename);
    }

    std::string line;
    while (std::getline(file, line)) {
        if (line.rfind("vt ", 0) == 0) { // Check if the line starts with "vt "
            texCoords.push_back(parseTexCoord(line));
        }
    }

    file.close();
    std::cout << "texture coordinates read\n";
    return texCoords;
}

// Helper function to parse a texture coordinate line
TexCoord ObjReader::parseTexCoord(const std::string& line) {
    std::istringstream iss(line.substr(3)); // Skip the "vt "
    TexCoord texCoord;

    if (!(iss >> texCoord.u >> texCoord.v)) {
        throw std::runtime_error("Error parsing texture coordinate: " + line);
    }

    return texCoord;
}

// Function to read vertex normals from an OBJ file
std::vector<Vertex> ObjReader::readVertexNormals(const std::string& filename) {
    std::vector<Vertex> vertexNormals;
    std::ifstream file(filename);

    if (!file.is_open()) {
        std::cerr << "Error: Cannot open file " << filename << std::endl;
        return vertexNormals;
    }

    std::string line;
    while (std::getline(file, line)) {
        // Look for lines that start with "vn" for vertex normals
        if (line.substr(0, 2) == "vn") {
            vertexNormals.push_back(parseVertexNormal(line));
        }
    }

    file.close();
    return vertexNormals;
}

// Helper function to parse a vertex normal line
Vertex ObjReader::parseVertexNormal(const std::string& line) {
    Vertex normal;
    std::istringstream iss(line.substr(2)); // Skip the "vn" part

    // Parse the three floats for the normal
    iss >> normal.x >> normal.y >> normal.z;

    return normal;
}