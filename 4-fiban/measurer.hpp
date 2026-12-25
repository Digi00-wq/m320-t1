#pragma once

#include "airfoil.hpp"
#include <absl/strings/string_view.h>
#include <memory>
#include <optional>

namespace afo {

enum class MeasurerType { XFOIL, NEURALFOIL, HYBRID };

// return false on failure
bool measurerTypeFromString(absl::string_view str, MeasurerType& out);

struct MeasureResult {
    double cl, cd, cm, conf;
};

class Measurer {
  public:
    virtual ~Measurer() = 0;

    static std::unique_ptr<Measurer> create(MeasurerType type);

    // alpha = angle of attack
    // re = Reynold's number
    // tu = ambient turbulence
    // These are standard terms in aerodynamics, so they are not spelled out.
    virtual std::optional<MeasureResult> measure(const SeligAirfoil& airfoil, double alpha,
                                                 double re, double tu) = 0;

    std::optional<MeasureResult> measure(const UulAirfoil& airfoil, double alpha, double re,
                                         double tu);
};

class NeuralFoilMeasurer : public Measurer {
    std::optional<MeasureResult> measure(const SeligAirfoil& airfoil, double alpha, double re,
                                         double tu) override;
};

class XFoilMeasurer : public Measurer {
    std::optional<MeasureResult> measure(const SeligAirfoil& airfoil, double alpha, double re,
                                         double tu) override;
};

class HybridMeasurer : public Measurer {
    std::optional<MeasureResult> measure(const SeligAirfoil& airfoil, double alpha, double re,
                                         double tu) override;
};

} // namespace afo
