#pragma once

#include "orbital_math.h"

#include <cstddef>
#include <string>
#include <vector>

struct AppConfig {
    std::vector<orbital::State> states{orbital::State{}};
    std::size_t samples = 100000;
    orbital::Palette palette = orbital::Palette::Fire;
    bool show_grid = true;
    bool auto_rotate = true;
    bool animate_time = true;
    bool phase_view = false;
    std::string export_path;
};

bool parse_command_line(int argc, char** argv, AppConfig& config, bool& show_help);
void prompt_config(AppConfig& config);
void print_help(const char* program);
const char* palette_name(orbital::Palette palette);
