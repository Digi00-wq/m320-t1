#include "measurer.hpp"
#include "optimizer.hpp"
#include <absl/strings/string_view.h>
#include <charconv>
#include <cstddef>
#include <iostream>

using namespace afo;

enum class OperationType { OPTIMIZE, FITNESS, CONVERT };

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
    std::optional<absl::string_view> output_file;

    for (size_t i = 0; i < args.size(); i++) {
        absl::string_view s = args[i];

        if (s == "optimize")
            operation = OperationType::OPTIMIZE;
        else if (s == "fitness")
            operation = OperationType::FITNESS;
        else if (s == "convert")
            operation = OperationType::CONVERT;
        else if (i < args.size() - 1) {
            absl::string_view next = args[i + 1];
            if (s == "--population-size") {
                std::from_chars(next.begin(), next.end(), population_size.value());
            } else if (s == "--num-generations") {
                std::from_chars(next.begin(), next.end(), population_size.value());
            } else if (s == "--measurer") {
                measurerTypeFromString(next, measurer.value());
            } else if (s == "--input") {
                input_file = next;
            } else if (s == "--output") {
                output_file = next;
            }
        }
    }

    if (operation == OperationType::OPTIMIZE) {
        std::cout << "123" << std::endl;
    }
}
