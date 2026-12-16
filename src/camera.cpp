#include "camera.h"

#include <algorithm>
#include <cmath>
#include <glm/gtc/matrix_transform.hpp>

namespace {

constexpr float kMinRadius = 2.0f;
constexpr float kMaxRadius = 500.0f;
constexpr float kMinElevation = 0.02f;
constexpr float kMaxElevation = glm::pi<float>() - 0.02f;

} 

glm::vec3 Camera::position() const {
    const float sine = std::sin(elevation_);
    return target_ + radius_ * glm::vec3(
        sine * std::cos(azimuth_),
        std::cos(elevation_),
        sine * std::sin(azimuth_)
    );
}

glm::mat4 Camera::view_matrix() const {
    return glm::lookAt(position(), target_, glm::vec3(0.0f, 1.0f, 0.0f));
}

glm::mat4 Camera::projection_matrix() const {
    return glm::perspective(glm::radians(45.0f), aspect_, 0.1f, 2000.0f);
}

void Camera::orbit(float delta_x, float delta_y){
    azimuth_ += delta_x * 0.005f;
    elevation_ = std::clamp(elevation_ - delta_y * 0.005f, kMinElevation, kMaxElevation);
}

void Camera::pan(float delta_x, float delta_y){
    const glm::mat4 view = view_matrix();
    const glm::vec3 right(view[0][0], view[1][0], view[2][0]);
    const glm::vec3 up(view[0][1], view[1][1], view[2][1]);
    const float speed = radius_ * 0.0015f;
    target_ -= right * delta_x * speed;
    target_ += up * delta_y * speed;
}

void Camera::zoom(float amount){
    radius_ = std::clamp(radius_ * std::exp(-amount * 0.12f), kMinRadius, kMaxRadius);
}

void Camera::set_aspect(float aspect){
    aspect_ = aspect;
}

void Camera::set_distance(float distance){
    radius_ = std::clamp(distance, kMinRadius, kMaxRadius);
}
