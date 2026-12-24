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

} // namespace afo
