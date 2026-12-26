#include "airfoil.hpp"
#include "display.hpp"
#include "files.hpp"
#include "measurer.hpp"
#include "optimizer.hpp"
#include "point.hpp"
#include <absl/status/status.h>
#include <absl/status/statusor.h>
#include <absl/strings/string_view.h>
#include <charconv>
#include <cstddef>
#include <iostream>

using namespace afo;

enum class OperationType { OPTIMIZE, FITNESS, CONVERT, DISPLAY };

int main(int argc, char** argv) {
    std::vector<absl::string_view> args(argc - 1);

    for (int i = 1; i < argc; i++) {
        args[i - 1] = argv[i];
    }

    // TODO: error handling

    std::optional<uint64_t> n_candidates = 64;
    std::optional<uint64_t> n_mutations = 10;
    std::optional<uint64_t> n_generations = 1000;
    std::optional<MeasurerType> measurer_type = MeasurerType::HYBRID;
    std::optional<OperationType> operation;
    std::optional<absl::string_view> input_file;
    std::optional<AirfoilType> input_type;
    std::optional<absl::string_view> output_file;

    for (size_t i = 0; i < args.size(); i++) {
        absl::string_view s = args[i];

        if (s == "optimize")
            operation = OperationType::OPTIMIZE;
        else if (s == "fitness")
            operation = OperationType::FITNESS;
        else if (s == "convert")
            operation = OperationType::CONVERT;
        else if (s == "display")
            operation = OperationType::DISPLAY;
        else if (i < args.size() - 1) {
            i++;
            absl::string_view next = args[i];
            if (s == "--n-candidates") {
                uint64_t tmp;
                if (std::from_chars(next.begin(), next.end(), tmp).ec != std::errc{})
                    n_candidates = tmp;
            } else if (s == "--n-mutations") {
                uint64_t tmp;
                if (std::from_chars(next.begin(), next.end(), tmp).ec != std::errc{})
                    n_mutations = tmp;
            } else if (s == "--n-generations") {
                uint64_t tmp;
                if (std::from_chars(next.begin(), next.end(), tmp).ec != std::errc{})
                    n_generations = tmp;
            } else if (s == "--measurer") {
                MeasurerType tmp;
                if (measurerTypeFromString(next, tmp))
                    measurer_type.emplace(tmp);
            } else if (s == "--input") {
                input_file = next;
            } else if (s == "--input-type") {
                AirfoilType tmp;
                if (airfoilTypeFromString(next, tmp))
                    input_type.emplace(tmp);
            } else if (s == "--output") {
                output_file = next;
            } else {
                i--;
            }
        }
    }

    if (operation == OperationType::CONVERT) {
        std::string input = *readFileContents(input_file.value());
        std::optional<std::string> output;

        if (*input_type == AirfoilType::UUL) {
            if (std::optional<UulAirfoil> uul = UulAirfoil::deserialize(input)) {
                if (std::optional<SeligAirfoil> selig = uul->toSeligAirfoil())
                    output = selig->serialize();
            }
        } else {
            if (std::optional<SeligAirfoil> selig = SeligAirfoil::deserialize(input)) {
                if (std::optional<UulAirfoil> uul = selig->toUulAirfoil())
                    output = uul->serialize();
            }
        }

        writeFileContents(*output_file, *output);
    } else if (operation == OperationType::OPTIMIZE) {
        std::unique_ptr<Measurer> measurer;

        if (measurer_type == MeasurerType::NEURALFOIL) {
            // TODO: make these a cli flag
            measurer = std::make_unique<NeuralFoilMeasurer>(NeuralFoilModelSize::XXLARGE,
                                                            NeuralFoilBackend::AUTO);
        }
        // TODO: add the other measurers

        std::cout << measurer->infoString() << std::endl;

        Optimizer optimizer(*n_candidates, *n_mutations, fitnessFunction, *measurer);

        for (uint64_t i = 0; i < *n_generations; i++) {
            optimizer.nextGeneration();

            const UulAirfoilWithFitness& best = optimizer.currentBest();
            std::cout << "best fitness: " << best.fitness << std::endl;
            std::cout << airfoilAsciiString(best.airfoil) << std::endl;
        }

        std::cout << measurer->infoString() << std::endl;

        writeFileContents(*output_file, optimizer.currentBest().airfoil.serialize());

    } else if (operation == OperationType::DISPLAY) {
        std::string input = *readFileContents(*input_file);

        std::optional<UulAirfoil> airfoil;

        if (input_type == AirfoilType::SELIG) {
            std::optional<SeligAirfoil> selig = SeligAirfoil::deserialize(input);
            airfoil = selig->toUulAirfoil();
        } else {
            airfoil = UulAirfoil::deserialize(input);
        }

        std::cout << airfoilAsciiString(*airfoil) << std::endl;
    }
}
