#include "Texture2D.h"
#include <stb_image.h>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <sstream>

namespace {
void checkGlError(const std::string& path, const char* operation)
{
    GLenum error = glGetError();
    if (error == GL_NO_ERROR) return;
    std::ostringstream message;
    message << "Texture OpenGL failure: " << path << "\n" << operation;
    // 消费本次操作的错误，避免后续误把残留错误归因于另一项操作。
    do {
        message << " [0x" << std::hex << error << "]";
        if (error == GL_OUT_OF_MEMORY) message << " GL_OUT_OF_MEMORY";
        if (error == GL_INVALID_ENUM) message << " GL_INVALID_ENUM";
        if (error == GL_INVALID_VALUE) message << " GL_INVALID_VALUE";
        if (error == GL_INVALID_OPERATION) message << " GL_INVALID_OPERATION";
        error = glGetError();
    } while (error != GL_NO_ERROR);
    throw std::runtime_error(message.str());
}
}

Texture2D::Texture2D(const std::filesystem::path& path, GLenum wrapS, GLenum wrapT,
                     bool generateMipmaps)
{
    const std::string imagePath = path.u8string();
    int width = 0;
    int height = 0;
    int channels = 0;
    // 本项目 v=0 对应北极；图片首行是顶部，上传首行也对应 v=0，无需翻转。
    stbi_set_flip_vertically_on_load(false);
    std::unique_ptr<stbi_uc, decltype(&stbi_image_free)> pixels(
        stbi_load(imagePath.c_str(), &width, &height, &channels, 0), stbi_image_free);
    if (!pixels) {
        const char* reason = stbi_failure_reason();
        throw std::runtime_error("Texture loading failed: " + imagePath + "\n"
                                 + (reason ? reason : "Unknown image error"));
    }

    GLenum format = GL_RGB;
    GLint internalFormat = GL_RGB8;
    const char* formatName = "GL_RGB";
    switch (channels) {
    case 1: format = GL_RED; internalFormat = GL_R8; formatName = "GL_RED"; break;
    case 2: format = GL_RG; internalFormat = GL_RG8; formatName = "GL_RG"; break;
    case 3: break;
    case 4: format = GL_RGBA; internalFormat = GL_RGBA8; formatName = "GL_RGBA"; break;
    default: throw std::runtime_error("Unsupported texture channels: " + imagePath);
    }
    GLint maxSize = 0;
    glGetIntegerv(GL_MAX_TEXTURE_SIZE, &maxSize);
    if (width <= 0 || height <= 0 || width > maxSize || height > maxSize)
        throw std::runtime_error("Texture dimensions exceed OpenGL limits: " + imagePath);

    // 上传要求未绑定 pixel-unpack buffer，row length/skip 保持默认值。
    // 项目当前符合该条件；alignment 和当前单元绑定由本函数保存恢复。
    checkGlError(imagePath, "Before texture upload (pre-existing GL errors)");
    GLint previousBinding = 0;
    GLint previousUnpackAlignment = 4;
    glGetIntegerv(GL_TEXTURE_BINDING_2D, &previousBinding);
    glGetIntegerv(GL_UNPACK_ALIGNMENT, &previousUnpackAlignment);
    checkGlError(imagePath, "Read upload state");
    const auto restoreState = [&]() {
        glPixelStorei(GL_UNPACK_ALIGNMENT, previousUnpackAlignment);
        glBindTexture(GL_TEXTURE_2D, static_cast<GLuint>(previousBinding));
    };

    GLuint pendingTexture = 0;
    try {
        glGenTextures(1, &pendingTexture);
        checkGlError(imagePath, "glGenTextures");
        if (!pendingTexture) throw std::runtime_error("Cannot create OpenGL texture: " + imagePath);
        glBindTexture(GL_TEXTURE_2D, pendingTexture);
        // RGB 行长度不一定是 4 的倍数；上传期间按字节对齐，随后恢复。
        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
        checkGlError(imagePath, "Prepare texture upload");
        glTexImage2D(GL_TEXTURE_2D, 0, internalFormat, width, height, 0,
                     format, GL_UNSIGNED_BYTE, pixels.get());
        checkGlError(imagePath, "glTexImage2D");
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, static_cast<GLint>(wrapS));
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, static_cast<GLint>(wrapT));
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER,
                        generateMipmaps ? GL_LINEAR_MIPMAP_LINEAR : GL_LINEAR);
        // 灰度图在 RGB 三通道显示；双通道灰度+alpha 保留第二通道为 alpha。
        if (channels <= 2) {
            const GLint swizzle[] = {GL_RED, GL_RED, GL_RED, channels == 2 ? GL_GREEN : GL_ONE};
            glTexParameteriv(GL_TEXTURE_2D, GL_TEXTURE_SWIZZLE_RGBA, swizzle);
        }
        checkGlError(imagePath, "Configure texture parameters");
        if (generateMipmaps) {
            glGenerateMipmap(GL_TEXTURE_2D);
            checkGlError(imagePath, "glGenerateMipmap");
        }
        restoreState();
        checkGlError(imagePath, "Restore upload state");
        std::cout << "Texture loaded: path=" << imagePath << ", width=" << width
                  << ", height=" << height << ", channels=" << channels
                  << ", format=" << formatName << std::endl;
        // 构造完成才交接所有权；日志等后续操作抛异常也能回收临时纹理。
        texture_ = pendingTexture;
    } catch (...) {
        restoreState();
        glDeleteTextures(1, &pendingTexture);
        throw;
    }
    // pixels 在构造结束时释放；之后只保留 GL 纹理对象。
}

Texture2D::~Texture2D() { glDeleteTextures(1, &texture_); }

void Texture2D::bind(unsigned int unit) const
{
    glActiveTexture(GL_TEXTURE0 + unit);
    glBindTexture(GL_TEXTURE_2D, texture_);
}
