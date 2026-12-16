#include "renderer.h"
#include "shaders.h"

#include <glm/gtc/type_ptr.hpp>

#include <cmath>
#include <cstdio>
#include <vector>

namespace {

constexpr std::size_t kFloatsPerVertex = 6;

GLuint compile_shader(GLenum type, const char* source){
    const GLuint shader = glCreateShader(type);
    glShaderSource(shader, 1, &source, nullptr);
    glCompileShader(shader);

    GLint compiled = GL_FALSE;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &compiled);
    if(compiled != GL_TRUE){
        char log[2048];
        glGetShaderInfoLog(shader, sizeof(log), nullptr, log);
        std::fprintf(stderr, "shader compile error: %s\n", log);
        glDeleteShader(shader);
        return 0;
    }
    return shader;
}

void add_line(std::vector<float>& vertices,
              float x1, float y1, float z1,
              float x2, float y2, float z2,
              float r, float g, float b){
    vertices.push_back(x1); vertices.push_back(y1); vertices.push_back(z1);
    vertices.push_back(r); vertices.push_back(g); vertices.push_back(b);
    vertices.push_back(x2); vertices.push_back(y2); vertices.push_back(z2);
    vertices.push_back(r); vertices.push_back(g); vertices.push_back(b);
}

std::vector<float> make_grid(){
    std::vector<float> vertices;
    constexpr float size = 40.0f;
    constexpr int divisions = 20;
    const float step = size / divisions;
    const float half = size * 0.5f;
    const int middle = divisions / 2;

    for(int i = 0; i <= divisions; ++i){
        const float coordinate = -half + static_cast<float>(i) * step;
        const bool center = (i == middle);

        add_line(vertices, -half, 0.0f, coordinate, half, 0.0f, coordinate,
                 center ? 0.45f : 0.11f, center ? 0.12f : 0.11f, center ? 0.12f : 0.15f);
        add_line(vertices, coordinate, 0.0f, -half, coordinate, 0.0f, half,
                 center ? 0.12f : 0.11f, center ? 0.35f : 0.11f, center ? 0.55f : 0.15f);
    }

    add_line(vertices, 0.0f, -half, 0.0f, 0.0f, half, 0.0f,
             0.12f, 0.40f, 0.16f);
    return vertices;
}

} 

Renderer::~Renderer(){
    shutdown();
}

bool Renderer::compile_shaders(){
    const GLuint vertex = compile_shader(GL_VERTEX_SHADER, shaders::particle_vertex);
    const GLuint fragment = compile_shader(GL_FRAGMENT_SHADER, shaders::particle_fragment);
    if(vertex == 0 || fragment == 0){
        if(vertex != 0) glDeleteShader(vertex);
        if(fragment != 0) glDeleteShader(fragment);
        return false;
    }

    program_ = glCreateProgram();
    glAttachShader(program_, vertex);
    glAttachShader(program_, fragment);
    glLinkProgram(program_);
    glDeleteShader(vertex);
    glDeleteShader(fragment);

    GLint linked = GL_FALSE;
    glGetProgramiv(program_, GL_LINK_STATUS, &linked);
    if(linked != GL_TRUE){
        char log[2048];
        glGetProgramInfoLog(program_, sizeof(log), nullptr, log);
        std::fprintf(stderr, "shader link error: %s\n", log);
        glDeleteProgram(program_);
        program_ = 0;
        return false;
    }
    return true;
}

bool Renderer::initialize(){
    if(!compile_shaders()){
        return false;
    }

    glGenVertexArrays(1, &particle_vao_);
    glGenBuffers(1, &particle_vbo_);
    glBindVertexArray(particle_vao_);
    glBindBuffer(GL_ARRAY_BUFFER, particle_vbo_);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE,
                          static_cast<GLsizei>(kFloatsPerVertex * sizeof(float)),
                          reinterpret_cast<void*>(0));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE,
                          static_cast<GLsizei>(kFloatsPerVertex * sizeof(float)),
                          reinterpret_cast<void*>(3 * sizeof(float)));

    const float nucleus[] = {0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f};
    glGenVertexArrays(1, &nucleus_vao_);
    glGenBuffers(1, &nucleus_vbo_);
    glBindVertexArray(nucleus_vao_);
    glBindBuffer(GL_ARRAY_BUFFER, nucleus_vbo_);
    glBufferData(GL_ARRAY_BUFFER, sizeof(nucleus), nucleus, GL_STATIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE,
                          static_cast<GLsizei>(kFloatsPerVertex * sizeof(float)),
                          reinterpret_cast<void*>(0));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE,
                          static_cast<GLsizei>(kFloatsPerVertex * sizeof(float)),
                          reinterpret_cast<void*>(3 * sizeof(float)));

    const std::vector<float> grid = make_grid();
    grid_vertex_count_ = grid.size() / kFloatsPerVertex;
    glGenVertexArrays(1, &grid_vao_);
    glGenBuffers(1, &grid_vbo_);
    glBindVertexArray(grid_vao_);
    glBindBuffer(GL_ARRAY_BUFFER, grid_vbo_);
    glBufferData(GL_ARRAY_BUFFER,
                 static_cast<GLsizeiptr>(grid.size() * sizeof(float)),
                 grid.data(), GL_STATIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE,
                          static_cast<GLsizei>(kFloatsPerVertex * sizeof(float)),
                          reinterpret_cast<void*>(0));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE,
                          static_cast<GLsizei>(kFloatsPerVertex * sizeof(float)),
                          reinterpret_cast<void*>(3 * sizeof(float)));

    glBindVertexArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_PROGRAM_POINT_SIZE);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE);
    glClearColor(0.02f, 0.02f, 0.04f, 1.0f);

    initialized_ = true;
    return true;
}

void Renderer::shutdown(){
    if(!initialized_){
        return;
    }

    glDeleteVertexArrays(1, &particle_vao_);
    glDeleteBuffers(1, &particle_vbo_);
    glDeleteVertexArrays(1, &nucleus_vao_);
    glDeleteBuffers(1, &nucleus_vbo_);
    glDeleteVertexArrays(1, &grid_vao_);
    glDeleteBuffers(1, &grid_vbo_);
    glDeleteProgram(program_);

    particle_vao_ = 0;
    particle_vbo_ = 0;
    nucleus_vao_ = 0;
    nucleus_vbo_ = 0;
    grid_vao_ = 0;
    grid_vbo_ = 0;
    program_ = 0;
    initialized_ = false;
}

void Renderer::set_viewport(int width, int height){
    glViewport(0, 0, width, height);
}

void Renderer::upload_particles(const std::vector<float>& vertices){
    if(!initialized_){
        return;
    }
    glBindBuffer(GL_ARRAY_BUFFER, particle_vbo_);
    glBufferData(GL_ARRAY_BUFFER,
                 static_cast<GLsizeiptr>(vertices.size() * sizeof(float)),
                 vertices.data(), GL_DYNAMIC_DRAW);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
}

void Renderer::render(const Camera& camera,
                      std::size_t particle_count,
                      bool show_grid,
                      float point_size){
    if(!initialized_){
        return;
    }

    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glUseProgram(program_);

    const GLint view_location = glGetUniformLocation(program_, "uView");
    const GLint projection_location = glGetUniformLocation(program_, "uProjection");
    const GLint size_location = glGetUniformLocation(program_, "uPointSize");
    const GLint opacity_location = glGetUniformLocation(program_, "uOpacity");
    const GLint shape_location = glGetUniformLocation(program_, "uPointShape");

    const glm::mat4 view = camera.view_matrix();
    const glm::mat4 projection = camera.projection_matrix();
    glUniformMatrix4fv(view_location, 1, GL_FALSE, glm::value_ptr(view));
    glUniformMatrix4fv(projection_location, 1, GL_FALSE, glm::value_ptr(projection));

    if(show_grid){
        glDepthMask(GL_TRUE);
        glUniform1f(size_location, 1.0f);
        glUniform1f(opacity_location, 0.55f);
        glUniform1i(shape_location, 0);
        glBindVertexArray(grid_vao_);
        glDrawArrays(GL_LINES, 0, static_cast<GLsizei>(grid_vertex_count_));
    }

    glDisable(GL_DEPTH_TEST);
    glDepthMask(GL_FALSE);
    glUniform1f(size_location, point_size);
    glUniform1f(opacity_location, 0.22f);
    glUniform1i(shape_location, 1);
    glBindVertexArray(particle_vao_);
    glDrawArrays(GL_POINTS, 0, static_cast<GLsizei>(particle_count));

    glUniform1f(size_location, 16.0f);
    glUniform1f(opacity_location, 0.95f);
    glBindVertexArray(nucleus_vao_);
    glDrawArrays(GL_POINTS, 0, 1);

    glDepthMask(GL_TRUE);
    glEnable(GL_DEPTH_TEST);
    glBindVertexArray(0);
}
