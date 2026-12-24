#pragma once

#include "fitness_function.hpp"
#include <random>
#include <utility>

namespace afo {

using fitnessFunctionType = decltype(&fitnessFunction);

class GaussianDistr {
  public:
    double mean;
    double stddev;

    double sample(std::mt19937_64& rng);
};

class UniformDistr {
  public:
    // inclusive
    double min;
    double max;
    double sample(std::mt19937_64& rng);
};

class Optimizer {
    static constexpr GaussianDistr n_perturb{.mean = 2, .stddev = 2};
    static constexpr GaussianDistr perturb_magnitude{.mean = 1, .stddev = 0.5};
    static constexpr UniformDistr perturb_radius{.min = 1, .max = 128};

    uint64_t population_size;
    fitnessFunctionType fitness_function;
    Measurer& measurer;

  public:
    Optimizer(uint64_t _population_size, uint64_t _num_generations,
              fitnessFunctionType _fitness_function, Measurer& _measurer)
        : population_size(_population_size), fitness_function(_fitness_function),
          measurer(_measurer) {}

    void nextGeneration();

    std::pair<const UulAirfoil&, double> currentBest();
};

} // namespace afo
