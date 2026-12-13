#include "Obj.hpp"

#include <charconv>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <string_view>
#include <unordered_map>

using glm::vec3;

namespace {
std::size_t indexOf(std::string_view text, std::size_t count) {
    int index = 0;
    const auto end = text.data() + text.size();
    const auto result = std::from_chars(text.data(), end, index);
    if (result.ec != std::errc{} || result.ptr != end || !index)
        throw std::runtime_error("invalid obj index");
    const auto offset = index > 0 ? std::size_t(index - 1) : count + index;
    if (offset >= count)
        throw std::runtime_error("obj index out of range");
    return offset;
}

std::string rest(std::istream &in) {
    std::string text;
    std::getline(in >> std::ws, text);
    text.erase(text.find_last_not_of(" \t\r") + 1);
    return text;
}

using Textures = std::unordered_map<std::string, std::filesystem::path>;
void readMaterials(const std::filesystem::path &path, Textures &textures) {
    std::ifstream file(path);
    std::string line, name;
    while (std::getline(file, line)) {
        std::istringstream in(line.substr(0, line.find('#')));
        std::string key;
        in >> key;
        if (key == "newmtl")
            name = rest(in);
        else if (key == "map_Kd")
            textures[name] = path.parent_path() / rest(in);
    }
}

struct ObjData {
    std::vector<vec3> positions, normals, colors;
    std::vector<glm::vec2> uvs;
    std::vector<Vertex> face;

    void readFace(std::istream &in, std::vector<Vertex> &out) {
        face.clear();
        std::string token;
        while (in >> token) {
            std::string_view ref(token);
            const auto slash = ref.find('/');
            const auto v = indexOf(ref.substr(0, slash), positions.size());
            Vertex corner{positions[v], {}, {}, colors[v]};
            if (slash != ref.npos) {
                ref.remove_prefix(slash + 1);
                const auto split = ref.find('/');
                if (split != 0)
                    corner.uv = uvs[indexOf(ref.substr(0, split), uvs.size())];
                if (split != ref.npos)
                    corner.normal =
                        normals[indexOf(ref.substr(split + 1), normals.size())];
            }
            face.push_back(corner);
        }
        if (face.size() < 3)
            throw std::runtime_error("incomplete face");
        for (std::size_t i = 2; i < face.size(); ++i) {
            const auto &a = face[0], &b = face[i - 1], &c = face[i];
            const auto n =
                glm::cross(b.position - a.position, c.position - a.position);
            for (auto corner : {a, b, c}) {
                if (corner.normal == vec3(0) && n != vec3(0))
                    corner.normal = glm::normalize(n);
                out.push_back(corner);
            }
        }
    }
};
}

std::vector<ObjPart> loadObj(const std::filesystem::path &path) {
    std::ifstream file(path);
    if (!file)
        throw std::runtime_error("cannot open " + path.string());
    std::vector<ObjPart> parts;
    ObjData data;
    Textures textures;
    std::string line, name, material;
    int number = 0;
    try {
        while (std::getline(file, line)) {
            ++number;
            std::istringstream in(line.substr(0, line.find('#')));
            std::string key;
            if (!(in >> key))
                continue;
            if (key == "v" || key == "vn") {
                vec3 p;
                if (!(in >> p.x >> p.y >> p.z))
                    throw std::runtime_error("invalid vector");
                if (key == "vn") {
                    data.normals.push_back(p);
                } else {
                    data.positions.push_back(p);
                    vec3 color;
                    if (!(in >> color.r >> color.g >> color.b))
                        color = vec3(1);
                    data.colors.push_back(color);
                }
            } else if (key == "vt") {
                glm::vec2 uv;
                if (!(in >> uv.x >> uv.y))
                    throw std::runtime_error("invalid uv");
                data.uvs.emplace_back(uv.x, 1.f - uv.y);
            } else if (key == "o" || key == "g") {
                name = rest(in);
            } else if (key == "mtllib") {
                readMaterials(path.parent_path() / rest(in), textures);
            } else if (key == "usemtl") {
                material = rest(in);
            } else if (key == "f") {
                if (parts.empty() || parts.back().name != name ||
                    parts.back().material != material)
                    parts.push_back({name, material, {}, {}});
                data.readFace(in, parts.back().vertices);
            }
        }
    } catch (const std::runtime_error &error) {
        throw std::runtime_error(path.string() + " " + std::to_string(number) +
                                 " " + error.what());
    }
    if (parts.empty())
        throw std::runtime_error("no faces in " + path.string());
    for (auto &part : parts)
        part.texture = textures[part.material];
    return parts;
}
