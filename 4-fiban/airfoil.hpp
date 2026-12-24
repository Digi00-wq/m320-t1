#pragma once

#include "point.hpp"
#include <absl/strings/string_view.h>
#include <array>
#include <cstdint>
#include <string>

namespace afo {

enum class AirfoilType { UUL, SELIG };

// return false in failure
bool airfoilTypeFromString(absl::string_view str, AirfoilType& out);

class Airfoil {
  public:
    virtual ~Airfoil() = default;

    virtual std::string serialize() const = 0;
};

class SeligAirfoil;

// Uniform upper/lower Airfoil
class UulAirfoil : public Airfoil {
    static constexpr uint64_t n_points = 128;

    // First is leading edge, last is trailing edge
    // All except first and last are positive
    std::array<double, n_points> upper;
    std::array<double, n_points> lower;

  public:
    double* upperToLowerIdxPtr(uint64_t upper_to_lower_idx);

    Point interpolate(double idx);

    SeligAirfoil toSeligAirfoil() const;
    std::string serialize() const override;
};

class SeligAirfoil : public Airfoil {
  public:
    UulAirfoil toUutAirfoil() const;
    std::string serialize() const override;
};

} // namespace afo
