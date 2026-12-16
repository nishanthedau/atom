#include "particle_system.h"

#include <algorithm>
#include <cmath>
#include <random>

namespace {

constexpr std::size_t kFloatsPerVertex = 6;

void spherical_from_point(const orbital::Sample& sample, double& r, double& theta, double& phi){
    r = std::sqrt(static_cast<double>(sample.x) * sample.x +
                  static_cast<double>(sample.y) * sample.y +
                  static_cast<double>(sample.z) * sample.z);
    if(r < 1e-9){
        theta = 0.0;
        phi = 0.0;
        return;
    }
    theta = std::acos(std::clamp(static_cast<double>(sample.y) / r, -1.0, 1.0));
    phi = std::atan2(static_cast<double>(sample.z), static_cast<double>(sample.x));
}

void accumulate(const std::vector<orbital::State>& states,
                const std::vector<orbital::Complex>& amplitudes,
                double& real,
                double& imaginary){
    real = 0.0;
    imaginary = 0.0;
    for(std::size_t k = 0; k < states.size(); ++k){
        const double angle = states[k].phase;
        const double cosine = std::cos(angle) * states[k].weight;
        const double sine = std::sin(angle) * states[k].weight;
        const orbital::Complex& value = amplitudes[k];
        real += cosine * value.re - sine * value.im;
        imaginary += cosine * value.im + sine * value.re;
    }
}

} 

ParticleSystem::ParticleSystem() : states_{orbital::State{}}{
    build_samplers();
    regenerate(12345u);
}

void ParticleSystem::build_samplers(){
    samplers_.clear();
    samplers_.reserve(states_.size());
    for(const auto& state : states_){
        samplers_.emplace_back(state.q);
    }
}

void ParticleSystem::set_states(const std::vector<orbital::State>& states){
    states_ = states;
    for(auto& state : states_){
        state.q.n = std::clamp(state.q.n, 1, 7);
        state.q.l = std::clamp(state.q.l, 0, state.q.n - 1);
        state.q.m = std::clamp(state.q.m, -state.q.l, state.q.l);
        state.weight = std::max(0.0, state.weight);
    }
}

void ParticleSystem::set_count(std::size_t count){
    count_ = count;
}

void ParticleSystem::set_palette(orbital::Palette palette){
    palette_ = palette;
}

void ParticleSystem::set_phase_view(bool enabled){
    phase_view_ = enabled;
}

void ParticleSystem::regenerate(unsigned int seed){
    build_samplers();
    if(states_.empty() || count_ == 0){
        samples_.clear();
        amplitudes_.clear();
        vertices_.clear();
        return;
    }

    std::vector<orbital::Sample> candidates;
    std::vector<std::vector<orbital::Complex>> candidate_amplitudes;

    if(states_.size() == 1){
        candidates = samplers_[0].generate(count_, seed);
        candidate_amplitudes.resize(candidates.size());
        for(std::size_t i = 0; i < candidates.size(); ++i){
            double r = 0.0;
            double theta = 0.0;
            double phi = 0.0;
            spherical_from_point(candidates[i], r, theta, phi);
            candidate_amplitudes[i].push_back(
                orbital::spatial_wavefunction(states_[0], r, theta, phi));
        }
    } else {
        const std::size_t candidate_count = count_ * 2;
        std::vector<double> normalized_weights;
        double weight_sum = 0.0;
        for(const auto& state : states_){
            weight_sum += state.weight * state.weight;
        }
        if(weight_sum <= 0.0){
            weight_sum = 1.0;
        }
        for(const auto& state : states_){
            normalized_weights.push_back(state.weight * state.weight / weight_sum);
        }

        std::mt19937 generator(seed);
        std::discrete_distribution<std::size_t> pick_state(normalized_weights.begin(), normalized_weights.end());
        std::vector<double> candidate_weights;
        candidate_weights.reserve(candidate_count);

        for(std::size_t i = 0; i < candidate_count; ++i){
            const std::size_t source = pick_state(generator);
            const orbital::Sample point = samplers_[source].sample_one(generator);
            double r = 0.0;
            double theta = 0.0;
            double phi = 0.0;
            spherical_from_point(point, r, theta, phi);

            std::vector<orbital::Complex> amplitudes;
            amplitudes.reserve(states_.size());
            for(const auto& state : states_){
                amplitudes.push_back(orbital::spatial_wavefunction(state, r, theta, phi));
            }

            double proposal = 0.0;
            for(std::size_t k = 0; k < states_.size(); ++k){
                const orbital::Complex& value = amplitudes[k];
                proposal += normalized_weights[k] * (value.re * value.re + value.im * value.im);
            }

            double real = 0.0;
            double imaginary = 0.0;
            accumulate(states_, amplitudes, real, imaginary);
            const double density = real * real + imaginary * imaginary;
            const double ratio = (proposal > 1e-18) ? density / proposal : 0.0;

            candidates.push_back(point);
            candidate_amplitudes.push_back(amplitudes);
            candidate_weights.push_back(ratio);
        }

        std::discrete_distribution<std::size_t> resample(candidate_weights.begin(), candidate_weights.end());
        samples_.clear();
        amplitudes_.clear();
        samples_.reserve(count_);
        amplitudes_.reserve(count_);
        for(std::size_t i = 0; i < count_; ++i){
            const std::size_t selected = resample(generator);
            samples_.push_back(candidates[selected]);
            amplitudes_.push_back(candidate_amplitudes[selected]);
        }
    }

    if(states_.size() == 1){
        samples_ = candidates;
        amplitudes_ = candidate_amplitudes;
    }

    vertices_.resize(samples_.size() * kFloatsPerVertex);

    std::vector<float> densities;
    densities.reserve(samples_.size());
    for(std::size_t i = 0; i < samples_.size(); ++i){
        double r = 0.0;
        double theta = 0.0;
        double phi = 0.0;
        spherical_from_point(samples_[i], r, theta, phi);
        double real = 0.0;
        double imaginary = 0.0;
        accumulate(states_, amplitudes_[i], real, imaginary);
        samples_[i].density = static_cast<float>(real * real + imaginary * imaginary);
        densities.push_back(samples_[i].density);

        const std::size_t offset = i * kFloatsPerVertex;
        vertices_[offset] = samples_[i].x;
        vertices_[offset + 1] = samples_[i].y;
        vertices_[offset + 2] = samples_[i].z;
    }

    const std::size_t index = std::min(
        densities.size() - 1,
        static_cast<std::size_t>(densities.size() * 995 / 1000)
    );
    std::nth_element(densities.begin(), densities.begin() + index, densities.end());
    reference_density_ = std::max(static_cast<double>(densities[index]), 1e-12);

    update_colors(0.0);
}

void ParticleSystem::update_colors(double time){
    if(samples_.empty()){
        return;
    }

    std::vector<double> cosines;
    std::vector<double> sines;
    cosines.reserve(states_.size());
    sines.reserve(states_.size());
    for(const auto& state : states_){
        const double angle = state.phase + time / (2.0 * state.q.n * state.q.n);
        cosines.push_back(std::cos(angle) * state.weight);
        sines.push_back(std::sin(angle) * state.weight);
    }

    for(std::size_t i = 0; i < samples_.size(); ++i){
        double real = 0.0;
        double imaginary = 0.0;
        for(std::size_t k = 0; k < states_.size(); ++k){
            const orbital::Complex& value = amplitudes_[k][i];
            real += cosines[k] * value.re - sines[k] * value.im;
            imaginary += cosines[k] * value.im + sines[k] * value.re;
        }

        orbital::Color color;
        if(phase_view_){
            color = orbital::phase_color(std::atan2(imaginary, real));
        } else {
            const double density = real * real + imaginary * imaginary;
            color = orbital::heatmap(density / reference_density_, palette_);
        }

        const std::size_t offset = i * kFloatsPerVertex;
        vertices_[offset + 3] = color.r;
        vertices_[offset + 4] = color.g;
        vertices_[offset + 5] = color.b;
    }
}

const std::vector<orbital::State>& ParticleSystem::states() const{
    return states_;
}

orbital::Palette ParticleSystem::palette() const{
    return palette_;
}

bool ParticleSystem::phase_view() const{
    return phase_view_;
}

std::size_t ParticleSystem::count() const{
    return count_;
}

const std::vector<float>& ParticleSystem::vertex_data() const{
    return vertices_;
}
