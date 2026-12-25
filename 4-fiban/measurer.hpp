#pragma once

#include "airfoil.hpp"
#include <absl/strings/string_view.h>
#include <absl/types/span.h>
#include <memory>

namespace afo {

enum class MeasurerType { XFOIL, NEURALFOIL, HYBRID };

// return false on failure
bool measurerTypeFromString(absl::string_view str, MeasurerType& out);

struct MeasureResult {
    double cl, cd, cm, conf;
    bool ok;
};

struct MeasureInput {
    SeligAirfoil airfoil;
    // alpha = angle of attack
    // re = Reynold's number
    // tu = ambient turbulence
    // These are standard terms in aerodynamics, so they are not spelled out.
    double alpha;
    double re;
    double tu;
};

class Measurer {
  public:
    virtual ~Measurer() = default;

    static std::unique_ptr<Measurer> create(MeasurerType type);

    // We use batched execution as this makes measuring significantly faster for some measurers.
    virtual bool measure(const absl::Span<MeasureInput> inputs,
                         absl::Span<MeasureResult> outputs) = 0;
};

class NeuralFoilMeasurer : public Measurer {
  public:
    virtual bool measure(const absl::Span<MeasureInput> inputs,
                         absl::Span<MeasureResult> output) override;
};

/*
class XFoilMeasurer : public Measurer {
  public:
    virtual bool measure(const absl::Span<MeasureInput> inputs,
                         absl::Span<MeasureResult> output) override;
};

class NeuralFoilWithWindTunnelMeasurer : public Measurer {
  public:
    virtual bool measure(const absl::Span<MeasureInput> inputs,
                         absl::Span<MeasureResult> output) override;
};
*/

} // namespace afo
