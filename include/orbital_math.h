#pragma once

#include <cstddef>
#include <random>
#include <vector>

namespace orbital {

struct QuantumNumbers {
    int n = 2;
    int l = 1;
    int m = 0;
};

struct Sample {
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
    float density = 0.0f;
};

struct Color {
    float r = 0.0f;
    float g = 0.0f;
    float b = 0.0f;
};

enum class Palette {
    Fire,
    Ice,
    Viridis,
    Mono
};

struct Complex {
    double re = 0.0;
    double im = 0.0;
};

struct State {
    QuantumNumbers q;
    double weight = 1.0;
    double phase = 0.0;
};

double associated_laguerre(int k, int alpha, double x);
double associated_legendre(int l, int m, double x);
double radial_wavefunction(int n, int l, double r);
double angular_probability_density(int l, int m, double theta);
double probability_density(const QuantumNumbers& q, double r, double theta);
Color heatmap(double t);
Color heatmap(double t, Palette palette);
Complex spatial_wavefunction(const State& state, double r, double theta, double phi);
Color phase_color(double phase);

class OrbitalSampler {
public:
    explicit OrbitalSampler(QuantumNumbers q);

    void set_quantum_numbers(QuantumNumbers q);
    QuantumNumbers quantum_numbers() const;

    std::vector<Sample> generate(std::size_t count, unsigned int seed) const;
    Sample sample_one(std::mt19937& gen) const;

private:
    void rebuild_tables();
    double sample_radial(std::mt19937& gen) const;
    double sample_theta(std::mt19937& gen) const;

    QuantumNumbers q_;
    std::vector<double> radial_cdf_;
    std::vector<double> angular_cdf_;
    double radial_max_ = 0.0;
    double radial_step_ = 0.0;
    double angular_step_ = 0.0;
};

} 
