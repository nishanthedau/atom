#include "app_config.h"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <iostream>
#include <string>
#include <vector>

namespace {

std::string to_lower(std::string value){
    std::transform(value.begin(), value.end(), value.begin(), [](unsigned char c){
        return static_cast<char>(std::tolower(c));
    });
    return value;
}

bool palette_from_string(const std::string& value, orbital::Palette& palette){
    const std::string key = to_lower(value);
    if(key == "fire") palette = orbital::Palette::Fire;
    else if(key == "ice") palette = orbital::Palette::Ice;
    else if(key == "viridis") palette = orbital::Palette::Viridis;
    else if(key == "mono") palette = orbital::Palette::Mono;
    else return false;
    return true;
}

const char* orbital_name_for_prompt(int l){
    static const char* names[] = {"s", "p", "d", "f", "g", "h", "i"};
    if(l < 0 || l > 6){
        return "?";
    }
    return names[l];
}

int read_int(const char* label, int minimum, int maximum, int default_value){
    for(;;){
        std::printf("%s (%d to %d) [%d]: ", label, minimum, maximum, default_value);
        std::fflush(stdout);

        std::string line;
        if(!std::getline(std::cin, line) || line.empty()){
            return default_value;
        }

        try {
            std::size_t position = 0;
            const int value = std::stoi(line, &position);
            if(position == line.size() && value >= minimum && value <= maximum){
                return value;
            }
        } catch(...){
        }

        std::printf("  please enter a number from %d to %d\n", minimum, maximum);
    }
}

double read_double(const char* label, double minimum, double maximum, double default_value){
    for(;;){
        std::printf("%s (%.2f to %.2f) [%.2f]: ", label, minimum, maximum, default_value);
        std::fflush(stdout);

        std::string line;
        if(!std::getline(std::cin, line) || line.empty()){
            return default_value;
        }

        try {
            std::size_t position = 0;
            const double value = std::stod(line, &position);
            if(position == line.size() && value >= minimum && value <= maximum){
                return value;
            }
        } catch(...){
        }

        std::printf("  please enter a number from %.2f to %.2f\n", minimum, maximum);
    }
}

bool read_bool(const char* label, bool default_value){
    for(;;){
        std::printf("%s [%s]: ", label, default_value ? "y/n" : "y/n");
        std::fflush(stdout);

        std::string line;
        if(!std::getline(std::cin, line) || line.empty()){
            return default_value;
        }

        const std::string key = to_lower(line);
        if(key == "y" || key == "yes" || key == "1" || key == "true") return true;
        if(key == "n" || key == "no" || key == "0" || key == "false") return false;
        std::printf("  please enter y or n\n");
    }
}

std::string read_text(const char* label, const std::string& default_value){
    std::printf("%s [%s]: ", label, default_value.empty() ? "none" : default_value.c_str());
    std::fflush(stdout);

    std::string line;
    if(!std::getline(std::cin, line) || line.empty()){
        return default_value;
    }
    return line;
}

bool parse_state(const std::string& text, orbital::State& state){
    std::vector<std::string> parts;
    std::size_t start = 0;
    for(;;){
        const std::size_t comma = text.find(',', start);
        parts.push_back(text.substr(start, comma == std::string::npos ? std::string::npos : comma - start));
        if(comma == std::string::npos) break;
        start = comma + 1;
    }
    if(parts.size() < 3 || parts.size() > 5){
        return false;
    }

    try {
        state.q.n = std::stoi(parts[0]);
        state.q.l = std::stoi(parts[1]);
        state.q.m = std::stoi(parts[2]);
        if(parts.size() > 3) state.weight = std::stod(parts[3]);
        if(parts.size() > 4) state.phase = std::stod(parts[4]);
    } catch(...){
        return false;
    }
    return true;
}

} 

const char* palette_name(orbital::Palette palette){
    switch(palette){
        case orbital::Palette::Ice: return "ice";
        case orbital::Palette::Viridis: return "viridis";
        case orbital::Palette::Mono: return "mono";
        case orbital::Palette::Fire: return "fire";
    }
    return "fire";
}

void print_help(const char* program){
    std::printf("usage: %s [options]\n\n", program);
    std::printf("  --state n,l,m[,w[,phase]]  add a state (repeatable, up to 4)\n");
    std::printf("  --n n            principal quantum number (1-7)\n");
    std::printf("  --l l            angular quantum number (0..n-1)\n");
    std::printf("  --m m            magnetic quantum number (-l..l)\n");
    std::printf("  --samples n      particles to sample (10000-500000)\n");
    std::printf("  --palette name   fire, ice, viridis, or mono\n");
    std::printf("  --phase-view     color by wavefunction phase\n");
    std::printf("  --no-animation   freeze time evolution\n");
    std::printf("  --grid           show reference grid\n");
    std::printf("  --no-grid        hide reference grid\n");
    std::printf("  --rotate         enable auto-rotation\n");
    std::printf("  --no-rotate      disable auto-rotation\n");
    std::printf("  --export file    save the sampled cloud as ascii ply\n");
    std::printf("  -h, --help       show this message\n\n");
    std::printf("with no options, the program asks for each value interactively.\n");
}

bool parse_command_line(int argc, char** argv, AppConfig& config, bool& show_help){
    show_help = false;
    bool has_options = false;
    bool custom_states = false;

    auto next_value = [&](int& index) -> const char* {
        if(index + 1 >= argc) return nullptr;
        return argv[++index];
    };

    for(int i = 1; i < argc; ++i){
        const std::string option = argv[i];

        if(option == "-h" || option == "--help"){
            show_help = true;
            has_options = true;
        } else if(option == "--state"){
            const char* value = next_value(i);
            if(value == nullptr){
                std::fprintf(stderr, "missing value for --state\n");
                continue;
            }
            orbital::State state;
            if(!parse_state(value, state)){
                std::fprintf(stderr, "invalid state: %s\n", value);
                continue;
            }
            if(!custom_states){
                config.states.clear();
                custom_states = true;
            }
            if(config.states.size() < 4){
                config.states.push_back(state);
                has_options = true;
            } else {
                std::fprintf(stderr, "at most 4 states are supported\n");
            }
        } else if(option == "--n" || option == "--l" || option == "--m" || option == "--samples"){
            const char* value = next_value(i);
            if(value == nullptr){
                std::fprintf(stderr, "missing value for %s\n", option.c_str());
                continue;
            }
            try {
                const int parsed = std::stoi(value);
                if(option == "--samples"){
                    config.samples = static_cast<std::size_t>(parsed);
                } else {
                    if(config.states.empty()) config.states.push_back(orbital::State{});
                    if(option == "--n") config.states[0].q.n = parsed;
                    else if(option == "--l") config.states[0].q.l = parsed;
                    else config.states[0].q.m = parsed;
                }
                has_options = true;
            } catch(...){
                std::fprintf(stderr, "invalid number for %s: %s\n", option.c_str(), value);
            }
        } else if(option == "--palette"){
            const char* value = next_value(i);
            if(value == nullptr){
                std::fprintf(stderr, "missing value for --palette\n");
                continue;
            }
            if(palette_from_string(value, config.palette)){
                has_options = true;
            } else {
                std::fprintf(stderr, "unknown palette: %s\n", value);
            }
        } else if(option == "--phase-view"){
            config.phase_view = true;
            has_options = true;
        } else if(option == "--no-animation"){
            config.animate_time = false;
            has_options = true;
        } else if(option == "--export"){
            const char* value = next_value(i);
            if(value != nullptr){
                config.export_path = value;
                has_options = true;
            } else {
                std::fprintf(stderr, "missing value for --export\n");
            }
        } else if(option == "--grid" || option == "--no-grid"){
            config.show_grid = (option == "--grid");
            has_options = true;
        } else if(option == "--rotate" || option == "--no-rotate"){
            config.auto_rotate = (option == "--rotate");
            has_options = true;
        } else {
            std::fprintf(stderr, "unknown option: %s\n", option.c_str());
        }
    }

    config.samples = std::clamp<std::size_t>(config.samples, 10000, 500000);
    return has_options;
}

void prompt_config(AppConfig& config){
    std::printf("hydrogen orbital visualizer\n\n");

    const int state_count = read_int("number of states", 1, 4,
                                     static_cast<int>(config.states.size()));
    if(config.states.size() != static_cast<std::size_t>(state_count)){
        config.states.resize(state_count);
    }

    for(std::size_t i = 0; i < config.states.size(); ++i){
        orbital::State& state = config.states[i];
        std::printf("state %zu\n", i + 1);
        state.q.n = read_int("  principal quantum number n", 1, 7, state.q.n);
        state.q.l = read_int("  angular quantum number l", 0, state.q.n - 1,
                             std::min(state.q.l, state.q.n - 1));
        state.q.m = read_int("  magnetic quantum number m", -state.q.l, state.q.l,
                             std::clamp(state.q.m, -state.q.l, state.q.l));
        if(state_count > 1){
            state.weight = read_double("  weight", 0.0, 2.0, state.weight);
            state.phase = read_double("  phase (radians)", -3.14, 3.14, state.phase);
        }
    }

    config.samples = static_cast<std::size_t>(
        read_int("particle samples", 10000, 500000, static_cast<int>(config.samples)));

    for(;;){
        std::printf("color palette (fire/ice/viridis/mono) [%s]: ", palette_name(config.palette));
        std::fflush(stdout);

        std::string line;
        if(!std::getline(std::cin, line) || line.empty()){
            break;
        }
        if(palette_from_string(line, config.palette)){
            break;
        }
        std::printf("  unknown palette\n");
    }

    config.phase_view = read_bool("color by phase", config.phase_view);
    config.animate_time = read_bool("animate time evolution", config.animate_time);
    config.auto_rotate = read_bool("auto-rotate", config.auto_rotate);
    config.show_grid = read_bool("show reference grid", config.show_grid);
    config.export_path = read_text("export point cloud path", config.export_path);

    std::printf("\nbuilding %zu-state superposition with %zu samples...\n\n",
                config.states.size(), config.samples);
}
