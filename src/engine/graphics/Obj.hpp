#pragma once
#include "Vertex.hpp"
#include <filesystem>
#include <string>
#include <vector>

struct ObjPart {
    std::string name, material;
    std::filesystem::path texture;
    std::vector<Vertex> vertices;
};

std::vector<ObjPart> loadObj(const std::filesystem::path &path);

