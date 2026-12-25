#include "airfoil.hpp"
#include "display.hpp"
#include "measurer.hpp"
#include "optimizer.hpp"
#include "point.hpp"
#include <absl/status/status.h>
#include <absl/status/statusor.h>
#include <absl/strings/string_view.h>
#include <charconv>
#include <cstddef>
#include <fstream>
#include <ios>
#include <iostream>

using namespace afo;

enum class OperationType { OPTIMIZE, FITNESS, CONVERT, DISPLAY };

static absl::StatusOr<std::string> readFileContents(absl::string_view path) {
    std::ifstream file{std::string(path), std::ios::binary};

    if (!file.good())
        return absl::InternalError("File read failed");

    std::ostringstream ss;
    ss << file.rdbuf();

    return ss.str();
}

absl::Status writeFileContents(absl::string_view path, absl::string_view contents) {
    std::ofstream file{std::string(path), std::ios::binary};

    file.write(contents.data(), contents.size());

    if (file.good())
        return absl::OkStatus();

    return absl::InternalError("File write failed");
}

int main(int argc, char** argv) {
    std::vector<absl::string_view> args(argc - 1);

    for (int i = 1; i < argc; i++) {
        args[i - 1] = argv[i];
    }

    // TODO: error handling

    std::optional<uint64_t> population_size = 256;
    std::optional<uint64_t> n_generations = 5000;
    std::optional<MeasurerType> measurer = MeasurerType::HYBRID;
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
            if (s == "--population-size") {
                std::from_chars(next.begin(), next.end(), population_size.value());
            } else if (s == "--num-generations") {
                std::from_chars(next.begin(), next.end(), n_generations.value());
            } else if (s == "--measurer") {
                MeasurerType t;
                if (measurerTypeFromString(next, t))
                    measurer.emplace(t);
            } else if (s == "--input") {
                input_file = next;
            } else if (s == "--input-type") {
                AirfoilType t;
                if (airfoilTypeFromString(next, t))
                    input_type.emplace(t);
            } else if (s == "--output") {
                output_file = next;
            } else {
                i--;
            }
        }
    }

    if (operation == OperationType::CONVERT) {
        std::string input = *readFileContents(input_file.value());
        std::string output;

        if (*input_type == AirfoilType::UUL) {
            output = UulAirfoil(input).toSeligAirfoil().serialize();
        } else {
            output = SeligAirfoil(input).toUulAirfoil().serialize();
        }

        writeFileContents(*output_file, output);
    } else if (operation == OperationType::OPTIMIZE) {
        std::cout << "123" << std::endl;
    } else if (operation == OperationType::DISPLAY) {
        std::string input = *readFileContents(*input_file);

        UulAirfoil airfoil;

        if (input_type == AirfoilType::SELIG) {
            airfoil = SeligAirfoil(input).toUulAirfoil();
        } else {
            airfoil = UulAirfoil(input);
        }

        std::cout << airfoilAsciiString(airfoil) << std::endl;
    }
}
