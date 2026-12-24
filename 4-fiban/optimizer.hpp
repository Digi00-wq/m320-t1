#pragma once

#include "airfoil.hpp"
#include "fitness_function.hpp"
#include <random>
#include <set>
#include <utility>

namespace afo {

using FitnessFunctionType = decltype(&fitnessFunction);

using UniformDistr = std::uniform_real_distribution<double>;
using GaussianDistr = std::normal_distribution<double>;
using BernoulliDistr = std::bernoulli_distribution;

class Optimizer {
    UniformDistr n_perturb{1, 4};
    GaussianDistr perturb_magnitude{0, 0.2};
    UniformDistr perturb_stddev{1, 128};
    UniformDistr perturb_mean{1, 128};
    BernoulliDistr perturb_location{0.5};
    BernoulliDistr perturb_type{0.5};

    uint64_t population_size;
    FitnessFunctionType fitness_function;
    Measurer& measurer;

    // sorted by fitness ascending
    std::set<std::pair<double, UulAirfoil>> genomes;

    std::mt19937_64 rng;

    UulAirfoil mutateAirfoil(const UulAirfoil& airfoil);

  public:
    Optimizer(uint64_t _population_size, FitnessFunctionType _fitness_function, Measurer& _measurer)
        : population_size(_population_size), fitness_function(_fitness_function),
          measurer(_measurer) {

        std::random_device hw_rand;
        rng = std::mt19937_64(hw_rand());

        // TODO: initialize the population
    }

    void nextGeneration();

    const std::pair<double, UulAirfoil>& currentBest() const;
};

} // namespace afo
