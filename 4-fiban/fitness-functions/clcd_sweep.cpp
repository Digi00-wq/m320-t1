#include "../measurer.hpp"
#include <array>

namespace afo {

double clSum(const UulAirfoil& airfoil, Measurer& measurer, double re, double tu) {
    std::vector<MeasureInput> inputs;

    for (uint64_t i = 0; i < 20; i++) {
        if (std::optional<SeligAirfoil> selig = airfoil.toSeligAirfoil()) {
            inputs.emplace_back(*selig, (double)i, re, tu);
        }
    }

    std::vector<MeasureResult> outputs(inputs.size());

    measurer.measure(absl::MakeSpan(inputs), absl::MakeSpan(outputs));

    double cl_sum = 0;

    for (const auto& x : outputs) {
        if (x.status != MeasureResultStatus::OK && x.conf > 0.9)
            cl_sum += x.cl / x.cd;
    }

    return cl_sum;
}

double fitnessFunction(const UulAirfoil& airfoil, Measurer& measurer) {
    std::array re{50000.};

    double sum = 0;

    for (double x : re) {
        sum += clSum(airfoil, measurer, x, 0.0005);
    }

    return sum;
}

} // namespace afo
