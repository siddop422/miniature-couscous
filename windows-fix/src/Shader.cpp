#include "Shader.hpp"
#include "EmbeddedShaders.hpp"
#include <filesystem>
#include <fstream>
#include <sstream>
#include <iostream>
#include <vector>

namespace vg {

Shader::~Shader() {
    if (program_ != 0 && gl::deleteProgram) {
        gl::deleteProgram(program_);
    }
}

static std::string readFileText(const std::string& path) {
    std::ifstream f(path);
    if (!f.is_open()) return {};
    std::stringstream ss;
    ss << f.rdbuf();
    return ss.str();
}

GLuint Shader::compile(GLenum type, const std::string& src) {
    GLuint sh = gl::createShader(type);
    const char* c = src.c_str();
    gl::shaderSource(sh, 1, &c, nullptr);
    gl::compileShader(sh);
    GLint ok = 0;
    gl::getShaderiv(sh, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        GLint len = 0;
        gl::getShaderiv(sh, GL_INFO_LOG_LENGTH, &len);
        std::vector<char> log(std::max(len, 1));
        gl::getShaderInfoLog(sh, GLsizei(log.size()), nullptr, log.data());
        std::cerr << "[Shader compile error] " << log.data() << "\n";
        gl::deleteShader(sh);
        return 0;
    }
    return sh;
}

static std::string embeddedShaderForPath(const std::string& path) {
    const std::string name = std::filesystem::path(path).filename().string();
    if (name == "world.vert") return embedded::worldVert;
    if (name == "world.frag") return embedded::worldFrag;
    if (name == "sky.vert") return embedded::skyVert;
    if (name == "sky.frag") return embedded::skyFrag;
    if (name == "hud.vert") return embedded::hudVert;
    if (name == "hud.frag") return embedded::hudFrag;
    return {};
}

bool Shader::loadFromFiles(const std::string& vertPath, const std::string& fragPath) {
    // Prefer editable files when present, but fall back to embedded source for a one-file EXE.
    std::string vs = readFileText(vertPath);
    std::string fs = readFileText(fragPath);
    if (vs.empty()) vs = embeddedShaderForPath(vertPath);
    if (fs.empty()) fs = embeddedShaderForPath(fragPath);
    if (vs.empty() || fs.empty()) {
        std::cerr << "[Shader] Missing shader source: " << vertPath << " or " << fragPath << "\n";
        return false;
    }
    return loadFromSource(vs, fs);
}

bool Shader::loadFromSource(const std::string& vertSrc, const std::string& fragSrc) {
    GLuint vs = compile(GL_VERTEX_SHADER, vertSrc);
    GLuint fs = compile(GL_FRAGMENT_SHADER, fragSrc);
    if (!vs || !fs) return false;

    program_ = gl::createProgram();
    gl::attachShader(program_, vs);
    gl::attachShader(program_, fs);
    gl::linkProgram(program_);
    gl::deleteShader(vs);
    gl::deleteShader(fs);

    GLint ok = 0;
    gl::getProgramiv(program_, GL_LINK_STATUS, &ok);
    if (!ok) {
        GLint len = 0;
        gl::getProgramiv(program_, GL_INFO_LOG_LENGTH, &len);
        std::vector<char> log(std::max(len, 1));
        gl::getProgramInfoLog(program_, GLsizei(log.size()), nullptr, log.data());
        std::cerr << "[Shader link error] " << log.data() << "\n";
        gl::deleteProgram(program_);
        program_ = 0;
        return false;
    }
    locCache_.clear();
    return true;
}

void Shader::use() const { gl::useProgram(program_); }

GLint Shader::loc(const std::string& name) const {
    auto it = locCache_.find(name);
    if (it != locCache_.end()) return it->second;
    GLint l = gl::getUniformLocation(program_, name.c_str());
    locCache_[name] = l;
    return l;
}

void Shader::setInt(const std::string& name, int v) const { gl::uniform1i(loc(name), v); }
void Shader::setFloat(const std::string& name, float v) const { gl::uniform1f(loc(name), v); }
void Shader::setVec2(const std::string& name, float x, float y) const { gl::uniform2f(loc(name), x, y); }
void Shader::setVec3(const std::string& name, const Vec3& v) const { gl::uniform3f(loc(name), v.x, v.y, v.z); }
void Shader::setVec4(const std::string& name, const Vec4& v) const { gl::uniform4f(loc(name), v.x, v.y, v.z, v.w); }
void Shader::setMat4(const std::string& name, const Mat4& m) const { gl::uniformMatrix4fv(loc(name), 1, GL_FALSE, m.m); }
void Shader::setVec3Array(const std::string& name, int count, const Vec3* arr) const {
    if (count > 0) gl::uniform3fv(loc(name), count, &arr[0].x);
}
void Shader::setFloatArray(const std::string& name, int count, const float* arr) const {
    for (int i = 0; i < count; ++i) {
        gl::uniform1f(loc(name + "[" + std::to_string(i) + "]"), arr[i]);
    }
}

} // namespace vg
