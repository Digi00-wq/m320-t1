#include "../measurer.hpp"

namespace afo {

double fitnessFunction(const UulAirfoil& airfoil, Measurer& measurer) {
    double re = 5000000.;
    double alpha = 20.;

    std::optional<SeligAirfoil> selig = airfoil.toSeligAirfoil();
    if (!selig)
        return -100.;

    MeasureInput input{*selig, alpha, re, 0.05};
    MeasureResult result;
    measurer.measure(absl::MakeSpan(&input, 1), absl::MakeSpan(&result, 1));

    if (result.status != MeasureResultStatus::OK || result.conf < 0.9)
        return -100.;

    return result.cl / result.cd;
}

} // namespace afo
