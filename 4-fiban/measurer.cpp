#include "measurer.hpp"

namespace afo {

bool measurerTypeFromString(absl::string_view str, MeasurerType& out) {
    if (str == "xfoil")
        out = MeasurerType::XFOIL;
    if (str == "neuralfoil")
        out = MeasurerType::NEURALFOIL;
    if (str == "hybrid")
        out = MeasurerType::HYBRID;
    else
        return false;
    return true;
}

} // namespace afo
