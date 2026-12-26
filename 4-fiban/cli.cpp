#include "cli.hpp"
#include "display.hpp"
#include "files.hpp"
#include "measurer.hpp"
#include "optimizer.hpp"
#include <charconv>
#include <cstdint>
#include <iostream>
#include <utility>

namespace afo {

// TODO: error handling in CliOperations
// TODO: cleanup CliOperations

OptimizeCliOperation::OptimizeCliOperation(uint64_t n_candidates, uint64_t n_mutations,
                                           uint64_t n_generations, absl::string_view output,
                                           std::unique_ptr<Measurer> measurer)
    : n_candidates(n_candidates), n_mutations(n_mutations), n_generations(n_generations),
      output(output), measurer(std::move(measurer)) {}

bool OptimizeCliOperation::execute() {
    std::cout << measurer->infoString() << std::endl;

    Optimizer optimizer(n_candidates, n_mutations, fitnessFunction, *measurer);

    for (uint64_t i = 0; i < n_generations; i++) {
        optimizer.nextGeneration();

        const UulAirfoilWithFitness& best = optimizer.currentBest();
        std::cout << "best fitness: " << best.fitness << std::endl;
        std::cout << airfoilAsciiString(best.airfoil) << std::endl;
    }

    std::cout << measurer->infoString() << std::endl;

    writeFileContents(output, optimizer.currentBest().airfoil.serialize());

    return true;
}

FitnessCliOperation::FitnessCliOperation(absl::string_view input, AirfoilType input_type,
                                         std::unique_ptr<Measurer> measurer)
    : input(input), input_type(input_type), measurer(std::move(measurer)) {}

bool FitnessCliOperation::execute() {
    // TODO:
    return true;
}

ConvertCliOperation::ConvertCliOperation(absl::string_view input, AirfoilType input_type,
                                         absl::string_view output)
    : input(input), input_type(input_type), output(output) {}

bool ConvertCliOperation::execute() {
    std::string input_contents = *readFileContents(input);
    std::optional<std::string> output_contents;

    if (input_type == AirfoilType::UUL) {
        if (std::optional<UulAirfoil> uul = UulAirfoil::deserialize(input_contents)) {
            if (std::optional<SeligAirfoil> selig = uul->toSeligAirfoil())
                output_contents = selig->serialize();
        }
    } else {
        if (std::optional<SeligAirfoil> selig = SeligAirfoil::deserialize(input_contents)) {
            if (std::optional<UulAirfoil> uul = selig->toUulAirfoil())
                output_contents = uul->serialize();
        }
    }

    writeFileContents(output, *output_contents);

    return true;
}

DisplayCliOperation::DisplayCliOperation(absl::string_view input, AirfoilType input_type)
    : input(input), input_type(input_type) {}

bool DisplayCliOperation::execute() {

    std::string input_contents = *readFileContents(input);

    std::optional<UulAirfoil> airfoil;

    if (input_type == AirfoilType::SELIG) {
        std::optional<SeligAirfoil> selig = SeligAirfoil::deserialize(input_contents);
        airfoil = selig->toUulAirfoil();
    } else {
        airfoil = UulAirfoil::deserialize(input_contents);
    }

    std::cout << airfoilAsciiString(*airfoil) << std::endl;

    return true;
}

template <typename T> static bool parseUint64(absl::string_view str, T& out) {
    uint64_t tmp;
    if (std::from_chars(str.begin(), str.end(), tmp).ec == std::errc{})
        out = tmp;
    else
        return false;
    return true;
}

template <typename T> static bool parseBool(absl::string_view str, T& out) {
    if (str == "true") {
        out = true;
    } else if (str == "false") {
        out = false;
    } else
        return false;
    return true;
}

std::unique_ptr<Measurer> Cli::constructMeasurer() {
    std::unique_ptr<Measurer> measurer = nullptr;

    switch (measurer_type) {
    case MeasurerType::NEURALFOIL: {
        measurer = std::make_unique<NeuralFoilMeasurer>(neuralfoil_model_size, neuralfoil_backend);
        break;
    }
    case MeasurerType::XFOIL: {
        measurer = std::make_unique<XFoilMeasurer>();
        break;
    }
    }

    if (use_viterna_corrigan) {
        measurer = std::make_unique<ViternaCorriganMeasurementExtrapolator>(std::move(measurer));
    }

    return measurer;
}

std::optional<Cli> Cli::create(int argc, char* const* argv) {
    Cli cli;

    std::vector<absl::string_view> args;

    for (int i = 1; i < argc; i++) {
        args.push_back(argv[i]);
    }

    for (size_t i = 0; i < args.size(); i++) {
        absl::string_view s = args[i];

        if (s == "optimize")
            cli.operation = CliOperationType::OPTIMIZE;
        else if (s == "fitness")
            cli.operation = CliOperationType::FITNESS;
        else if (s == "convert")
            cli.operation = CliOperationType::CONVERT;
        else if (s == "display")
            cli.operation = CliOperationType::DISPLAY;
        else if (i < args.size() - 1) {
            i++;
            absl::string_view next = args[i];

            if (s == "--measurer-type") {
                MeasurerType tmp;
                if (measurerTypeFromString(next, tmp)) {
                    cli.measurer_type = tmp;
                } else {
                    std::cerr << "Error: Invalid --measurer-type" << std::endl;
                    return std::nullopt;
                }
            } else if (s == "--neuralfoil-backend") {
                NeuralFoilBackend tmp;
                if (neuralFoilBackendFromString(next, tmp)) {
                    cli.neuralfoil_backend = tmp;
                } else {
                    std::cerr << "Error: Invalid --neuralfoil-backend" << std::endl;
                    return std::nullopt;
                }
            } else if (s == "--neuralfoil-model-size") {
                NeuralFoilModelSize tmp;
                if (neuralFoilModelSizeFromString(next, tmp)) {
                    cli.neuralfoil_model_size = tmp;
                } else {
                    std::cerr << "Error: Invalid --neuralfoil-model-size" << std::endl;
                    return std::nullopt;
                }
            } else if (s == "--use-viterna-corrigan") {
                if (!parseBool(next, cli.use_viterna_corrigan)) {
                    std::cerr << "Error: Invalid --use-viterna-corrigan" << std::endl;
                    return std::nullopt;
                }
            } else if (s == "--n-candidates") {
                if (!parseUint64(next, cli.n_candidates)) {
                    std::cerr << "Error: Invalid --n-candidates" << std::endl;
                    return std::nullopt;
                }
            } else if (s == "--n-mutations") {
                if (!parseUint64(next, cli.n_mutations)) {
                    std::cerr << "Error: Invalid --n-mutations" << std::endl;
                    return std::nullopt;
                }
            } else if (s == "--n-generations") {
                if (!parseUint64(next, cli.n_generations)) {
                    std::cerr << "Error: Invalid --n-generations" << std::endl;
                    return std::nullopt;
                }
            } else if (s == "--input") {
                cli.input = next;
            } else if (s == "--input-type") {
                AirfoilType tmp;
                if (airfoilTypeFromString(next, tmp)) {
                    cli.input_type = tmp;
                } else {
                    std::cerr << "Error: Invalid --input-type" << std::endl;
                    return std::nullopt;
                }
            } else if (s == "--output") {
                cli.output = next;
            } else {
                i--;
            }
        } else {
            std::cerr << "Error: Unknown CLI arg.";
            return std::nullopt;
        }
    }

    return cli;
}

std::unique_ptr<CliOperation> Cli::getOperation() {
    if (!operation)
        return nullptr;

    switch (*operation) {
    case CliOperationType::OPTIMIZE: {

        if (!output) {
            std::cerr << "Error: Underspecified command. Please pass --output.";
            return nullptr;
        }

        return std::make_unique<OptimizeCliOperation>(n_candidates, n_mutations, n_generations,
                                                      *output, constructMeasurer());
    }

    case CliOperationType::FITNESS: {
        if (!input || !input_type) {
            std::cerr << "Error: Underspecified command. Please pass --input and --input-type";
            return nullptr;
        }

        return std::make_unique<FitnessCliOperation>(*input, *input_type, constructMeasurer());
    }

    case CliOperationType::CONVERT: {
        if (!input || !input_type || !output) {
            std::cerr
                << "Error: Underspecified command. Please pass --input, --input-type and --output";
            return nullptr;
        }

        return std::make_unique<ConvertCliOperation>(*input, *input_type, *output);
    }

    case CliOperationType::DISPLAY: {
        if (!input || !input_type) {
            std::cerr << "Error: Underspecified command. Please pass --input and --input-type";
            return nullptr;
        }

        return std::make_unique<DisplayCliOperation>(*input, *input_type);
    }
    }

    return nullptr;
}

} // namespace afo
