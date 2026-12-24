#include "airfoil.hpp"

namespace afo {

bool airfoilTypeFromString(absl::string_view str, AirfoilType& out) {
    if (str == "selig")
        out = AirfoilType::SELIG;
    else if (str == "uul")
        out = AirfoilType::UUL;
    else
        return false;

    return true;
}

} // namespace afo
