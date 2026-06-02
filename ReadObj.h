#pragma once
#include "Structs.h"
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <stdio.h>
#include <string>
#include <vector>

class ObjReader {
public:
    static std::vector<Vertex> readVertices(const std::string& filename);
    static std::vector<Face> readFaces(const std::string& filename);
    static std::vector<TexCoord> readTexCoords(const std::string& filename);
    static std::vector<Vertex> readVertexNormals(const std::string& filename);

private:
    static Vertex parseVertex(const std::string& line);
    static TexCoord parseTexCoord(const std::string& line);
    static Vertex parseVertexNormal(const std::string& line);
    static void parseFaceLine(const std::string& line, std::vector<Face>& faces);
};