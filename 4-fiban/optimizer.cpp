#include "optimizer.hpp"
#include "airfoil.hpp"
#include "files.hpp"
#include <absl/strings/string_view.h>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <filesystem>
#include <optional>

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

    mutated.canonicalize();

    return mutated;
}

Optimizer::Optimizer(uint64_t _n_candidates, uint64_t _n_mutations,
                     FitnessFunctionType _fitness_function, Measurer& _measurer)
    : n_candidates(_n_candidates), n_mutations(_n_mutations), fitness_function(_fitness_function),
      measurer(_measurer) {
    static constexpr absl::string_view airfoils_directory = "airfoils/";

    std::random_device hw_rand;
    rng = std::mt19937_64(hw_rand());

    for (auto entry : std::filesystem::directory_iterator(airfoils_directory)) {
        std::optional<std::string> file_contents = readFileContents(entry.path().string());
        if (!file_contents)
            continue;

        std::optional<SeligAirfoil> selig = SeligAirfoil::deserialize(*file_contents);

        if (!selig)
            continue;

        std::optional<UulAirfoil> uul = selig->toUulAirfoil();

        if (!uul)
            continue;

        candidates.emplace_back(fitness_function(*uul, measurer), *uul);
    }

    // Sort descending
    std::sort(candidates.begin(), candidates.end(),
              [](const UulAirfoilWithFitness& a, const UulAirfoilWithFitness& b) {
                  return a.fitness > b.fitness;
              });

    // Truncate to only the best ones
    candidates.resize(std::min(candidates.size(), n_candidates));
}

void Optimizer::nextGeneration() {
#pragma omp parallel for
    for (auto& candidate : candidates) {
        std::vector<UulAirfoilWithFitness> mutations = {candidate};

        for (uint64_t i = 0; i < n_mutations; i++) {
            UulAirfoil mutation = mutateAirfoil(candidate.airfoil);
            if (mutation.isValid())
                mutations.emplace_back(fitness_function(mutation, measurer), mutation);
        }

        uint64_t max_fitness_idx = 0;
        double max_fitness = mutations[0].fitness;
        for (uint64_t i = 1; i < mutations.size(); i++) {
            if (mutations[i].fitness > max_fitness) {
                max_fitness = mutations[i].fitness;
                max_fitness_idx = i;
            }
        }

        candidate = mutations[max_fitness_idx];
    }
}

const UulAirfoilWithFitness& Optimizer::currentBest() const {
    const UulAirfoilWithFitness* best = &candidates[0];

    for (uint64_t i = 1; i < candidates.size(); i++) {
        if (candidates[i].fitness > best->fitness) {
            best = &candidates[i];
        }
    }

    return *best;
}

} // namespace afo
