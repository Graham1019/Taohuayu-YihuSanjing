#pragma once
#include <glad/glad.h>

class SphereMesh {
public:
    explicit SphereMesh(float radius = 50.0f, unsigned int longitudeSegments = 64,
                        unsigned int latitudeSegments = 32);
    ~SphereMesh();
    SphereMesh(const SphereMesh&) = delete;
    SphereMesh& operator=(const SphereMesh&) = delete;
    void draw() const;
private:
    GLuint vao_ = 0;
    GLuint vbo_ = 0;
    GLuint ebo_ = 0;
    GLsizei indexCount_ = 0;
};
