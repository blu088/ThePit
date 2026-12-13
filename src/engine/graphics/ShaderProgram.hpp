#pragma once

#include <array>
#include <filesystem>
#include <glad/glad.h>
#include <glm/glm.hpp>
#include <string>
#include <unordered_map>

class ShaderProgram {
  public:
    ShaderProgram(const std::filesystem::path &vertex,
                  const std::filesystem::path &fragment,
                  const std::filesystem::path &fragmentHeader = {});
    ~ShaderProgram();
    ShaderProgram(const ShaderProgram &) = delete;
    ShaderProgram &operator=(const ShaderProgram &) = delete;

    ShaderProgram &use();
    ShaderProgram &set(const char *name, int value);
    ShaderProgram &set(const char *name, float value);
    ShaderProgram &set(const char *name, glm::vec2 value);
    ShaderProgram &set(const char *name, glm::vec3 value);
    ShaderProgram &set(const char *name, glm::vec4 value);
    ShaderProgram &set(const char *name, const glm::mat4 &value);
    ShaderProgram &texture(const char *name, GLuint id, int unit = 0);

    template <typename T, std::size_t N>
    ShaderProgram &set(const char *name, const std::array<T, N> &values) {
        return setArray(name, values.data(), N);
    }

    template <typename T, std::size_t N>
    ShaderProgram &set(const char *name, const T (&values)[N]) {
        return setArray(name, values, N);
    }

  private:
    GLuint id;
    std::unordered_map<std::string, GLint> locations;
    GLint location(const char *name);
    ShaderProgram &setArray(const char *name, const glm::vec3 *values,
                            GLsizei count);
    ShaderProgram &setArray(const char *name, const glm::vec4 *values,
                            GLsizei count);
};
