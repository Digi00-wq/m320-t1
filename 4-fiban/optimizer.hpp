#pragma once

#include "airfoil.hpp"
#include "fitness_function.hpp"
#include <random>

namespace afo {

using FitnessFunctionType = decltype(&fitnessFunction);

using UniformDistr = std::uniform_real_distribution<double>;
using GaussianDistr = std::normal_distribution<double>;
using BernoulliDistr = std::bernoulli_distribution;

struct UulAirfoilWithFitness {
    double fitness;
    UulAirfoil airfoil;
};

class Optimizer {
    UniformDistr n_perturb{1, 4};
    GaussianDistr perturb_magnitude{0, 0.2};
    UniformDistr perturb_stddev{1, 128};
    UniformDistr perturb_mean{1, 128};
    BernoulliDistr perturb_location{0.5};
    BernoulliDistr perturb_type{0.5};

    uint64_t n_candidates;
    uint64_t n_mutations;
    FitnessFunctionType fitness_function;
    Measurer& measurer;

    std::vector<UulAirfoilWithFitness> candidates;

    std::mt19937_64 rng;

    UulAirfoil mutateAirfoil(const UulAirfoil& airfoil);

  public:
    Optimizer(uint64_t n_candidates, uint64_t n_mutations, FitnessFunctionType _fitness_function,
              Measurer& _measurer);

    void nextGeneration();

    const UulAirfoilWithFitness& currentBest() const;
};

} // namespace afo
