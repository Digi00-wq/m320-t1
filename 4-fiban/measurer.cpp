#include "measurer.hpp"

namespace afo {

bool measurerTypeFromString(absl::string_view str, MeasurerType& out) {
    if (str == "xfoil")
        out = MeasurerType::XFOIL;
    else if (str == "neuralfoil")
        out = MeasurerType::NEURALFOIL;
    else if (str == "hybrid")
        out = MeasurerType::HYBRID;
    else
        return false;
    return true;
}

std::unique_ptr<Measurer> Measurer::create(MeasurerType type) {
    if (type == MeasurerType::NEURALFOIL) {
        return std::make_unique<NeuralFoilMeasurer>();
    } else if (type == MeasurerType::XFOIL) {
        return std::make_unique<XFoilMeasurer>();
    } else if (type == MeasurerType::HYBRID) {
        return std::make_unique<HybridMeasurer>();
    }
    return nullptr;
}

std::optional<MeasureResult> Measurer::measure(const UulAirfoil& airfoil, double alpha, double re,
                                               double tu) {
    return measure(airfoil.toSeligAirfoil(), alpha, re, tu);
}

} // namespace afo
