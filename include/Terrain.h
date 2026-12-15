#pragma once
#include <glad/glad.h>
#include "TerrainMesh.h"

class Terrain {
public:
    explicit Terrain(const TerrainMesh& mesh);
    ~Terrain();
    Terrain(const Terrain&) = delete;
    Terrain& operator=(const Terrain&) = delete;
    void draw() const;
private:
    GLsizei indexCount_ = 0;
    GLuint vao_ = 0;
    GLuint vbo_ = 0;
    GLuint ebo_ = 0;
};
