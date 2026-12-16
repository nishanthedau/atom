cmake_minimum_required(VERSION 3.16)
project(atom_sim LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(OpenGL REQUIRED)
find_package(glfw3 CONFIG REQUIRED)
find_package(GLEW REQUIRED)
find_package(glm CONFIG REQUIRED)

add_executable(atom_sim
    src/main.cpp
    src/orbital_math.cpp
    src/particle_system.cpp
    src/camera.cpp
    src/renderer.cpp
    src/app_config.cpp
    src/point_cloud_export.cpp
)

target_include_directories(atom_sim PRIVATE include)

target_link_libraries(atom_sim PRIVATE
    OpenGL::GL
    glfw
    GLEW::GLEW
    glm::glm
)

if(APPLE)
    target_compile_definitions(atom_sim PRIVATE GL_SILENCE_DEPRECATION)
endif()
