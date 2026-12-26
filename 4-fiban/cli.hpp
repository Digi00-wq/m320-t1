#pragma once

#include "airfoil.hpp"
#include "measurer.hpp"
#include <absl/strings/string_view.h>
#include <memory>
#include <optional>

namespace afo {

class CliOperation {
  public:
    virtual bool execute() = 0;
};

class OptimizeCliOperation : public CliOperation {
    uint64_t n_candidates;
    uint64_t n_mutations;
    uint64_t n_generations;
    absl::string_view output;
    std::unique_ptr<Measurer> measurer;

  public:
    OptimizeCliOperation(uint64_t n_candidates, uint64_t n_mutations, uint64_t n_generations,
                         absl::string_view output, std::unique_ptr<Measurer> measurer);

    virtual bool execute() override;
};

class FitnessCliOperation : public CliOperation {
    absl::string_view input;
    AirfoilType input_type;
    std::unique_ptr<Measurer> measurer;

  public:
    FitnessCliOperation(absl::string_view input, AirfoilType input_type,
                        std::unique_ptr<Measurer> measurer);

    virtual bool execute() override;
};

class ConvertCliOperation : public CliOperation {
    absl::string_view input;
    AirfoilType input_type;
    absl::string_view output;

  public:
    ConvertCliOperation(absl::string_view input, AirfoilType input_type, absl::string_view output);

    virtual bool execute() override;
};

class DisplayCliOperation : public CliOperation {
    absl::string_view input;
    AirfoilType input_type;

  public:
    DisplayCliOperation(absl::string_view input, AirfoilType input_type);

    virtual bool execute() override;
};

enum class CliOperationType { OPTIMIZE, FITNESS, CONVERT, DISPLAY };

class Cli {
    std::optional<CliOperationType> operation;

    MeasurerType measurer_type = MeasurerType::NEURALFOIL;
    NeuralFoilBackend neuralfoil_backend = NeuralFoilBackend::AUTO;
    NeuralFoilModelSize neuralfoil_model_size = NeuralFoilModelSize::XXLARGE;
    bool use_viterna_corrigan = true;
    uint64_t n_candidates = 32;
    uint64_t n_mutations = 10;
    uint64_t n_generations = 1000;

    std::optional<absl::string_view> input;
    std::optional<AirfoilType> input_type;
    std::optional<absl::string_view> output;

    Cli() = default;

    std::unique_ptr<Measurer> constructMeasurer();

  public:
    static std::optional<Cli> create(int argc, char* const* argv);

    // nullptr on failure
    std::unique_ptr<CliOperation> getOperation();
};

} // namespace afo
