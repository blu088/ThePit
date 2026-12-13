#pragma once

#include <cmath>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

struct Camera {
    glm::vec3 position{};
    float yaw = -90, pitch = 0;
    static constexpr float baseFov = 75.f;
    float roll = 0, pitchOffset = 0, fov = baseFov;

    glm::vec3 forward() const {
        float y = glm::radians(yaw);
        float p = glm::radians(glm::clamp(pitch + pitchOffset, -89.f, 89.f));
        return glm::normalize(glm::vec3(std::cos(y) * std::cos(p), std::sin(p),
                                        std::sin(y) * std::cos(p)));
    }
    glm::mat4 view() const {
        const glm::vec3 direction = forward();
        const glm::vec3 right =
            glm::normalize(glm::cross(direction, glm::vec3(0, 1, 0)));
        const glm::vec3 up = glm::cross(right, direction);
        const float bank = glm::radians(roll);
        return glm::lookAt(position, position + direction,
                           up * std::cos(bank) + right * std::sin(bank));
    }
    glm::mat4 projection(float aspect) const {
        return glm::perspective(glm::radians(fov), aspect, 0.05f, 200.0f);
    }
};
