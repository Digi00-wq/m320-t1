#include "measurer.hpp"
#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <cmath>
#include <csignal>
#include <cstdint>
#include <cstdio>
#include <fcntl.h>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <numbers>
#include <onnxruntime_c_api.h>
#include <sstream>
#include <string>
#include <sys/wait.h>
#include <thread>
#include <unistd.h>
#include <utility>
#include <vector>

namespace afo {

bool measurerTypeFromString(absl::string_view str, MeasurerType& out) {
    if (str == "xfoil")
        out = MeasurerType::XFOIL;
    else if (str == "neuralfoil")
        out = MeasurerType::NEURALFOIL;
    else
        return false;
    return true;
}

// START AI (Google Antigravity)
static const char* modelSizeName(NeuralFoilModelSize size) {
    switch (size) {
    case NeuralFoilModelSize::XXSMALL:
        return "xxsmall";
    case NeuralFoilModelSize::XSMALL:
        return "xsmall";
    case NeuralFoilModelSize::SMALL:
        return "small";
    case NeuralFoilModelSize::MEDIUM:
        return "medium";
    case NeuralFoilModelSize::LARGE:
        return "large";
    case NeuralFoilModelSize::XLARGE:
        return "xlarge";
    case NeuralFoilModelSize::XXLARGE:
        return "xxlarge";
    case NeuralFoilModelSize::XXXLARGE:
        return "xxxlarge";
    }
    return "xxlarge";
}

bool neuralFoilModelSizeFromString(absl::string_view str, NeuralFoilModelSize& out) {
    if (str == "xxsmall")
        out = NeuralFoilModelSize::XXSMALL;
    else if (str == "xsmall")
        out = NeuralFoilModelSize::XSMALL;
    else if (str == "small")
        out = NeuralFoilModelSize::SMALL;
    else if (str == "medium")
        out = NeuralFoilModelSize::MEDIUM;
    else if (str == "large")
        out = NeuralFoilModelSize::LARGE;
    else if (str == "xlarge")
        out = NeuralFoilModelSize::XLARGE;
    else if (str == "xxlarge")
        out = NeuralFoilModelSize::XXLARGE;
    else if (str == "xxxlarge")
        out = NeuralFoilModelSize::XXXLARGE;
    else
        return false;
    return true;
}

bool neuralFoilBackendFromString(absl::string_view str, NeuralFoilBackend& out) {
    if (str == "auto")
        out = NeuralFoilBackend::AUTO;
    else if (str == "cuda")
        out = NeuralFoilBackend::CUDA;
    else if (str == "cpu")
        out = NeuralFoilBackend::CPU;
    else
        return false;
    return true;
}

// END AI

bool Measurer::measure(absl::Span<const MeasureInput> inputs, absl::Span<MeasureResult> outputs) {
    if (inputs.size() != outputs.size())
        return false;

    n_measurements += inputs.size();
    n_batches++;

    return rawMeasure(inputs, outputs);
}

std::string Measurer::infoString() {
    std::string s;
    s += "Measurements: " + std::to_string(n_measurements) + '\n';
    s += "Batches: " + std::to_string(n_batches) + '\n';

    return s + additionalInfoString();
}

// START AI (Google Antigravity)
static const char* backendName(NeuralFoilBackend backend) {
    switch (backend) {
    case NeuralFoilBackend::AUTO:
        return "auto";
    case NeuralFoilBackend::CUDA:
        return "cuda";
    case NeuralFoilBackend::CPU:
        return "cpu";
    }
    return "auto";
}

struct NeuralFoilMeasurer::Impl {
    const OrtApi* api = nullptr;
    OrtEnv* env = nullptr;
    OrtSessionOptions* session_options = nullptr;
    OrtSession* session = nullptr;
    OrtMemoryInfo* memory_info = nullptr;
    NeuralFoilModelSize model_size = NeuralFoilModelSize::XXLARGE;
    NeuralFoilBackend requested_backend = NeuralFoilBackend::AUTO;
    bool using_cuda = false;
    std::string init_error;

    std::atomic<uint64_t> n_invalid_inputs{0};
    std::atomic<uint64_t> n_cst_fit_failures{0};
    std::atomic<uint64_t> n_onnx_failures{0};

    ~Impl() {
        if (!api)
            return;
        if (memory_info)
            api->ReleaseMemoryInfo(memory_info);
        if (session)
            api->ReleaseSession(session);
        if (session_options)
            api->ReleaseSessionOptions(session_options);
        if (env)
            api->ReleaseEnv(env);
    }
};

NeuralFoilMeasurer::NeuralFoilMeasurer(NeuralFoilModelSize model_size, NeuralFoilBackend backend)
    : impl(std::make_unique<Impl>()) {
    impl->model_size = model_size;
    impl->requested_backend = backend;

    impl->api = OrtGetApiBase()->GetApi(ORT_API_VERSION);
    if (!impl->api) {
        impl->init_error = "ONNX Runtime API unavailable";
        return;
    }

    OrtStatus* status =
        impl->api->CreateEnv(ORT_LOGGING_LEVEL_WARNING, "airfoil_optimizer", &impl->env);
    if (status) {
        impl->init_error = impl->api->GetErrorMessage(status);
        impl->api->ReleaseStatus(status);
        impl->env = nullptr;
        return;
    }

    status = impl->api->CreateSessionOptions(&impl->session_options);
    if (status) {
        impl->init_error = impl->api->GetErrorMessage(status);
        impl->api->ReleaseStatus(status);
        impl->session_options = nullptr;
        return;
    }

    status = impl->api->SetSessionGraphOptimizationLevel(impl->session_options, ORT_ENABLE_ALL);
    if (status) {
        impl->api->ReleaseStatus(status);
    }

    if (backend == NeuralFoilBackend::AUTO || backend == NeuralFoilBackend::CUDA) {
        OrtCUDAProviderOptionsV2* cuda_opts = nullptr;
        status = impl->api->CreateCUDAProviderOptions(&cuda_opts);
        if (!status) {
            status = impl->api->SessionOptionsAppendExecutionProvider_CUDA_V2(impl->session_options,
                                                                              cuda_opts);
            impl->api->ReleaseCUDAProviderOptions(cuda_opts);
        }
        if (!status) {
            impl->using_cuda = true;
        } else {
            if (backend == NeuralFoilBackend::CUDA) {
                impl->init_error = impl->api->GetErrorMessage(status);
                impl->api->ReleaseStatus(status);
                return;
            }
            impl->api->ReleaseStatus(status);
        }
    }

    std::string model_path = std::string(models_dir) + "/" + modelSizeName(model_size) + ".onnx";
    status = impl->api->CreateSession(impl->env, model_path.c_str(), impl->session_options,
                                      &impl->session);
    if (status) {
        impl->init_error = impl->api->GetErrorMessage(status);
        impl->api->ReleaseStatus(status);
        impl->session = nullptr;
        return;
    }

    status =
        impl->api->CreateCpuMemoryInfo(OrtArenaAllocator, OrtMemTypeDefault, &impl->memory_info);
    if (status) {
        impl->init_error = impl->api->GetErrorMessage(status);
        impl->api->ReleaseStatus(status);
        impl->api->ReleaseSession(impl->session);
        impl->session = nullptr;
        impl->memory_info = nullptr;
    }
}

NeuralFoilMeasurer::~NeuralFoilMeasurer() = default;

std::string NeuralFoilMeasurer::additionalInfoString() {
    if (!impl)
        return "NeuralFoil: uninitialized\n";

    std::string s;
    s += "Model size: ";
    s += modelSizeName(impl->model_size);
    s += '\n';

    s += "Backend: ";
    if (!impl->session)
        s += "unavailable";
    else
        s += impl->using_cuda ? "CUDA" : "CPU";
    s += " (requested: ";
    s += backendName(impl->requested_backend);
    s += ")\n";

    if (!impl->session) {
        s += "Init error: " + impl->init_error + '\n';
    }

    s += "Invalid input failures: " +
         std::to_string(impl->n_invalid_inputs.load(std::memory_order_relaxed)) + '\n';
    s += "CST fit failures: " +
         std::to_string(impl->n_cst_fit_failures.load(std::memory_order_relaxed)) + '\n';
    s += "ONNX inference failures: " +
         std::to_string(impl->n_onnx_failures.load(std::memory_order_relaxed)) + '\n';
    return s;
}
// END AI

bool NeuralFoilMeasurer::rawMeasure(absl::Span<const MeasureInput> inputs,
                                    absl::Span<MeasureResult> output) {
    // START AI (Google Antigravity)
    if (!impl || !impl->session) {
        if (impl)
            impl->n_onnx_failures.fetch_add(inputs.size(), std::memory_order_relaxed);
        return false;
    }

    if (inputs.empty())
        return true;

    for (MeasureResult& res : output) {
        res = MeasureResult{0.0, 0.0, 0.0, 0.0, MeasureResultStatus::SOLVE_FAILURE};
    }

    uint64_t invalid_count = 0;
    uint64_t cst_fail_count = 0;

    auto solveLeastSquares = [](std::vector<double> a, std::vector<double> b, size_t m, size_t n,
                                double* x_out) {
        for (size_t k = 0; k < n; k++) {
            double norm_sq = 0.0;
            for (size_t i = k; i < m; i++) {
                double v = a[k * m + i];
                norm_sq += v * v;
            }
            double norm = std::sqrt(norm_sq);
            if (norm < 1e-15)
                continue;

            double x0 = a[k * m + k];
            double alpha = (x0 >= 0.0) ? -norm : norm;
            double v0 = x0 - alpha;

            a[k * m + k] = 1.0;
            double v_norm_sq = 1.0;
            for (size_t i = k + 1; i < m; i++) {
                a[k * m + i] /= v0;
                v_norm_sq += a[k * m + i] * a[k * m + i];
            }
            double beta = 2.0 / v_norm_sq;

            for (size_t j = k + 1; j < n; j++) {
                double dot = 0.0;
                for (size_t i = k; i < m; i++)
                    dot += a[k * m + i] * a[j * m + i];
                double scale = beta * dot;
                for (size_t i = k; i < m; i++)
                    a[j * m + i] -= scale * a[k * m + i];
            }

            double dot_b = 0.0;
            for (size_t i = k; i < m; i++)
                dot_b += a[k * m + i] * b[i];
            double scale_b = beta * dot_b;
            for (size_t i = k; i < m; i++)
                b[i] -= scale_b * a[k * m + i];

            a[k * m + k] = alpha;
        }

        for (size_t k = n; k-- > 0;) {
            double rhs = b[k];
            for (size_t j = k + 1; j < n; j++)
                rhs -= a[j * m + k] * x_out[j];
            double diag = a[k * m + k];
            x_out[k] = (std::abs(diag) > 1e-12) ? (rhs / diag) : 0.0;
        }
    };

    constexpr std::array<double, 8> binom = {1.0, 7.0, 21.0, 35.0, 35.0, 21.0, 7.0, 1.0};
    constexpr size_t n_features = 25;

    std::vector<float> batch_features;
    batch_features.reserve(inputs.size() * n_features);
    std::vector<size_t> valid_indices;
    valid_indices.reserve(inputs.size());
    std::vector<std::pair<double, double>> qc_shifts;
    qc_shifts.reserve(inputs.size());

    for (size_t idx = 0; idx < inputs.size(); idx++) {
        const MeasureInput& in = inputs[idx];
        const std::vector<Point>& pts = in.airfoil.points;
        const size_t m = pts.size();

        if (m < 18) {
            output[idx].status = MeasureResultStatus::BAD_AIRFOIL;
            invalid_count++;
            continue;
        }
        if (!std::isfinite(in.alpha) || !std::isfinite(in.re) || in.re <= 0.0 ||
            !std::isfinite(in.tu)) {
            invalid_count++;
            continue;
        }

        bool coords_ok = true;
        for (const Point& p : pts) {
            if (!std::isfinite(p.real()) || !std::isfinite(p.imag())) {
                coords_ok = false;
                break;
            }
        }
        if (!coords_ok) {
            output[idx].status = MeasureResultStatus::BAD_AIRFOIL;
            invalid_count++;
            continue;
        }

        // Normalize coordinates (matching AeroSandbox Airfoil.normalize)
        Point te = 0.5 * (pts.front() + pts.back());
        size_t le_dist_idx = 0;
        double max_dist_sq = std::norm(pts[0] - te);
        for (size_t i = 1; i < m; i++) {
            double d2 = std::norm(pts[i] - te);
            if (d2 > max_dist_sq) {
                max_dist_sq = d2;
                le_dist_idx = i;
            }
        }
        double chord_len = std::sqrt(max_dist_sq);
        if (chord_len <= 1e-12) {
            output[idx].status = MeasureResultStatus::BAD_AIRFOIL;
            invalid_count++;
            continue;
        }

        double scale = 1.0 / chord_len;
        Point le_orig = pts[le_dist_idx];
        double x_trans = -le_orig.real();
        double y_trans = -le_orig.imag();
        Point te_scaled = (te - le_orig) * scale;
        double rot_rad = -std::atan2(te_scaled.imag(), te_scaled.real());
        Point rot = std::polar(1.0, rot_rad);

        std::vector<Point> norm_pts(m);
        size_t le_idx = 0;
        for (size_t i = 0; i < m; i++) {
            norm_pts[i] = (pts[i] - le_orig) * scale * rot;
            if (norm_pts[i].real() < norm_pts[le_idx].real())
                le_idx = i;
        }

        // Fit Kulfan CST parameters via least squares (8 lower, 8 upper, LE weight, TE thickness)
        std::vector<double> a(m * 18, 0.0);
        std::vector<double> b(m, 0.0);
        for (size_t r = 0; r < m; r++) {
            double x = norm_pts[r].real();
            double y = norm_pts[r].imag();
            double omx = 1.0 - x;
            double c_val = std::sqrt(std::max(x, 0.0)) * omx;
            bool is_upper = (r <= le_idx);

            std::array<double, 8> xp;
            std::array<double, 8> omxp;
            xp[0] = 1.0;
            omxp[0] = 1.0;
            for (size_t j = 1; j < 8; j++) {
                xp[j] = xp[j - 1] * x;
                omxp[j] = omxp[j - 1] * omx;
            }

            size_t col_offset = is_upper ? 8 : 0;
            for (size_t j = 0; j < 8; j++) {
                a[(col_offset + j) * m + r] = c_val * binom[j] * xp[j] * omxp[7 - j];
            }
            a[16 * m + r] = x * std::pow(std::max(omx, 0.0), 8.5);
            a[17 * m + r] = is_upper ? (0.5 * x) : (-0.5 * x);
            b[r] = y;
        }

        std::array<double, 18> w{};
        solveLeastSquares(a, b, m, 18, w.data());
        size_t fit_cols = 18;
        if (w[17] < 0.0) {
            solveLeastSquares(a, b, m, 17, w.data());
            w[17] = 0.0;
            fit_cols = 17;
        }

        // Reject airfoils that cannot be faithfully represented by 8-weight Kulfan CST
        constexpr double max_cst_rmse = 0.0025;
        constexpr double max_cst_err = 0.010;
        double err_sq_sum = 0.0;
        double max_err = 0.0;
        for (size_t r = 0; r < m; r++) {
            double pred = 0.0;
            for (size_t c = 0; c < fit_cols; c++)
                pred += a[c * m + r] * w[c];
            double err = std::abs(pred - b[r]);
            err_sq_sum += err * err;
            max_err = std::max(max_err, err);
        }
        double rmse = std::sqrt(err_sq_sum / static_cast<double>(m));
        if (!std::isfinite(rmse) || rmse > max_cst_rmse || max_err > max_cst_err) {
            output[idx].status = MeasureResultStatus::BAD_AIRFOIL;
            cst_fail_count++;
            continue;
        }

        double delta_alpha_deg = rot_rad * (180.0 / std::numbers::pi);
        double alpha_eff_rad = (in.alpha + delta_alpha_deg) * (std::numbers::pi / 180.0);
        double cos_a = std::cos(alpha_eff_rad);
        double re_eff = in.re / scale;
        double n_crit = (in.tu > 0.0) ? std::clamp(-8.43 - 2.4 * std::log(in.tu), 1.0, 14.0) : 14.0;

        std::array<float, n_features> feat{};
        for (size_t j = 0; j < 8; j++) {
            feat[j] = static_cast<float>(w[8 + j]); // upper weights
            feat[8 + j] = static_cast<float>(w[j]); // lower weights
        }
        feat[16] = static_cast<float>(w[16]);        // leading_edge_weight
        feat[17] = static_cast<float>(w[17] * 50.0); // TE_thickness * 50
        feat[18] = static_cast<float>(std::sin(2.0 * alpha_eff_rad));
        feat[19] = static_cast<float>(cos_a);
        feat[20] = static_cast<float>(1.0 - cos_a * cos_a);
        feat[21] = static_cast<float>((std::log(re_eff) - 12.5) / 3.5);
        feat[22] = static_cast<float>((n_crit - 9.0) / 4.5);
        feat[23] = 1.0f; // xtr_upper
        feat[24] = 1.0f; // xtr_lower

        bool feat_ok = true;
        for (float f : feat) {
            if (!std::isfinite(f)) {
                feat_ok = false;
                break;
            }
        }
        if (!feat_ok) {
            invalid_count++;
            continue;
        }

        double x_trans_qc = -x_trans + 0.25 * ((1.0 / scale) * std::cos(rot_rad)) - 0.25;
        double y_trans_qc = -y_trans + 0.25 * ((1.0 / scale) * std::sin(-rot_rad));

        batch_features.insert(batch_features.end(), feat.begin(), feat.end());
        valid_indices.push_back(idx);
        qc_shifts.emplace_back(x_trans_qc, y_trans_qc);
    }

    if (invalid_count > 0)
        impl->n_invalid_inputs.fetch_add(invalid_count, std::memory_order_relaxed);
    if (cst_fail_count > 0)
        impl->n_cst_fit_failures.fetch_add(cst_fail_count, std::memory_order_relaxed);

    if (valid_indices.empty())
        return true;

    const int64_t batch_size = static_cast<int64_t>(valid_indices.size());
    const int64_t input_shape[2] = {batch_size, static_cast<int64_t>(n_features)};

    OrtValue* input_tensor = nullptr;
    OrtStatus* status = impl->api->CreateTensorWithDataAsOrtValue(
        impl->memory_info, batch_features.data(), batch_features.size() * sizeof(float),
        input_shape, 2, ONNX_TENSOR_ELEMENT_DATA_TYPE_FLOAT, &input_tensor);
    if (status) {
        impl->api->ReleaseStatus(status);
        impl->n_onnx_failures.fetch_add(valid_indices.size(), std::memory_order_relaxed);
        return false;
    }

    const char* input_names[] = {"input"};
    const char* output_names[] = {"output"};
    OrtValue* output_tensor = nullptr;

    status = impl->api->Run(impl->session, nullptr, input_names, &input_tensor, 1, output_names, 1,
                            &output_tensor);
    impl->api->ReleaseValue(input_tensor);
    if (status) {
        impl->api->ReleaseStatus(status);
        impl->n_onnx_failures.fetch_add(valid_indices.size(), std::memory_order_relaxed);
        return false;
    }

    float* out_data = nullptr;
    status = impl->api->GetTensorMutableData(output_tensor, reinterpret_cast<void**>(&out_data));
    if (status || !out_data) {
        if (status)
            impl->api->ReleaseStatus(status);
        impl->api->ReleaseValue(output_tensor);
        impl->n_onnx_failures.fetch_add(valid_indices.size(), std::memory_order_relaxed);
        return false;
    }

    uint64_t nonfinite_out = 0;
    for (size_t k = 0; k < valid_indices.size(); k++) {
        double conf = static_cast<double>(out_data[4 * k + 0]);
        double cl = static_cast<double>(out_data[4 * k + 1]);
        double cd = static_cast<double>(out_data[4 * k + 2]);
        double cm = static_cast<double>(out_data[4 * k + 3]) - cl * qc_shifts[k].first +
                    cd * qc_shifts[k].second;
        bool ok =
            std::isfinite(cl) && std::isfinite(cd) && std::isfinite(cm) && std::isfinite(conf);
        if (!ok)
            nonfinite_out++;
        output[valid_indices[k]] = MeasureResult{
            cl, cd, cm, conf, ok ? MeasureResultStatus::OK : MeasureResultStatus::SOLVE_FAILURE};
    }
    if (nonfinite_out > 0)
        impl->n_onnx_failures.fetch_add(nonfinite_out, std::memory_order_relaxed);

    impl->api->ReleaseValue(output_tensor);
    return true;
    // END AI
}

// START AI (Google Antigravity)
std::string XFoilMeasurer::additionalInfoString() {
    std::string s;
    s += "Backend: XFOIL\n";
    s += "XFOIL runs: " + std::to_string(n_runs.load(std::memory_order_relaxed)) + '\n';
    s += "Invalid input failures: " +
         std::to_string(n_invalid_inputs.load(std::memory_order_relaxed)) + '\n';
    s += "Convergence failures: " +
         std::to_string(n_convergence_failures.load(std::memory_order_relaxed)) + '\n';
    s += "Timeouts: " + std::to_string(n_timeouts.load(std::memory_order_relaxed)) + '\n';
    return s;
}

bool XFoilMeasurer::rawMeasure(absl::Span<const MeasureInput> inputs,
                               absl::Span<MeasureResult> output) {
    if (inputs.empty())
        return true;

    for (MeasureResult& res : output) {
        res = MeasureResult{0.0, 0.0, 0.0, 0.0, MeasureResultStatus::SOLVE_FAILURE};
    }

    static std::atomic<uint64_t> global_seq{0};

    // Group inputs that share the exact same airfoil, Re, and Tu into a single XFOIL sweep
    struct Group {
        size_t rep_idx;
        std::vector<size_t> indices;
    };

    auto sameAirfoil = [](const SeligAirfoil& a, const SeligAirfoil& b) -> bool {
        return a.points == b.points;
    };

    std::vector<Group> groups;
    uint64_t invalid_count = 0;

    for (size_t i = 0; i < inputs.size(); i++) {
        const MeasureInput& in = inputs[i];
        if (in.airfoil.points.size() < 3) {
            output[i].status = MeasureResultStatus::BAD_AIRFOIL;
            invalid_count++;
            continue;
        }
        if (!std::isfinite(in.alpha) || !std::isfinite(in.re) || in.re <= 0.0 ||
            !std::isfinite(in.tu)) {
            invalid_count++;
            continue;
        }

        bool coords_ok = true;
        for (const Point& p : in.airfoil.points) {
            if (!std::isfinite(p.real()) || !std::isfinite(p.imag())) {
                coords_ok = false;
                break;
            }
        }
        if (!coords_ok) {
            output[i].status = MeasureResultStatus::BAD_AIRFOIL;
            invalid_count++;
            continue;
        }

        bool added = false;
        for (Group& g : groups) {
            const MeasureInput& rep = inputs[g.rep_idx];
            if (rep.re == in.re && rep.tu == in.tu && sameAirfoil(rep.airfoil, in.airfoil)) {
                g.indices.push_back(i);
                added = true;
                break;
            }
        }
        if (!added) {
            groups.push_back(Group{i, {i}});
        }
    }

    if (invalid_count > 0)
        n_invalid_inputs.fetch_add(invalid_count, std::memory_order_relaxed);

    uint64_t conv_fail_count = 0;
    uint64_t timeout_count = 0;
    const pid_t self_pid = getpid();

    for (const Group& g : groups) {
        n_runs.fetch_add(1, std::memory_order_relaxed);

        const MeasureInput& rep = inputs[g.rep_idx];
        const uint64_t seq = global_seq.fetch_add(1, std::memory_order_relaxed);
        const std::filesystem::path run_dir =
            "/tmp/xf_" + std::to_string(self_pid) + "_" + std::to_string(seq);
        std::error_code ec;
        std::filesystem::remove_all(run_dir, ec);
        if (!std::filesystem::create_directories(run_dir, ec)) {
            conv_fail_count += g.indices.size();
            continue;
        }

        const std::filesystem::path dat_path = run_dir / "a.dat";
        const std::filesystem::path in_path = run_dir / "c.in";
        const std::filesystem::path pol_path = run_dir / "p.pol";

        // Write Selig airfoil file
        {
            std::ofstream dat_file(dat_path);
            if (!dat_file.is_open()) {
                std::filesystem::remove_all(run_dir, ec);
                conv_fail_count += g.indices.size();
                continue;
            }
            dat_file << rep.airfoil.serialize();
        }

        // Partition alphas into non-negative (ascending from 0) and negative (descending from 0)
        // so XFOIL warm-starts its boundary layer smoothly away from alpha = 0
        std::vector<double> pos_alphas;
        std::vector<double> neg_alphas;
        for (size_t idx : g.indices) {
            double a = inputs[idx].alpha;
            if (a >= 0.0)
                pos_alphas.push_back(a);
            else
                neg_alphas.push_back(a);
        }
        std::sort(pos_alphas.begin(), pos_alphas.end());
        pos_alphas.erase(std::unique(pos_alphas.begin(), pos_alphas.end()), pos_alphas.end());
        std::sort(neg_alphas.begin(), neg_alphas.end(), std::greater<double>());
        neg_alphas.erase(std::unique(neg_alphas.begin(), neg_alphas.end()), neg_alphas.end());

        double n_crit =
            (rep.tu > 0.0) ? std::clamp(-8.43 - 2.4 * std::log(rep.tu), 1.0, 14.0) : 14.0;

        // Build XFOIL command script (paths relative to run_dir)
        {
            std::ofstream cmd_file(in_path);
            if (!cmd_file.is_open()) {
                std::filesystem::remove_all(run_dir, ec);
                conv_fail_count += g.indices.size();
                continue;
            }
            cmd_file << "PLOP\n"
                     << "G F\n"
                     << "\n"
                     << "LOAD a.dat\n"
                     << "PANE\n"
                     << "OPER\n"
                     << "VISC " << std::scientific << std::setprecision(4) << rep.re << "\n"
                     << "VPAR\n"
                     << "N " << std::fixed << std::setprecision(3) << n_crit << "\n"
                     << "\n"
                     << "ITER 100\n"
                     << "PACC\n"
                     << "p.pol\n"
                     << "\n";

            cmd_file << std::fixed << std::setprecision(3);
            for (double a : pos_alphas) {
                cmd_file << "ALFA " << a << "\n";
            }
            if (!neg_alphas.empty()) {
                if (!pos_alphas.empty())
                    cmd_file << "INIT\n";
                for (double a : neg_alphas) {
                    cmd_file << "ALFA " << a << "\n";
                }
            }

            cmd_file << "PACC\n"
                     << "\n"
                     << "QUIT\n";
        }

        // Spawn XFOIL inside run_dir so any scratch files (e.g. :00.bl) stay in /tmp
        const std::string run_dir_str = run_dir.string();
        pid_t child = fork();
        if (child == 0) {
            if (chdir(run_dir_str.c_str()) != 0)
                _exit(127);
            int in_fd = open("c.in", O_RDONLY);
            int null_fd = open("/dev/null", O_WRONLY);
            if (in_fd < 0 || null_fd < 0)
                _exit(127);
            dup2(in_fd, STDIN_FILENO);
            dup2(null_fd, STDOUT_FILENO);
            dup2(null_fd, STDERR_FILENO);
            close(in_fd);
            close(null_fd);
            char* const argv[] = {const_cast<char*>("xfoil"), nullptr};
            execvp("xfoil", argv);
            _exit(127);
        }

        bool timed_out = false;
        if (child > 0) {
            const size_t n_unique = pos_alphas.size() + neg_alphas.size();
            const auto timeout =
                std::chrono::milliseconds(std::min<size_t>(15000, 3000 + 200 * n_unique));
            const auto deadline = std::chrono::steady_clock::now() + timeout;

            int wstatus = 0;
            while (true) {
                pid_t r = waitpid(child, &wstatus, WNOHANG);
                if (r == child)
                    break;
                if (r < 0)
                    break;
                if (std::chrono::steady_clock::now() >= deadline) {
                    timed_out = true;
                    kill(child, SIGKILL);
                    waitpid(child, &wstatus, 0);
                    break;
                }
                std::this_thread::sleep_for(std::chrono::milliseconds(5));
            }
        }

        if (timed_out)
            timeout_count++;

        // Parse converged polar points from pol_path
        struct PolarPoint {
            double alpha, cl, cd, cm;
        };
        std::vector<PolarPoint> parsed;

        std::ifstream pol_file(pol_path);
        if (pol_file.is_open()) {
            std::string line;
            bool in_table = false;
            while (std::getline(pol_file, line)) {
                if (!in_table) {
                    if (line.find("------") != std::string::npos)
                        in_table = true;
                    continue;
                }
                std::istringstream ls(line);
                double a = 0.0, cl = 0.0, cd = 0.0, cdp = 0.0, cm = 0.0;
                if ((ls >> a >> cl >> cd >> cdp >> cm) && std::isfinite(a) && std::isfinite(cl) &&
                    std::isfinite(cd) && std::isfinite(cm)) {
                    parsed.push_back(PolarPoint{a, cl, cd, cm});
                }
            }
        }

        std::filesystem::remove_all(run_dir, ec);

        for (size_t idx : g.indices) {
            double target_a = inputs[idx].alpha;
            bool matched = false;
            for (const PolarPoint& pp : parsed) {
                if (std::abs(pp.alpha - target_a) <= 1e-2) {
                    output[idx] = MeasureResult{pp.cl, pp.cd, pp.cm, 1.0, MeasureResultStatus::OK};
                    matched = true;
                    break;
                }
            }
            if (!matched)
                conv_fail_count++;
        }
    }

    if (conv_fail_count > 0)
        n_convergence_failures.fetch_add(conv_fail_count, std::memory_order_relaxed);
    if (timeout_count > 0)
        n_timeouts.fetch_add(timeout_count, std::memory_order_relaxed);

    return true;
}
// END AI

MeasurementExtrapolator::MeasurementExtrapolator(std::unique_ptr<Measurer>&& base_measurer)
    : base_measurer(std::move(base_measurer)) {}

// START AI (Google Antigravity)
ViternaCorriganMeasurementExtrapolator::ViternaCorriganMeasurementExtrapolator(
    std::unique_ptr<Measurer>&& base_measurer)
    : MeasurementExtrapolator(std::move(base_measurer)) {}

std::string ViternaCorriganMeasurementExtrapolator::additionalInfoString() {
    std::string s;
    s += "Extrapolator: Viterna-Corrigan\n";
    s += "Extrapolated measurements: " +
         std::to_string(n_extrapolated.load(std::memory_order_relaxed)) + '\n';
    if (base_measurer) {
        s += "--- Base measurer ---\n";
        s += base_measurer->infoString();
    }
    return s;
}

bool ViternaCorriganMeasurementExtrapolator::rawMeasure(absl::Span<const MeasureInput> inputs,
                                                        absl::Span<MeasureResult> output) {
    if (!base_measurer)
        return false;

    if (inputs.empty())
        return true;

    for (MeasureResult& res : output) {
        res = MeasureResult{0.0, 0.0, 0.0, 0.0, MeasureResultStatus::SOLVE_FAILURE};
    }

    constexpr double stall_alpha_deg = 15.0;
    constexpr double full_viterna_alpha_deg = 30.0;
    constexpr double deg_to_rad = std::numbers::pi / 180.0;

    std::vector<MeasureInput> base_inputs;
    base_inputs.reserve(inputs.size());

    std::vector<int64_t> direct_slot(inputs.size(), -1);
    std::vector<int64_t> anchor_slot(inputs.size(), -1);
    std::vector<int64_t> raw_slot(inputs.size(), -1);

    for (size_t i = 0; i < inputs.size(); i++) {
        const MeasureInput& in = inputs[i];
        if (std::isfinite(in.alpha) && std::abs(in.alpha) > stall_alpha_deg) {
            double sign = (in.alpha >= 0.0) ? 1.0 : -1.0;
            MeasureInput anchor = in;
            anchor.alpha = sign * stall_alpha_deg;

            anchor_slot[i] = static_cast<int64_t>(base_inputs.size());
            base_inputs.push_back(std::move(anchor));

            if (std::abs(in.alpha) < full_viterna_alpha_deg) {
                raw_slot[i] = static_cast<int64_t>(base_inputs.size());
                base_inputs.push_back(in);
            }
        } else {
            direct_slot[i] = static_cast<int64_t>(base_inputs.size());
            base_inputs.push_back(in);
        }
    }

    std::vector<MeasureResult> base_outputs(base_inputs.size());
    if (!base_measurer->measure(base_inputs, absl::MakeSpan(base_outputs)))
        return false;

    std::vector<MeasureResult> anchor_results(inputs.size());
    std::vector<double> anchor_alphas_deg(inputs.size(), stall_alpha_deg);
    std::vector<size_t> retry_indices;

    for (size_t i = 0; i < inputs.size(); i++) {
        if (anchor_slot[i] >= 0) {
            anchor_results[i] = base_outputs[static_cast<size_t>(anchor_slot[i])];
            if (anchor_results[i].status == MeasureResultStatus::SOLVE_FAILURE)
                retry_indices.push_back(i);
        }
    }

    // If the 15 deg anchor failed to converge (not BAD_AIRFOIL), back off to smaller stall angles
    constexpr std::array<double, 3> fallback_anchors_deg = {12.0, 9.0, 6.0};
    for (double fallback_deg : fallback_anchors_deg) {
        if (retry_indices.empty())
            break;

        std::vector<MeasureInput> retry_inputs;
        retry_inputs.reserve(retry_indices.size());
        for (size_t idx : retry_indices) {
            MeasureInput anchor = inputs[idx];
            double sign = (anchor.alpha >= 0.0) ? 1.0 : -1.0;
            anchor.alpha = sign * fallback_deg;
            retry_inputs.push_back(std::move(anchor));
        }

        std::vector<MeasureResult> retry_outputs(retry_inputs.size());
        if (!base_measurer->measure(retry_inputs, absl::MakeSpan(retry_outputs)))
            return false;

        std::vector<size_t> next_retry;
        for (size_t k = 0; k < retry_indices.size(); k++) {
            size_t idx = retry_indices[k];
            anchor_results[idx] = retry_outputs[k];
            anchor_alphas_deg[idx] = fallback_deg;
            if (retry_outputs[k].status == MeasureResultStatus::SOLVE_FAILURE)
                next_retry.push_back(idx);
        }
        retry_indices = std::move(next_retry);
    }

    const double cd_max =
        (default_aspect_ratio <= 50.0) ? (1.11 + 0.018 * default_aspect_ratio) : 2.01;

    uint64_t extrap_count = 0;

    for (size_t i = 0; i < inputs.size(); i++) {
        if (direct_slot[i] >= 0) {
            output[i] = base_outputs[static_cast<size_t>(direct_slot[i])];
            continue;
        }

        const MeasureResult& anchor = anchor_results[i];
        const MeasureResult* raw =
            (raw_slot[i] >= 0) ? &base_outputs[static_cast<size_t>(raw_slot[i])] : nullptr;

        if (anchor.status == MeasureResultStatus::BAD_AIRFOIL) {
            output[i] = anchor;
            continue;
        }

        if (anchor.status != MeasureResultStatus::OK) {
            if (raw && raw->status == MeasureResultStatus::OK)
                output[i] = *raw;
            else
                output[i] = anchor;
            continue;
        }

        const double anchor_deg = anchor_alphas_deg[i];
        const double a_s = anchor_deg * deg_to_rad;
        const double sin_as = std::sin(a_s);
        const double cos_as = std::cos(a_s);

        double alpha_deg = inputs[i].alpha;
        double sign = (alpha_deg >= 0.0) ? 1.0 : -1.0;
        double abs_alpha_deg = std::abs(alpha_deg);

        double wrapped = std::fmod(abs_alpha_deg, 360.0);
        if (wrapped > 180.0) {
            wrapped = 360.0 - wrapped;
            sign = -sign;
        }

        double cl_s = sign * anchor.cl;
        double cd_s = std::max(anchor.cd, 0.005);
        double cd_peak = std::max(cd_max, cd_s + 0.05);

        double a1 = 0.5 * cd_peak;
        double a2 = (cl_s - cd_peak * sin_as * cos_as) * (sin_as / (cos_as * cos_as));
        double b1 = cd_peak;
        double b2 = (cd_s - cd_peak * sin_as * sin_as) / cos_as;

        double a_rad = wrapped * deg_to_rad;
        double cl_vit = 0.0;
        double cd_vit = 0.0;
        double cm_vit = 0.0;

        if (wrapped <= anchor_deg) {
            double t = wrapped / anchor_deg;
            cl_vit = sign * cl_s * t;
            cd_vit = cd_s;
            cm_vit = anchor.cm * t;
        } else if (wrapped <= 90.0) {
            double sin_a = std::sin(a_rad);
            double cos_a = std::cos(a_rad);
            double cl_mag = a1 * std::sin(2.0 * a_rad) + a2 * (cos_a * cos_a) / sin_a;
            cl_vit = sign * cl_mag;
            cd_vit = std::max(b1 * sin_a * sin_a + b2 * cos_a, 0.005);

            double frac = (a_rad - a_s) / (0.5 * std::numbers::pi - a_s);
            double cn_mag = cl_mag * cos_a + cd_vit * sin_a;
            cm_vit = anchor.cm * (1.0 - frac) - 0.25 * sign * cn_mag * frac;
        } else {
            double a_back = std::numbers::pi - a_rad;
            double sin_a = std::sin(a_back);
            double cos_a = std::cos(a_back);
            cl_vit = -sign * a1 * std::sin(2.0 * a_back);
            cd_vit = std::max(cd_peak * sin_a * sin_a + 0.05 * cos_a * cos_a, 0.005);
            cm_vit = -0.25 * sign * cd_vit * sin_a;
        }

        double w_base = 0.0;
        if (raw && raw->status == MeasureResultStatus::OK &&
            abs_alpha_deg < full_viterna_alpha_deg) {
            double angle_fade = 1.0 - (abs_alpha_deg - stall_alpha_deg) /
                                          (full_viterna_alpha_deg - stall_alpha_deg);
            w_base = std::clamp(raw->conf * angle_fade, 0.0, 1.0);
        }

        double cl = (w_base > 0.0) ? (w_base * raw->cl + (1.0 - w_base) * cl_vit) : cl_vit;
        double cd = (w_base > 0.0) ? (w_base * raw->cd + (1.0 - w_base) * cd_vit) : cd_vit;
        double cm = (w_base > 0.0) ? (w_base * raw->cm + (1.0 - w_base) * cm_vit) : cm_vit;
        double conf =
            (w_base > 0.0) ? (w_base * raw->conf + (1.0 - w_base) * anchor.conf) : anchor.conf;
        bool ok =
            std::isfinite(cl) && std::isfinite(cd) && std::isfinite(cm) && std::isfinite(conf);
        if (ok)
            extrap_count++;
        output[i] = MeasureResult{
            cl, cd, cm, conf, ok ? MeasureResultStatus::OK : MeasureResultStatus::SOLVE_FAILURE};
    }

    if (extrap_count > 0)
        n_extrapolated.fetch_add(extrap_count, std::memory_order_relaxed);

    return true;
}
// END AI

} // namespace afo
