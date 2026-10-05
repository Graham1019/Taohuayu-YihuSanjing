#pragma once
#include <glad/glad.h>

class Ground {
public:
    static constexpr float HALF_SIZE = 10.0f;
    Ground();
    ~Ground();
    Ground(const Ground&) = delete;
    Ground& operator=(const Ground&) = delete;
    void draw() const;
private:
    GLuint vao_ = 0;
    GLuint vbo_ = 0;
    GLuint ebo_ = 0;
};
