#pragma once

#include "airfoil.hpp"
#include <absl/strings/string_view.h>
#include <absl/types/span.h>
#include <memory>

namespace afo {

enum class MeasurerType { XFOIL, NEURALFOIL, HYBRID };

// return false on failure
bool measurerTypeFromString(absl::string_view str, MeasurerType& out);

// START AI (Google Antigravity)
enum class NeuralFoilModelSize {
    XXSMALL,
    XSMALL,
    SMALL,
    MEDIUM,
    LARGE,
    XLARGE,
    XXLARGE,
    XXXLARGE,
};

enum class NeuralFoilBackend { AUTO, CUDA, CPU };

// return false on failure
bool neuralFoilModelSizeFromString(absl::string_view str, NeuralFoilModelSize& out);
bool neuralFoilBackendFromString(absl::string_view str, NeuralFoilBackend& out);
// END AI

struct MeasureResult {
    // conf 0.0 to 1.0, 1.0 is most confident.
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
  private:
    virtual bool rawMeasure(absl::Span<const MeasureInput> inputs,
                            absl::Span<MeasureResult> outputs) = 0;

  public:
    virtual ~Measurer() = default;

    // We use batched execution as this makes measuring significantly faster for some measurers.
    bool measure(absl::Span<const MeasureInput> inputs, absl::Span<MeasureResult> outputs);
};

class NeuralFoilMeasurer : public Measurer {
    static constexpr absl::string_view models_dir = "neuralfoil-models";
    // START AI (Google Antigravity)
    struct Impl;
    std::unique_ptr<Impl> impl;

  public:
    NeuralFoilMeasurer(NeuralFoilModelSize model_size, NeuralFoilBackend backend);
    ~NeuralFoilMeasurer() override;

    NeuralFoilMeasurer(const NeuralFoilMeasurer&) = delete;
    NeuralFoilMeasurer& operator=(const NeuralFoilMeasurer&) = delete;
    // END AI

    virtual bool rawMeasure(absl::Span<const MeasureInput> inputs,
                            absl::Span<MeasureResult> output) override;
};

class XFoilMeasurer : public Measurer {
  public:
    virtual bool rawMeasure(absl::Span<const MeasureInput> inputs,
                            absl::Span<MeasureResult> output) override;
};

class ViternaCorriganExtrapolator : public Measurer {
    ViternaCorriganExtrapolator(std::unique_ptr<Measurer>&& base_measurer);

    virtual bool rawMeasure(absl::Span<const MeasureInput> inputs,
                            absl::Span<MeasureResult> output) override;
};

} // namespace afo
