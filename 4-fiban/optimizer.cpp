#include "optimizer.hpp"
#include "airfoil.hpp"
#include <cmath>
#include <cstdint>

namespace afo {

static inline double gaussianFunction(double x, double mean, double stddev) {
    return 1. / (stddev * std::sqrt(M_PI)) *
           std::exp((x - mean) * (x - mean) / (-2. * stddev * stddev));
}

UulAirfoil Optimizer::mutateAirfoil(const UulAirfoil& airfoil) {
    UulAirfoil mutated = airfoil;

    // repeatedly apply gaussian perturbations
    uint64_t n_perturb = Optimizer::n_perturb(rng);

    for (uint64_t i = 0; i < n_perturb; i++) {
        double magnitude = Optimizer::perturb_magnitude(rng);
        double stddev = Optimizer::perturb_stddev(rng);
        double mean = Optimizer::perturb_mean(rng);
        bool location = Optimizer::perturb_location(rng);
        bool type = Optimizer::perturb_type(rng);

        decltype(airfoil.upper)& ul = location ? mutated.upper : mutated.lower;

        for (uint64_t i = 0; i < ul.size(); i++) {
            if (type) {
                // Multiplicative type
                ul[i] *= 1 + (gaussianFunction(i, mean, stddev) * magnitude);
            } else {
                // Additive type
                ul[i] += gaussianFunction(i, mean, stddev) * magnitude;
            }
        }
    }

    return mutated;
}

void Optimizer::nextGeneration() {
    // duplicate & perturb all genomes, keep only the best ones.
    std::vector<std::pair<double, UulAirfoil>> new_genomes;
    new_genomes.reserve(population_size);

    for (const auto& [fitness, airfoil] : genomes) {
        UulAirfoil mutated = mutateAirfoil(airfoil);
        new_genomes.emplace_back(fitness_function(mutated, measurer), std::move(mutated));
    }

    for (const auto& pair : new_genomes) {
        genomes.insert(pair);
    }

    while (genomes.size() > population_size) {
        genomes.erase(genomes.begin());
    }
}

const std::pair<double, UulAirfoil>& Optimizer::currentBest() const { return *(--genomes.end()); }

} // namespace afo
