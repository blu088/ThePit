#include "Ruin.hpp"

#include <fstream>
#include <glm/gtc/matrix_transform.hpp>
#include <limits>
#include <stdexcept>
#include <unordered_map>

#include <algorithm>
#include <cmath>
#include <random>

namespace {
std::vector<Ruin::Rod> loadSteel(const std::filesystem::path &path) {
    std::unordered_map<std::string, Mesher> objects;
    for (const auto &part : loadObj(path))
        objects[part.name].append(part.vertices);
    const auto read = [&](const std::string &name, vec3 anchor) {
        auto vertices = objects.at(name).build();
        for (auto &v : vertices) {
            v.position -= anchor;
            v.color *= 2.f;
        }
        return vertices;
    };

    std::vector<Ruin::Rod> rods;
    auto anchors = path;
    anchors.replace_extension(".anchors");
    std::ifstream file(anchors);
    std::string name;
    vec3 anchor;
    while (file >> name) {
        if (!(file >> anchor.x >> anchor.y >> anchor.z))
            throw std::runtime_error("invalid steel anchor " + name);
        auto &rod = rods.emplace_back();
        rod.anchor = anchor;
        rod.mesh = read(name, anchor);
        if (name.rfind("Bar", 0) == 0)
            rod.proxy = read(name + "_Collision", anchor);
    }
    if (rods.empty() || !file.eof())
        throw std::runtime_error("cannot read steel anchors " +
                                 anchors.string());
    return rods;
}

enum class Profile { level, dropped, raised };
using Faces = std::vector<std::array<vec3, 3>>;
constexpr float beamNose = 1.f;

std::array<Faces, 3> loadProfiles(const std::filesystem::path &path) {
    const auto parts = loadObj(path);
    std::array<Faces, 3> profiles;
    for (std::size_t i = 0; i < profiles.size(); ++i) {
        const auto name = "Pillar" + std::to_string(i + 1);
        for (const auto &part : parts) {
            if (part.name != name)
                continue;
            const auto &v = part.vertices;
            for (std::size_t j = 0; j < v.size(); j += 3)
                profiles[i].push_back(
                    {v[j].position, v[j + 1].position, v[j + 2].position});
        }
        if (profiles[i].empty())
            throw std::runtime_error("missing pillar profile " + name);
    }
    return profiles;
}

void markLips(std::vector<Vertex> &vertices, std::size_t first) {
    auto begin = vertices.begin() + first;
    const auto &top = *std::max_element(begin, vertices.end(),
                                        [](const Vertex &a, const Vertex &b) {
                                            return a.normal.y < b.normal.y;
                                        });
    vec3 lo = top.position, hi = lo;
    for (auto v = begin; v != vertices.end(); ++v) {
        if (glm::dot(v->normal, top.normal) > .9999f) {
            lo = glm::min(lo, v->position);
            hi = glm::max(hi, v->position);
        }
    }
    const vec3 center = (lo + hi) * .5f, half = (hi - lo) * .5f;
    for (auto v = begin; v != vertices.end(); ++v) {
        if (glm::dot(v->normal, top.normal) > .9999f) {
            v->auxiliary = {half.x, half.z};
            v->uv = {v->position.x - center.x, v->position.z - center.z};
        } else {
            float drop = glm::dot(top.normal, top.position - v->position);
            v->uv = {drop / top.normal.y, 0};
        }
    }
}

Box beam(std::vector<Vertex> &concrete, const std::array<Faces, 3> &profiles,
         Profile profile, vec3 nose, vec3 out, vec3 scale, vec3 tint) {
    const auto first = concrete.size();
    const vec3 side = glm::cross(out, vec3(0, 1, 0));
    Box bounds{vec3(std::numeric_limits<float>::max()),
               vec3(-std::numeric_limits<float>::max())};
    for (auto face : profiles[int(profile)]) {
        for (auto &p : face) {
            p = nose + p.x * scale.x * side +
                vec3(0, (p.y - 1.f) * scale.y, 0) +
                (beamNose - p.z) * scale.z * out;
            bounds.lo = glm::min(bounds.lo, p);
            bounds.hi = glm::max(bounds.hi, p);
        }
        const auto normal =
            glm::normalize(glm::cross(face[1] - face[0], face[2] - face[0]));
        for (const auto &point : face)
            concrete.push_back({point, normal, {}, tint});
    }
    markLips(concrete, first);
    if (profile == Profile::level) {
        const vec3 corner = nose - scale.x * side;
        const vec3 opposite = nose + scale.x * side + out * 11.051f * scale.z;
        for (int axis : {0, 2}) {
            bounds.lo[axis] = std::min(corner[axis], opposite[axis]);
            bounds.hi[axis] = std::max(corner[axis], opposite[axis]);
        }
    }
    return bounds;
}
}

Ruin::Ruin(const std::filesystem::path &assets, unsigned seed) {
    const auto profiles = loadProfiles(assets / "models/Pillar/Pillar.obj");
    steel = loadSteel(assets / "models/Rebar/Rebar1/Rebar1.obj");
    std::mt19937 steelRng(seed ^ 0x51eeba12u);
    const auto sample = [&]() { return float(steelRng() >> 8) / 16777216.f; };
    std::mt19937 rng(seed);
    const auto random = [&](float a, float b) {
        return a + (b - a) * (float(rng() >> 8) / 16777216.f);
    };
    const vec3 stone(.84f, .81f, .77f);
    const auto solid = [&](vec3 center, vec3 size, vec3 tint) {
        const auto first = concrete.size();
        auto box = Mesher{}.box(center, size, tint).build();
        concrete.insert(concrete.end(), box.begin(), box.end());
        markLips(concrete, first);
        shaft.world.boxes.push_back({center - size * .5f, center + size * .5f});
    };
    constexpr float radius = 42.f;
    solid({0, -1.85f, 0}, {98, 3.7f, 98}, stone * .76f);
    const vec3 up(0, 1, 0);
    std::mt19937 gapRng(seed ^ 0x8bf32a41u);
    float height = 0;
    vec3 out(0, 0, 1);
    for (int band = 0; band < 18; ++band) {
        height += random(7.45f, 9.1f);
        const bool distant = band > 0 && !shaft.tiers.back().distant &&
                             gapRng() < gapRng.max() / (band == 1 ? 5u : 4u);
        shaft.tiers.push_back({out, height, distant});
        const bool alongZ = out.z != 0;
        const vec3 side = glm::cross(out, up);
        const float offset = random(-.55f, .55f);
        const float distance =
            distant ? random(14.9f, 15.2f) : random(9.4f, 10.35f);
        const float end = Shaft::radiusAt(height) + distance;
        const float gap = end + random(18.f, 21.f);
        const float width = random(2.5f, 3.8f);
        const float depth = random(1.3f, 2.15f);
        const vec3 axis = side * offset;
        const vec3 nose = axis + out * end + vec3(0, height, 0);
        const vec3 farNose = nose - out * gap + vec3(0, random(-1.6f, 1.5f), 0);
        vec3 spine = axis + out * radius;
        vec3 opposite = axis - out * radius;
        if (alongZ) {
            vec3 &rear = spine.z < 0 ? spine : opposite;
            rear.x =
                rear.x < 0 ? std::min(rear.x, -7.0f) : std::max(rear.x, 7.0f);
            solid({rear.x * .5f, height - 3.1f, rear.z}, {15, 2.8f, 7.6f},
                  stone * .71f);
        }
        solid(spine + vec3(0, 78, 0), {7.5f, 190, 8.8f}, stone * .73f);
        solid(opposite + vec3(0, 79, 0), {8.2f, 192, 7.9f}, stone * .66f);

        const bool unstable = band < 6    ? band == 4
                              : band < 12 ? band % 2 == 0
                                          : band != 15;
        if (unstable)
            fragile.emplace_back();
        auto &span = unstable ? fragile.back().concrete : concrete;
        auto &steelProxy = unstable ? fragile.back().steel : details;
        shaft.world.boxes.push_back(
            beam(span, profiles, Profile::level, nose, out,
                 {width, depth, (radius + 2 - end) / 11.051f}, stone * .91f));
        if (unstable)
            shaft.world.boxes.back().group = int(shaft.world.groups.size());
        shaft.levels.push_back(nose + out * 1.35f);
        const Profile fracture =
            band % 3 == 1 ? Profile::raised : Profile::dropped;
        const float otherLength = (radius + 2 + end - gap) / 11.051f;
        const Box broken =
            beam(concrete, profiles, fracture, farNose, -out,
                 {width * 1.04f, depth, otherLength}, stone * .84f);
        std::vector<Triangle> fragment;
        for (std::size_t i =
                 concrete.size() - profiles[int(fracture)].size() * 3;
             i < concrete.size(); i += 3)
            fragment.push_back({concrete[i].position, concrete[i + 1].position,
                                concrete[i + 2].position});
        const int axisIndex = alongZ ? 2 : 0;
        const float slices =
            std::ceil(broken.hi[axisIndex] - broken.lo[axisIndex]);
        for (int slice = 0; slice < int(slices); ++slice) {
            Box segment = broken;
            segment.lo[axisIndex] = glm::mix(
                broken.lo[axisIndex], broken.hi[axisIndex], slice / slices);
            segment.hi[axisIndex] =
                glm::mix(broken.lo[axisIndex], broken.hi[axisIndex],
                         (slice + 1) / slices);
            const vec3 center = (segment.lo + segment.hi) * .5f;
            const auto top = trace({center.x, broken.hi.y + 1, center.z},
                                   {0, -1, 0}, 35, fragment);
            const auto bottom = trace({center.x, broken.lo.y - 1, center.z},
                                      {0, 1, 0}, 35, fragment);
            if (top && bottom && top->point.y > bottom->point.y) {
                segment.lo.y = bottom->point.y;
                segment.hi.y = top->point.y;
                shaft.world.boxes.push_back(segment);
            }
        }

        const float length = distant ? .54f : 1.45f;
        const glm::mat4 model(glm::vec4(side * width, 0),
                              glm::vec4(up * depth, 0),
                              glm::vec4(-out * length, 0),
                              glm::vec4(nose - up * depth + out * length, 1));
        reinforcement.push_back(
            {model, unstable ? int(fragile.size()) - 1 : -1, {}});
        auto &rods = reinforcement.back().rods;
        for (const auto &bar : steel) {
            const bool wire = bar.proxy.empty();
            const float thickness = .84f + .32f * sample();
            const float stretch = .78f + (distant ? .19f : .39f) * sample();
            auto transform = glm::translate(model, bar.anchor);
            transform =
                glm::scale(transform, vec3(1 / 3.1f, 1 / 1.7f, 1 / 1.45f));
            transform =
                glm::rotate(transform, (sample() - .5f) * (wire ? 1.f : .68f),
                            vec3(0, 0, 1));
            transform =
                glm::rotate(transform, (sample() - .5f) * .23f, vec3(0, 1, 0));
            transform =
                glm::scale(transform, vec3(thickness, thickness, stretch));
            const float zoom = .20f + .07f * sample();
            glm::vec4 crop{sample(), sample(), zoom, zoom};
            if (sample() < .5f)
                crop.z = -zoom;
            if (sample() < .5f)
                crop.w = -zoom;
            rods.push_back({transform, crop});
            for (auto v : bar.proxy) {
                v.position = vec3(transform * glm::vec4(v.position, 1));
                steelProxy.push_back(v);
            }
        }
        rng.discard(12 * 3);
        out = -side;
        if (unstable) {
            auto &faces = shaft.world.groups.emplace_back();
            faces.solidCount = span.size() / 3;
            for (const auto *mesh : {&span, &steelProxy})
                for (std::size_t i = 0; i < mesh->size(); i += 3)
                    faces.surfaces.push_back({(*mesh)[i].position,
                                              (*mesh)[i + 1].position,
                                              (*mesh)[i + 2].position});
        }
    }

    for (std::size_t i = 0; i < shaft.salvage.size(); ++i)
        shaft.salvage[i] = shaft.levels[i * 4 + 1];

    height += 8.f;
    shaft.tiers.push_back({out, height});
    const auto ring = [&](float y, vec3 opening, float flare) {
        const float r = Shaft::radiusAt(y);
        const vec3 extent(r + flare, 0, r + flare);
        shaft.tower.push_back(
            {up * y - extent - glm::min(opening, vec3(0)) * flare,
             up * y + extent - glm::max(opening, vec3(0)) * flare});
    };
    ring(0, {}, 0);
    for (std::size_t i = 1; i < shaft.tiers.size(); ++i) {
        const float y = shaft.tiers[i - 1].top + Shaft::lipHeight;
        ring(y, {}, 0);
        const vec3 opening = shaft.tiers[i].outward;
        if (i % 3 == 1) {
            ring(y, opening, Shaft::lipWidth);
            ring(y + .65f, opening, Shaft::lipWidth);
            ring(y + 1.05f, opening, .48f);
            ring(y + 2.65f, {}, 0);
        } else if (i % 3 == 2) {
            ring(y, opening, .76f);
            ring(y + .22f, opening, .76f);
            ring(y + .85f, {}, 0);
        } else {
            ring(y, opening, Shaft::lipWidth);
            ring(y + 2.7f, {}, 0);
        }
    }
    const float shoulder = height + 4.f;
    ring(shoulder, {}, 0);
    const vec3 apex = up * (shoulder + 7.f);
    shaft.tower.push_back({apex, apex});
    const auto corners = [](const Shaft::Ring &r) {
        return std::array<vec3, 4>{r.lo, vec3(r.lo.x, r.lo.y, r.hi.z), r.hi,
                                   vec3(r.hi.x, r.lo.y, r.lo.z)};
    };
    for (std::size_t i = 1; i < shaft.tower.size(); ++i) {
        const auto lower = corners(shaft.tower[i - 1]);
        const auto upper = corners(shaft.tower[i]);
        for (int j = 0; j < 4; ++j) {
            const int k = (j + 1) % 4;
            const vec3 cross =
                glm::cross(lower[k] - lower[j], upper[k] - lower[j]);
            if (glm::length(cross) < .0001f)
                continue;
            const vec3 normal = glm::normalize(cross);
            const vec3 tint = stone * (upper[j] == apex ? .94f : 1.12f);
            const auto vertex = [&](vec3 point) {
                concrete.push_back(
                    {point, normal, {upper[j].y - point.y, 0}, tint});
            };
            vertex(lower[j]);
            vertex(lower[k]);
            vertex(upper[k]);
            if (upper[j] != apex) {
                vertex(lower[j]);
                vertex(upper[k]);
                vertex(upper[j]);
            }
        }
    }
    shaft.start = {0, 0, Shaft::radiusAt(0) + 1.55f};
    const vec3 exitNose(0, height, -Shaft::radiusAt(height) - 3.5f);
    shaft.world.boxes.push_back(beam(concrete, profiles, Profile::level,
                                     exitNose, {0, 0, -1}, {4.25f, 1.7f, 2.8f},
                                     stone * .92f));
    shaft.levels.push_back(exitNose + vec3(0, 0, -1.35f));
    shaft.exit = {{-1.85f, height - .12f, -32.f},
                  {1.85f, height + .25f, -26.f}};
    aperture = {height + 18.f, -22.f, 8.f, 6.f};
    solid({-9.f, height + 4.f, -26.f}, {14, 20, 12}, stone * .73f);
    solid({9.f, height + 4.f, -26.f}, {14, 20, 12}, stone * .71f);
    solid({0, height + 18.f, -26.f}, {32, 6, 12}, stone * .69f);
    Mesher background;
    background.quad({-2, height, -32.05f}, {2, height, -32.05f},
                    {2, height + 15.f, -32.05f}, {-2, height + 15.f, -32.05f},
                    {.98f, .96f, .93f});
    const float roofY = aperture.x + 1.65f;
    for (float sign : {-1.f, 1.f})
        solid({sign * 27.5f, roofY, 0}, {43, 3.3f, 98}, stone * .73f);
    solid({0, roofY, -35.5f}, {12, 3.3f, 27}, stone * .73f);
    solid({0, roofY, 28.5f}, {12, 3.3f, 41}, stone * .73f);
    const float skyY = aperture.x + 3.35f;
    background.quad({-6.f, skyY, -22.f}, {6.f, skyY, -22.f}, {6.f, skyY, 8.f},
                    {-6.f, skyY, 8.f}, {.92f, .93f, .94f});
    sky = background.build();
    for (int side : {-1, 1}) {
        solid({side * 53.f, height * .45f, 0}, {8, height + 62, 98},
              stone * .50f);
        solid({0, height * .45f, side * 53.f}, {98, height + 62, 8},
              stone * .45f);
    }
    shaft.world.fixed.solidCount = concrete.size() / 3;
    for (const auto *mesh : {&concrete, &details})
        for (std::size_t i = 0; i < mesh->size(); i += 3)
            shaft.world.fixed.surfaces.push_back({(*mesh)[i].position,
                                                  (*mesh)[i + 1].position,
                                                  (*mesh)[i + 2].position});
}
