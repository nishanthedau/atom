#include "app_config.h"
#include "camera.h"
#include "particle_system.h"
#include "point_cloud_export.h"
#include "renderer.h"

#include <GL/glew.h>
#include <GLFW/glfw3.h>

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <random>
#include <vector>

namespace {

struct App {
    Camera camera;
    Renderer renderer;
    ParticleSystem particles;
    bool show_grid = true;
    bool auto_rotate = true;
    bool animate_time = true;
    bool dragging = false;
    bool panning = false;
    double last_x = 0.0;
    double last_y = 0.0;
    double time = 0.0;
    unsigned int seed = 12345u;
};

const char* orbital_name(int l){
    static const char* names[] = {"s", "p", "d", "f", "g", "h", "i"};
    if(l < 0 || l > 6){
        return "?";
    }
    return names[l];
}

void print_state(const App& app){
    const auto& states = app.particles.states();
    std::printf("orbital: ");
    for(std::size_t i = 0; i < states.size(); ++i){
        const auto& q = states[i].q;
        std::printf("%d%s(w=%.2f,p=%.2f)%s",
                    q.n, orbital_name(q.l), states[i].weight, states[i].phase,
                    i + 1 < states.size() ? " + " : "");
    }
    std::printf("   samples=%zu   palette=%s   view=%s\n",
                app.particles.count(), palette_name(app.particles.palette()),
                app.particles.phase_view() ? "phase" : "density");
    std::fflush(stdout);
}

void print_controls(){
    std::printf("\nbased on \"simulating atoms in c++\" by kavan (github.com/kavan010/atoms)\n");
    std::printf("\ncontrols\n");
    std::printf("  left drag          orbit camera\n");
    std::printf("  right drag         pan camera\n");
    std::printf("  scroll             zoom\n");
    std::printf("  w / s              n up / down\n");
    std::printf("  e / d              l up / down\n");
    std::printf("  r / f              m up / down\n");
    std::printf("  t / g              more / fewer samples\n");
    std::printf("  c                  cycle color palette\n");
    std::printf("  v                  toggle density / phase view\n");
    std::printf("  p                  pause / play time evolution\n");
    std::printf("  h                  toggle grid\n");
    std::printf("  space              toggle auto-rotate\n");
    std::printf("  1 2 3 4            presets: 1s, 2p, 3d, 4f\n");
    std::printf("  5                  superposition demo\n");
    std::printf("  q or escape        quit\n\n");
    std::fflush(stdout);
}

void regenerate(App& app){
    std::random_device device;
    app.seed = device();
    app.particles.regenerate(app.seed);
    app.particles.update_colors(app.time);
    app.renderer.upload_particles(app.particles.vertex_data());
    print_state(app);
}

void set_states(App& app, std::vector<orbital::State> states){
    if(states.empty()){
        return;
    }
    const auto& current = app.particles.states();
    const int previous_n = current.empty() ? 2 : current[0].q.n;
    app.particles.set_states(states);
    if(states[0].q.n != previous_n){
        app.camera.set_distance(2.5f * states[0].q.n * states[0].q.n + 15.0f);
    }
    regenerate(app);
}

orbital::State single_state(int n, int l, int m){
    orbital::State state;
    state.q = orbital::QuantumNumbers{n, l, m};
    return state;
}

void handle_key(App& app, int key){
    auto states = app.particles.states();
    const std::size_t count = app.particles.count();

    if(states.empty()){
        states.push_back(orbital::State{});
    }

    switch(key){
        case GLFW_KEY_W: states[0].q.n += 1; set_states(app, states); break;
        case GLFW_KEY_S: states[0].q.n -= 1; set_states(app, states); break;
        case GLFW_KEY_E: states[0].q.l += 1; set_states(app, states); break;
        case GLFW_KEY_D: states[0].q.l -= 1; set_states(app, states); break;
        case GLFW_KEY_R: states[0].q.m += 1; set_states(app, states); break;
        case GLFW_KEY_F: states[0].q.m -= 1; set_states(app, states); break;
        case GLFW_KEY_T:
            app.particles.set_count(std::min<std::size_t>(500000, count + 25000));
            regenerate(app);
            break;
        case GLFW_KEY_G:
            app.particles.set_count(std::max<std::size_t>(10000, count - 25000));
            regenerate(app);
            break;
        case GLFW_KEY_C: {
            const int current = static_cast<int>(app.particles.palette());
            app.particles.set_palette(static_cast<orbital::Palette>((current + 1) % 4));
            app.particles.update_colors(app.time);
            break;
        }
        case GLFW_KEY_V:
            app.particles.set_phase_view(!app.particles.phase_view());
            app.particles.update_colors(app.time);
            std::printf("view: %s\n", app.particles.phase_view() ? "phase" : "density");
            break;
        case GLFW_KEY_P:
            app.animate_time = !app.animate_time;
            std::printf("time evolution: %s\n", app.animate_time ? "playing" : "paused");
            break;
        case GLFW_KEY_H:
            app.show_grid = !app.show_grid;
            std::printf("grid: %s\n", app.show_grid ? "on" : "off");
            break;
        case GLFW_KEY_SPACE:
            app.auto_rotate = !app.auto_rotate;
            std::printf("auto-rotate: %s\n", app.auto_rotate ? "on" : "off");
            break;
        case GLFW_KEY_1: set_states(app, {single_state(1, 0, 0)}); break;
        case GLFW_KEY_2: set_states(app, {single_state(2, 1, 0)}); break;
        case GLFW_KEY_3: set_states(app, {single_state(3, 2, 1)}); break;
        case GLFW_KEY_4: set_states(app, {single_state(4, 3, 2)}); break;
        case GLFW_KEY_5: {
            orbital::State first = single_state(2, 1, 0);
            orbital::State second = single_state(3, 2, 1);
            second.weight = 0.8;
            set_states(app, {first, second});
            break;
        }
        default: break;
    }
}

void key_callback(GLFWwindow* window, int key, int scancode, int action, int mods){
    (void)scancode;
    (void)mods;
    if(action != GLFW_PRESS && action != GLFW_REPEAT){
        return;
    }
    App* app = static_cast<App*>(glfwGetWindowUserPointer(window));
    if(app == nullptr){
        return;
    }
    if(key == GLFW_KEY_Q || key == GLFW_KEY_ESCAPE){
        glfwSetWindowShouldClose(window, GLFW_TRUE);
        return;
    }
    handle_key(*app, key);
}

void mouse_button_callback(GLFWwindow* window, int button, int action, int mods){
    App* app = static_cast<App*>(glfwGetWindowUserPointer(window));
    if(app == nullptr){
        return;
    }

    const bool pressed = (action == GLFW_PRESS);
    if(button == GLFW_MOUSE_BUTTON_LEFT){
        app->panning = (mods & GLFW_MOD_SHIFT) != 0;
        app->dragging = pressed;
    } else if(button == GLFW_MOUSE_BUTTON_RIGHT || button == GLFW_MOUSE_BUTTON_MIDDLE){
        app->panning = pressed;
        app->dragging = pressed;
    }

    if(pressed){
        glfwGetCursorPos(window, &app->last_x, &app->last_y);
    }
}

void cursor_position_callback(GLFWwindow* window, double x, double y){
    App* app = static_cast<App*>(glfwGetWindowUserPointer(window));
    if(app == nullptr || !app->dragging){
        return;
    }

    const float dx = static_cast<float>(x - app->last_x);
    const float dy = static_cast<float>(y - app->last_y);
    if(app->panning){
        app->camera.pan(dx, dy);
    } else {
        app->camera.orbit(dx, dy);
    }
    app->last_x = x;
    app->last_y = y;
}

void scroll_callback(GLFWwindow* window, double xoffset, double yoffset){
    (void)xoffset;
    App* app = static_cast<App*>(glfwGetWindowUserPointer(window));
    if(app != nullptr){
        app->camera.zoom(static_cast<float>(yoffset));
    }
}

void framebuffer_callback(GLFWwindow* window, int width, int height){
    App* app = static_cast<App*>(glfwGetWindowUserPointer(window));
    if(app != nullptr && height > 0){
        app->renderer.set_viewport(width, height);
        app->camera.set_aspect(static_cast<float>(width) / static_cast<float>(height));
    }
}

} 

int main(int argc, char** argv){
    AppConfig config;
    bool show_help = false;
    const bool has_options = parse_command_line(argc, argv, config, show_help);
    if(show_help){
        print_help(argv[0]);
        return EXIT_SUCCESS;
    }
    if(!has_options){
        prompt_config(config);
    }

    if(!glfwInit()){
        std::fprintf(stderr, "failed to initialize glfw\n");
        return EXIT_FAILURE;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
#ifdef __APPLE__
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GLFW_TRUE);
#endif

    GLFWwindow* window = glfwCreateWindow(1200, 900, "Hydrogen Orbital Visualizer", nullptr, nullptr);
    if(window == nullptr){
        std::fprintf(stderr, "failed to create glfw window\n");
        glfwTerminate();
        return EXIT_FAILURE;
    }
    glfwMakeContextCurrent(window);
    glfwSwapInterval(1);

    glewExperimental = GL_TRUE;
    const GLenum glew_status = glewInit();
    if(glew_status != GLEW_OK){
        std::fprintf(stderr, "failed to initialize glew: %s\n", glewGetErrorString(glew_status));
        glfwDestroyWindow(window);
        glfwTerminate();
        return EXIT_FAILURE;
    }

    App app;
    app.show_grid = config.show_grid;
    app.auto_rotate = config.auto_rotate;
    app.animate_time = config.animate_time;
    app.particles.set_count(config.samples);
    app.particles.set_palette(config.palette);
    app.particles.set_phase_view(config.phase_view);

    if(!app.renderer.initialize()){
        std::fprintf(stderr, "failed to initialize renderer\n");
        glfwDestroyWindow(window);
        glfwTerminate();
        return EXIT_FAILURE;
    }
    app.renderer.set_viewport(1200, 900);

    set_states(app, config.states);
    if(!config.export_path.empty()){
        export_point_cloud(config.export_path, app.particles.vertex_data());
    }
    print_controls();

    glfwSetWindowUserPointer(window, &app);
    glfwSetKeyCallback(window, key_callback);
    glfwSetMouseButtonCallback(window, mouse_button_callback);
    glfwSetCursorPosCallback(window, cursor_position_callback);
    glfwSetScrollCallback(window, scroll_callback);
    glfwSetFramebufferSizeCallback(window, framebuffer_callback);

    double previous_time = glfwGetTime();
    while(!glfwWindowShouldClose(window)){
        const double now = glfwGetTime();
        const float delta = static_cast<float>(now - previous_time);
        previous_time = now;

        if(app.auto_rotate && !app.dragging){
            app.camera.orbit(14.0f * delta, 0.0f);
        }
        if(app.animate_time){
            app.time += delta;
        }
        app.particles.update_colors(app.time);
        app.renderer.upload_particles(app.particles.vertex_data());

        app.renderer.render(app.camera, app.particles.count(), app.show_grid, 5.0f);

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    app.renderer.shutdown();
    glfwDestroyWindow(window);
    glfwTerminate();
    return EXIT_SUCCESS;
}
