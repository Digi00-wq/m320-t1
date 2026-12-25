#pragma once

#include "airfoil.hpp"
#include <absl/strings/string_view.h>
#include <absl/types/span.h>
#include <memory>

// START AI (Google Antigravity)
struct OrtApi;
struct OrtEnv;
struct OrtSessionOptions;
struct OrtSession;
struct OrtMemoryInfo;
// END AI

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
    // START AI (Google Antigravity)
    const OrtApi* api = nullptr;
    OrtEnv* env = nullptr;
    OrtSessionOptions* session_options = nullptr;
    OrtSession* session = nullptr;
    OrtMemoryInfo* memory_info = nullptr;
    bool using_cuda = false;

  public:
    NeuralFoilMeasurer(NeuralFoilModelSize model_size = NeuralFoilModelSize::XXLARGE,
                       NeuralFoilBackend backend = NeuralFoilBackend::AUTO,
                       absl::string_view models_dir = "neuralfoil-models");
    ~NeuralFoilMeasurer() override;

    NeuralFoilMeasurer(const NeuralFoilMeasurer&) = delete;
    NeuralFoilMeasurer& operator=(const NeuralFoilMeasurer&) = delete;

    bool isReady() const { return session != nullptr; }
    bool isUsingCuda() const { return using_cuda; }
    // END AI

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
