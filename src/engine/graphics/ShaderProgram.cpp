#include "ShaderProgram.hpp"

#include <fstream>
#include <glm/gtc/type_ptr.hpp>
#include <stdexcept>

namespace {
std::string read(const std::filesystem::path &path) {
    std::ifstream file(path);
    if (!file)
        throw std::runtime_error("cannot open " + path.string());
    return {std::istreambuf_iterator<char>(file), {}};
}

void attach(GLuint program, GLenum type, const std::filesystem::path &path,
            const std::filesystem::path &header = {}) {
    auto source = read(path);
    if (!header.empty()) {
        const auto line =
            source.rfind("#version", 0) == 0 ? source.find('\n') + 1 : 0;
        source.insert(line, read(header) + "\n");
    }
    const char *data = source.c_str();
    const GLuint shader = glCreateShader(type);
    glShaderSource(shader, 1, &data, nullptr);
    glCompileShader(shader);
    GLint ok;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        char log[2048]{};
        glGetShaderInfoLog(shader, sizeof(log), nullptr, log);
        glDeleteShader(shader);
        throw std::runtime_error(path.string() + " " + log);
    }
    glAttachShader(program, shader);
    glDeleteShader(shader);
}
}

ShaderProgram::ShaderProgram(const std::filesystem::path &vertex,
                             const std::filesystem::path &fragment,
                             const std::filesystem::path &fragmentHeader)
    : id(glCreateProgram()) {
    try {
        attach(id, GL_VERTEX_SHADER, vertex);
        attach(id, GL_FRAGMENT_SHADER, fragment, fragmentHeader);
        glLinkProgram(id);
        GLint ok;
        glGetProgramiv(id, GL_LINK_STATUS, &ok);
        if (!ok) {
            char log[2048]{};
            glGetProgramInfoLog(id, sizeof(log), nullptr, log);
            throw std::runtime_error(fragment.string() + " " + log);
        }
    } catch (...) {
        glDeleteProgram(id);
        throw;
    }
}

ShaderProgram::~ShaderProgram() { glDeleteProgram(id); }

GLint ShaderProgram::location(const char *name) {
    auto [it, added] = locations.try_emplace(name);
    if (added)
        it->second = glGetUniformLocation(id, name);
    return it->second;
}

ShaderProgram &ShaderProgram::use() {
    glUseProgram(id);
    return *this;
}

ShaderProgram &ShaderProgram::set(const char *name, int value) {
    glUniform1i(location(name), value);
    return *this;
}

ShaderProgram &ShaderProgram::set(const char *name, float value) {
    glUniform1f(location(name), value);
    return *this;
}

ShaderProgram &ShaderProgram::set(const char *name, glm::vec2 value) {
    glUniform2fv(location(name), 1, glm::value_ptr(value));
    return *this;
}

ShaderProgram &ShaderProgram::set(const char *name, glm::vec3 value) {
    return setArray(name, &value, 1);
}

ShaderProgram &ShaderProgram::set(const char *name, glm::vec4 value) {
    return setArray(name, &value, 1);
}

ShaderProgram &ShaderProgram::set(const char *name, const glm::mat4 &value) {
    glUniformMatrix4fv(location(name), 1, GL_FALSE, glm::value_ptr(value));
    return *this;
}

ShaderProgram &ShaderProgram::setArray(const char *name,
                                       const glm::vec3 *values, GLsizei count) {
    static_assert(sizeof(glm::vec3) == 3 * sizeof(float));
    if (count)
        glUniform3fv(location(name), count, glm::value_ptr(*values));
    return *this;
}

ShaderProgram &ShaderProgram::setArray(const char *name,
                                       const glm::vec4 *values, GLsizei count) {
    static_assert(sizeof(glm::vec4) == 4 * sizeof(float));
    if (count)
        glUniform4fv(location(name), count, glm::value_ptr(*values));
    return *this;
}

ShaderProgram &ShaderProgram::texture(const char *name, GLuint texture,
                                      int unit) {
    glActiveTexture(GL_TEXTURE0 + unit);
    glBindTexture(GL_TEXTURE_2D, texture);
    glActiveTexture(GL_TEXTURE0);
    return set(name, unit);
}
