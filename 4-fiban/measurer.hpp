#pragma once

#include "airfoil.hpp"
#include <absl/strings/string_view.h>
#include <absl/types/span.h>
#include <atomic>
#include <memory>

namespace afo {

enum class MeasurerType { NEURALFOIL, XFOIL };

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

enum class MeasureResultStatus { OK, BAD_AIRFOIL, SOLVE_FAILURE };

struct MeasureResult {
    // conf 0.0 to 1.0, 1.0 is most confident.
    double cl, cd, cm, conf;
    MeasureResultStatus status;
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
    std::atomic<uint64_t> n_measurements = 0;
    std::atomic<uint64_t> n_batches = 0;
    virtual bool rawMeasure(absl::Span<const MeasureInput> inputs,
                            absl::Span<MeasureResult> outputs) = 0;

    virtual std::string additionalInfoString() { return ""; };

  public:
    virtual ~Measurer() = default;

    // We use batched execution as this makes measuring significantly faster for some measurers.
    bool measure(absl::Span<const MeasureInput> inputs, absl::Span<MeasureResult> outputs);

    std::string infoString();
};

class NeuralFoilMeasurer : public Measurer {
    static constexpr absl::string_view models_dir = "neuralfoil-models";
    // START AI (Google Antigravity)
    struct Impl;
    std::unique_ptr<Impl> impl;

    virtual std::string additionalInfoString() override;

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
    // START AI (Google Antigravity)
    std::atomic<uint64_t> n_runs{0};
    std::atomic<uint64_t> n_invalid_inputs{0};
    std::atomic<uint64_t> n_convergence_failures{0};
    std::atomic<uint64_t> n_timeouts{0};

    virtual std::string additionalInfoString() override;
    // END AI

  public:
    virtual bool rawMeasure(absl::Span<const MeasureInput> inputs,
                            absl::Span<MeasureResult> output) override;
};

class MeasurementExtrapolator : public Measurer {
  protected:
    std::unique_ptr<Measurer> base_measurer;

    MeasurementExtrapolator(std::unique_ptr<Measurer>&& base_measurer);
};

class ViternaCorriganMeasurementExtrapolator : public MeasurementExtrapolator {
    // START AI (Google Antigravity)
    static constexpr double default_aspect_ratio = 10.0;
    std::atomic<uint64_t> n_extrapolated{0};

    virtual std::string additionalInfoString() override;
    // END AI

  public:
    ViternaCorriganMeasurementExtrapolator(std::unique_ptr<Measurer>&& base_measurer);

    virtual bool rawMeasure(absl::Span<const MeasureInput> inputs,
                            absl::Span<MeasureResult> output) override;
};

} // namespace afo
