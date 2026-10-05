#pragma once
#include <glad/glad.h>
#include <filesystem>

class Texture2D {
public:
    explicit Texture2D(const std::filesystem::path& path,
                       GLenum wrapS = GL_REPEAT, GLenum wrapT = GL_CLAMP_TO_EDGE,
                       bool generateMipmaps = true);
    ~Texture2D();
    Texture2D(const Texture2D&) = delete;
    Texture2D& operator=(const Texture2D&) = delete;
    void bind(unsigned int unit = 0) const;
private:
    GLuint texture_ = 0;
};
