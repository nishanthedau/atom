#pragma once

#include "orbital_math.h"

#include <cstddef>
#include <vector>

class ParticleSystem {
public:
    ParticleSystem();

    void set_states(const std::vector<orbital::State>& states);
    void set_count(std::size_t count);
    void set_palette(orbital::Palette palette);
    void set_phase_view(bool enabled);
    void regenerate(unsigned int seed);
    void update_colors(double time);

    const std::vector<orbital::State>& states() const;
    orbital::Palette palette() const;
    bool phase_view() const;
    std::size_t count() const;
    const std::vector<float>& vertex_data() const;

private:
    void build_samplers();

    std::vector<orbital::State> states_;
    std::vector<orbital::OrbitalSampler> samplers_;
    std::vector<orbital::Sample> samples_;
    std::vector<std::vector<orbital::Complex>> amplitudes_;
    std::vector<float> vertices_;
    orbital::Palette palette_ = orbital::Palette::Fire;
    std::size_t count_ = 100000;
    double reference_density_ = 1.0;
    bool phase_view_ = false;
};
