#include "Shader.h"
#include <glm/gtc/type_ptr.hpp>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <vector>

namespace {
std::string readFile(const std::filesystem::path& path, int depth=0)
{
    if(depth>6) throw std::runtime_error("Recursive shader include");
    std::ifstream file(path);
    if (!file) throw std::runtime_error("Cannot open shader file: " + path.u8string());
    std::ostringstream source;
    std::string line;
    while (std::getline(file,line)) {
        constexpr char prefix[]="#include \"";
        if(line.rfind(prefix,0)==0) {
            auto end=line.find('"',sizeof(prefix)-1);
            if(end==std::string::npos) throw std::runtime_error("Malformed shader include");
            source << readFile(path.parent_path()/line.substr(sizeof(prefix)-1,end-sizeof(prefix)+1),depth+1);
        } else source << line << '\n';
    }
    if (file.bad()) throw std::runtime_error("Cannot read shader file: " + path.u8string());
    return source.str();
}

GLuint compile(GLenum type, const std::string& source, const std::filesystem::path& path)
{
    const GLuint shader = glCreateShader(type);
    if (!shader) throw std::runtime_error("Cannot create shader: " + path.u8string());
    const char* text = source.c_str();
    glShaderSource(shader, 1, &text, nullptr);
    glCompileShader(shader);
    GLint success = GL_FALSE;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
    if (!success) {
        GLint length = 0;
        glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &length);
        std::vector<char> log(static_cast<std::size_t>(length > 0 ? length : 1), '\0');
        glGetShaderInfoLog(shader, length, nullptr, log.data());
        glDeleteShader(shader);
        throw std::runtime_error("Shader compilation failed: " + path.u8string() + "\n" + log.data());
    }
    return shader;
}
}

Shader::Shader(const std::filesystem::path& vertexPath, const std::filesystem::path& fragmentPath)
{
    // 先读完两个文件；任一失败都不开始创建 GPU 资源。
    const auto vertexSource = readFile(vertexPath);
    const auto fragmentSource = readFile(fragmentPath);
    GLuint vertex = 0;
    GLuint fragment = 0;
    try {
        vertex = compile(GL_VERTEX_SHADER, vertexSource, vertexPath);
        fragment = compile(GL_FRAGMENT_SHADER, fragmentSource, fragmentPath);
        program_ = glCreateProgram();
        if (!program_) throw std::runtime_error("Cannot create shader program");
        glAttachShader(program_, vertex);
        glAttachShader(program_, fragment);
        glLinkProgram(program_);
        GLint success = GL_FALSE;
        glGetProgramiv(program_, GL_LINK_STATUS, &success);
        if (!success) {
            GLint length = 0;
            glGetProgramiv(program_, GL_INFO_LOG_LENGTH, &length);
            std::vector<char> log(static_cast<std::size_t>(length > 0 ? length : 1), '\0');
            glGetProgramInfoLog(program_, length, nullptr, log.data());
            throw std::runtime_error("Shader link failed: " + vertexPath.u8string() + " + "
                                     + fragmentPath.u8string() + "\n" + log.data());
        }
    } catch (...) {
        // 构造失败时析构函数不会执行，必须清理已创建的中间对象。
        glDeleteShader(vertex);
        glDeleteShader(fragment);
        glDeleteProgram(program_);
        throw;
    }
    glDetachShader(program_, vertex);
    glDetachShader(program_, fragment);
    glDeleteShader(vertex);
    glDeleteShader(fragment);
}

Shader::~Shader() { glDeleteProgram(program_); }
void Shader::use() const { glUseProgram(program_); }
void Shader::setBool(const std::string& name, bool value) const { setInt(name, value ? 1 : 0); }
void Shader::setInt(const std::string& name, int value) const
{ glUniform1i(glGetUniformLocation(program_, name.c_str()), value); }
void Shader::setFloat(const std::string& name, float value) const
{ glUniform1f(glGetUniformLocation(program_, name.c_str()), value); }
void Shader::setVec3(const std::string& name, const glm::vec3& value) const
{ glUniform3fv(glGetUniformLocation(program_, name.c_str()), 1, glm::value_ptr(value)); }
void Shader::setMat4(const std::string& name, const glm::mat4& value) const
{ glUniformMatrix4fv(glGetUniformLocation(program_, name.c_str()), 1, GL_FALSE, glm::value_ptr(value)); }
