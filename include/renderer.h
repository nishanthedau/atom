#pragma once

#include "camera.h"

#include <GL/glew.h>

#include <cstddef>
#include <vector>

class Renderer {
public:
    Renderer() = default;
    ~Renderer();

    Renderer(const Renderer&) = delete;
    Renderer& operator=(const Renderer&) = delete;

    bool initialize();
    void shutdown();

    void set_viewport(int width, int height);
    void upload_particles(const std::vector<float>& vertices);

    void render(const Camera& camera,
                std::size_t particle_count,
                bool show_grid,
                float point_size);

private:
    bool compile_shaders();

    GLuint program_ = 0;
    GLuint particle_vao_ = 0;
    GLuint particle_vbo_ = 0;
    GLuint nucleus_vao_ = 0;
    GLuint nucleus_vbo_ = 0;
    GLuint grid_vao_ = 0;
    GLuint grid_vbo_ = 0;
    std::size_t grid_vertex_count_ = 0;
    bool initialized_ = false;
};
