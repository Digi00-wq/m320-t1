#pragma once

#include "point.hpp"
#include <absl/strings/string_view.h>
#include <array>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace afo {

enum class AirfoilType { UUL, SELIG };

// return false on failure
bool airfoilTypeFromString(absl::string_view str, AirfoilType& out);

struct UulAirfoil;
struct SeligAirfoil;

struct Airfoil {
    virtual ~Airfoil() = default;

    virtual std::optional<UulAirfoil> toUulAirfoil() const = 0;
    virtual std::optional<SeligAirfoil> toSeligAirfoil() const = 0;

    virtual std::string serialize() const = 0;
};

// Uniform upper/lower Airfoil
struct UulAirfoil : public Airfoil {
    static constexpr uint64_t n_points = 128;

    // First is leading edge, last is trailing edge
    std::array<double, n_points> upper;
    std::array<double, n_points> lower;

    static std::optional<UulAirfoil> deserialize(absl::string_view serialized);

    inline UulAirfoil() {};

    // Trailing edge -> upper surface -> lower surface -> trailing edge
    const double* upperToLowerIdxPtr(uint64_t upper_to_lower_idx) const;

    // Interpolate from idx = 0..2*n_points-1 via a catmull-rom spline
    std::optional<Point> interpolateUpperToLower(double idx) const;

    // Translate the leading / trailing edge onto y=0.
    bool canonicalize();

    bool isValid() const;

    inline std::optional<UulAirfoil> toUulAirfoil() const override { return *this; };
    std::optional<SeligAirfoil> toSeligAirfoil() const override;

    std::string serialize() const override;
};

struct SeligAirfoil : public Airfoil {
  public:
    std::vector<Point> points;

    static std::optional<SeligAirfoil> deserialize(absl::string_view serialized);

    inline SeligAirfoil() {};

    std::optional<UulAirfoil> toUulAirfoil() const override;
    inline std::optional<SeligAirfoil> toSeligAirfoil() const override { return *this; };

    std::string serialize() const override;
};

} // namespace afo
