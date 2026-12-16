#include "orbital_math.h"

#include <algorithm>
#include <cmath>
#include <limits>

namespace orbital {
namespace {

constexpr double kPi = 3.14159265358979323846;
constexpr std::size_t kRadialBins = 8192;
constexpr std::size_t kAngularBins = 2048;

double sample_from_cdf(const std::vector<double>& cdf, double step, std::mt19937& gen){
    std::uniform_real_distribution<double> uniform(0.0, 1.0);
    const double u = uniform(gen);
    const auto upper = std::lower_bound(cdf.begin(), cdf.end(), u);
    const std::size_t hi = static_cast<std::size_t>(upper - cdf.begin());

    if(hi == 0){
        return 0.5 * step;
    }
    if(hi >= cdf.size()){
        return static_cast<double>(cdf.size() - 1) * step;
    }

    const std::size_t lo = hi - 1;
    const double a = cdf[lo];
    const double b = cdf[hi];
    const double fraction = (b > a) ? (u - a) / (b - a) : 0.0;
    return static_cast<double>(lo) * step + fraction * step;
}

Color mix_colors(const Color& a, const Color& b, double t){
    return Color{
        static_cast<float>(a.r + (b.r - a.r) * t),
        static_cast<float>(a.g + (b.g - a.g) * t),
        static_cast<float>(a.b + (b.b - a.b) * t)
    };
}

} 

double associated_laguerre(int k, int alpha, double x){
    if(k <= 0){
        return 1.0;
    }

    double previous = 1.0;
    double current = 1.0 + static_cast<double>(alpha) - x;
    if(k == 1){
        return current;
    }

    for(int j = 2; j <= k; ++j){
        const double next =
            ((2.0 * j - 1.0 + alpha - x) * current -
             (j - 1.0 + alpha) * previous) / static_cast<double>(j);
        previous = current;
        current = next;
    }
    return current;
}

double associated_legendre(int l, int m, double x){
    if(m < 0){
        m = -m;
    }

    double pmm = 1.0;
    if(m > 0){
        const double root = std::sqrt(std::max(0.0, 1.0 - x * x));
        double factor = 1.0;
        for(int j = 1; j <= m; ++j){
            pmm *= -factor * root;
            factor += 2.0;
        }
    }

    if(l == m){
        return pmm;
    }

    double pm1m = x * (2 * m + 1) * pmm;
    if(l == m + 1){
        return pm1m;
    }

    double plm = pm1m;
    for(int ll = m + 2; ll <= l; ++ll){
        plm = ((2.0 * ll - 1.0) * x * pm1m - (ll + m - 1.0) * pmm) /
              static_cast<double>(ll - m);
        pmm = pm1m;
        pm1m = plm;
    }
    return plm;
}

double radial_wavefunction(int n, int l, double r){
    const double rho = 2.0 * r / static_cast<double>(n);
    const double norm = std::sqrt(
        std::pow(2.0 / n, 3.0) * std::tgamma(n - l) /
        (2.0 * n * std::tgamma(n + l + 1))
    );
    const double laguerre = associated_laguerre(n - l - 1, 2 * l + 1, rho);
    return norm * std::exp(-rho * 0.5) * std::pow(rho, l) * laguerre;
}

double angular_probability_density(int l, int m, double theta){
    const int order = std::abs(m);
    const double x = std::cos(theta);
    const double legendre = associated_legendre(l, order, x);
    const double norm = (2.0 * l + 1.0) / (4.0 * kPi) *
                        std::tgamma(l - order + 1.0) /
                        std::tgamma(l + order + 1.0);
    return norm * legendre * legendre;
}

double probability_density(const QuantumNumbers& q, double r, double theta){
    const double radial = radial_wavefunction(q.n, q.l, r);
    return radial * radial * angular_probability_density(q.l, q.m, theta);
}

Color heatmap(double t, Palette palette){
    static const Color fire[] = {
        {0.00f, 0.00f, 0.00f},
        {0.35f, 0.00f, 0.65f},
        {0.85f, 0.05f, 0.12f},
        {1.00f, 0.45f, 0.00f},
        {1.00f, 0.90f, 0.15f},
        {1.00f, 1.00f, 1.00f}
    };
    static const Color ice[] = {
        {0.00f, 0.00f, 0.06f},
        {0.05f, 0.15f, 0.45f},
        {0.10f, 0.45f, 0.80f},
        {0.30f, 0.80f, 0.95f},
        {0.70f, 0.95f, 1.00f},
        {1.00f, 1.00f, 1.00f}
    };
    static const Color viridis[] = {
        {0.27f, 0.00f, 0.33f},
        {0.28f, 0.24f, 0.55f},
        {0.13f, 0.49f, 0.55f},
        {0.20f, 0.70f, 0.38f},
        {0.60f, 0.85f, 0.15f},
        {0.99f, 0.91f, 0.15f}
    };
    static const Color mono[] = {
        {0.00f, 0.00f, 0.00f},
        {0.20f, 0.20f, 0.20f},
        {0.40f, 0.40f, 0.40f},
        {0.60f, 0.60f, 0.60f},
        {0.80f, 0.80f, 0.80f},
        {1.00f, 1.00f, 1.00f}
    };

    const Color* stops = fire;
    switch(palette){
        case Palette::Ice: stops = ice; break;
        case Palette::Viridis: stops = viridis; break;
        case Palette::Mono: stops = mono; break;
        case Palette::Fire: break;
    }

    const double clamped = std::max(0.0, std::min(1.0, t));
    const double scaled = clamped * 5.0;
    const int index = std::min(4, static_cast<int>(scaled));
    return mix_colors(stops[index], stops[index + 1], scaled - index);
}

Color heatmap(double t){
    return heatmap(t, Palette::Fire);
}

Complex spatial_wavefunction(const State& state, double r, double theta, double phi){
    const QuantumNumbers& q = state.q;
    const int order = std::abs(q.m);
    const double radial = radial_wavefunction(q.n, q.l, r);
    const double legendre = associated_legendre(q.l, order, std::cos(theta));
    const double norm = std::sqrt(
        (2.0 * q.l + 1.0) / (4.0 * kPi) *
        std::tgamma(q.l - order + 1.0) / std::tgamma(q.l + order + 1.0)
    );
    const double amplitude = radial * norm * legendre;
    const double sign = (q.m < 0 && order % 2 == 1) ? -1.0 : 1.0;
    const double angle = static_cast<double>(q.m) * phi;
    return Complex{amplitude * sign * std::cos(angle),
                   amplitude * sign * std::sin(angle)};
}

Color phase_color(double phase){
    double hue = (phase + kPi) / (2.0 * kPi);
    hue -= std::floor(hue);

    const double sector = hue * 6.0;
    const int index = static_cast<int>(sector) % 6;
    const double fraction = sector - std::floor(sector);

    switch(index){
        case 0: return Color{1.0f, static_cast<float>(fraction), 0.0f};
        case 1: return Color{static_cast<float>(1.0 - fraction), 1.0f, 0.0f};
        case 2: return Color{0.0f, 1.0f, static_cast<float>(fraction)};
        case 3: return Color{0.0f, static_cast<float>(1.0 - fraction), 1.0f};
        case 4: return Color{static_cast<float>(fraction), 0.0f, 1.0f};
        default: return Color{1.0f, 0.0f, static_cast<float>(1.0 - fraction)};
    }
}

OrbitalSampler::OrbitalSampler(QuantumNumbers q) : q_(q){
    rebuild_tables();
}

void OrbitalSampler::set_quantum_numbers(QuantumNumbers q){
    q_ = q;
    rebuild_tables();
}

QuantumNumbers OrbitalSampler::quantum_numbers() const {
    return q_;
}

void OrbitalSampler::rebuild_tables(){
    radial_max_ = 12.0 * static_cast<double>(q_.n) * q_.n + 5.0;
    radial_step_ = radial_max_ / static_cast<double>(kRadialBins - 1);
    angular_step_ = kPi / static_cast<double>(kAngularBins - 1);

    radial_cdf_.assign(kRadialBins, 0.0);
    angular_cdf_.assign(kAngularBins, 0.0);

    double radial_sum = 0.0;
    for(std::size_t i = 0; i < kRadialBins; ++i){
        const double r = static_cast<double>(i) * radial_step_;
        const double wave = radial_wavefunction(q_.n, q_.l, r);
        radial_sum += r * r * wave * wave;
        radial_cdf_[i] = radial_sum;
    }
    if(radial_sum > 0.0){
        for(double& value : radial_cdf_){
            value /= radial_sum;
        }
    }

    double angular_sum = 0.0;
    for(std::size_t i = 0; i < kAngularBins; ++i){
        const double theta = static_cast<double>(i) * angular_step_;
        angular_sum += std::sin(theta) * angular_probability_density(q_.l, q_.m, theta);
        angular_cdf_[i] = angular_sum;
    }
    if(angular_sum > 0.0){
        for(double& value : angular_cdf_){
            value /= angular_sum;
        }
    }
}

double OrbitalSampler::sample_radial(std::mt19937& gen) const {
    return sample_from_cdf(radial_cdf_, radial_step_, gen);
}

double OrbitalSampler::sample_theta(std::mt19937& gen) const {
    return sample_from_cdf(angular_cdf_, angular_step_, gen);
}

Sample OrbitalSampler::sample_one(std::mt19937& gen) const {
    const double r = sample_radial(gen);
    const double theta = sample_theta(gen);
    std::uniform_real_distribution<double> uniform_phi(0.0, 2.0 * kPi);
    const double phi = uniform_phi(gen);

    const double sin_theta = std::sin(theta);
    Sample sample;
    sample.x = static_cast<float>(r * sin_theta * std::cos(phi));
    sample.y = static_cast<float>(r * std::cos(theta));
    sample.z = static_cast<float>(r * sin_theta * std::sin(phi));
    sample.density = static_cast<float>(probability_density(q_, r, theta));
    return sample;
}

std::vector<Sample> OrbitalSampler::generate(std::size_t count, unsigned int seed) const {
    std::vector<Sample> samples;
    samples.reserve(count);

    std::mt19937 gen(seed);
    for(std::size_t i = 0; i < count; ++i){
        samples.push_back(sample_one(gen));
    }

    return samples;
}

} 
