#pragma once

#include <glm/glm.hpp>

class Camera {
public:
    glm::vec3 position() const;
    glm::mat4 view_matrix() const;
    glm::mat4 projection_matrix() const;

    void orbit(float delta_x, float delta_y);
    void pan(float delta_x, float delta_y);
    void zoom(float amount);
    void set_aspect(float aspect);
    void set_distance(float distance);

private:
    glm::vec3 target_{0.0f, 0.0f, 0.0f};
    float radius_ = 55.0f;
    float azimuth_ = 0.6f;
    float elevation_ = 1.1f;
    float aspect_ = 4.0f / 3.0f;
};
