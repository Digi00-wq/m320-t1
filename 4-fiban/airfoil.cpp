#include "airfoil.hpp"
#include <algorithm>
#include <cmath>
#include <iomanip>
#include <numbers>
#include <sstream>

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

std::optional<UulAirfoil> UulAirfoil::deserialize(absl::string_view serialized) {
    if (serialized.length() != 2 * n_points * sizeof(double))
        return std::nullopt;

    UulAirfoil out;
    std::copy(serialized.data(), serialized.data() + n_points * sizeof(double),
              reinterpret_cast<char*>(out.upper.data()));
    std::copy(serialized.data() + n_points * sizeof(double),
              serialized.data() + 2 * n_points * sizeof(double),
              reinterpret_cast<char*>(out.lower.data()));

    if (!out.isValid())
        return std::nullopt;
    return out;
}

const double* UulAirfoil::upperToLowerIdxPtr(uint64_t upper_to_lower_idx) const {
    if (upper_to_lower_idx < n_points)
        return &upper[n_points - upper_to_lower_idx - 1];

    if (upper_to_lower_idx < 2 * n_points)
        return &lower[upper_to_lower_idx - n_points];

    return nullptr;
}

std::optional<Point> UulAirfoil::interpolateUpperToLower(double idx) const {
    // START AI (Google Antigravity)
    constexpr int64_t n = static_cast<int64_t>(n_points);
    constexpr int64_t max_idx = 2 * n - 1;

    if (std::isnan(idx) || idx < 0.0 || idx > static_cast<double>(max_idx))
        return std::nullopt;

    auto pointAt = [this](int64_t k) -> Point {
        double x = (k < n) ? static_cast<double>(n - 1 - k) / (n - 1)
                           : static_cast<double>(k - n) / (n - 1);
        double y = *upperToLowerIdxPtr(static_cast<uint64_t>(k));
        return Point(x, y);
    };

    int64_t i = static_cast<int64_t>(std::floor(idx));
    if (i == max_idx)
        return pointAt(max_idx);

    double t = idx - static_cast<double>(i);
    double t2 = t * t;
    double t3 = t2 * t;

    Point p1 = pointAt(i);
    Point p2 = pointAt(i + 1);
    Point p0 = (i > 0) ? pointAt(i - 1) : (2.0 * p1 - p2);
    Point p3 = (i + 2 <= max_idx) ? pointAt(i + 2) : (2.0 * p2 - p1);

    return 0.5 * ((2.0 * p1) + (-p0 + p2) * t + (2.0 * p0 - 5.0 * p1 + 4.0 * p2 - p3) * t2 +
                  (-p0 + 3.0 * p1 - 3.0 * p2 + p3) * t3);
    // END AI
}

bool UulAirfoil::canonicalize() {
    // START AI (Google Antigravity)
    for (uint64_t i = 0; i < n_points; i++) {
        if (!std::isfinite(upper[i]) || !std::isfinite(lower[i]))
            return false;
    }

    double le_y = 0.5 * (upper[0] + lower[0]);
    double te_y = 0.5 * (upper[n_points - 1] + lower[n_points - 1]);

    if (le_y == 0.0 && te_y == 0.0)
        return true;

    Point le(0.0, le_y);
    Point te(1.0, te_y);
    Point chord = te - le;

    // Rotate and scale every point so le -> (0, 0) and te -> (1, 0)
    std::array<Point, n_points> rot_upper;
    std::array<Point, n_points> rot_lower;
    for (uint64_t i = 0; i < n_points; i++) {
        double x = static_cast<double>(i) / (n_points - 1);
        rot_upper[i] = (Point(x, upper[i]) - le) / chord;
        rot_lower[i] = (Point(x, lower[i]) - le) / chord;
    }

    // Fail if either rotated surface folds back in x (cannot be represented as y(x))
    for (size_t i = 0; i + 1 < n_points; i++) {
        if (rot_upper[i + 1].real() <= rot_upper[i].real() ||
            rot_lower[i + 1].real() <= rot_lower[i].real())
            return false;
    }

    auto sampleY = [](const std::array<Point, n_points>& surface,
                      double x) -> std::optional<double> {
        if (x < surface.front().real() || x > surface.back().real())
            return std::nullopt;

        for (size_t i = 0; i + 1 < n_points; i++) {
            double x0 = surface[i].real();
            double x1 = surface[i + 1].real();
            if (x0 <= x && x <= x1) {
                double t = (x - x0) / (x1 - x0);
                return surface[i].imag() + t * (surface[i + 1].imag() - surface[i].imag());
            }
        }

        return std::nullopt;
    };

    std::array<double, n_points> new_upper;
    std::array<double, n_points> new_lower;

    // Pin endpoints to the exact transformed LE/TE y-values so their averages are 0
    double d_le = 0.5 * (upper[0] - lower[0]);
    double d_te = 0.5 * (upper[n_points - 1] - lower[n_points - 1]);
    double le_half = (Point(0.0, d_le) / chord).imag();
    double te_half = (Point(0.0, d_te) / chord).imag();

    new_upper[0] = le_half;
    new_lower[0] = -le_half;
    new_upper[n_points - 1] = te_half;
    new_lower[n_points - 1] = -te_half;

    for (uint64_t i = 1; i + 1 < n_points; i++) {
        double x = static_cast<double>(i) / (n_points - 1);
        auto u = sampleY(rot_upper, x);
        auto l = sampleY(rot_lower, x);
        if (!u || !l)
            return false;
        new_upper[i] = *u;
        new_lower[i] = *l;
    }

    upper = new_upper;
    lower = new_lower;
    return true;
    // END AI
}

bool UulAirfoil::isValid() const {
    for (size_t i = 0; i < n_points; i++) {
        double u = upper[i], l = lower[i];
        if (std::isnan(u) || std::isnan(l) || l > u)
            return false;
    }
    return true;
}

std::string UulAirfoil::serialize() const {
    std::string out;

    out += std::string_view(reinterpret_cast<const char*>(upper.data()), n_points * sizeof(double));
    out += std::string_view(reinterpret_cast<const char*>(lower.data()), n_points * sizeof(double));

    return out;
}

std::optional<SeligAirfoil> UulAirfoil::toSeligAirfoil() const {
    // START AI (Google Antigravity)
    if (!isValid())
        return std::nullopt;

    for (uint64_t i = 0; i < n_points; i++) {
        if (!std::isfinite(upper[i]) || !std::isfinite(lower[i]))
            return std::nullopt;
    }

    SeligAirfoil out;
    out.points.reserve(2 * n_points - 1);

    // Upper surface: trailing edge (x = 1) -> leading edge (x = 0)
    for (uint64_t i = 0; i < n_points; i++) {
        double theta = std::numbers::pi * static_cast<double>(i) / (n_points - 1);
        double x = std::clamp(0.5 * (1.0 + std::cos(theta)), 0.0, 1.0);
        double idx = (1.0 - x) * static_cast<double>(n_points - 1);
        std::optional<Point> pt = interpolateUpperToLower(idx);
        if (!pt || !std::isfinite(pt->real()) || !std::isfinite(pt->imag()))
            return std::nullopt;
        out.points.push_back(*pt);
    }

    // Lower surface: leading edge (x = 0) -> trailing edge (x = 1), skipping duplicate LE
    for (uint64_t i = 1; i < n_points; i++) {
        double theta = std::numbers::pi * static_cast<double>(i) / (n_points - 1);
        double x = std::clamp(0.5 * (1.0 - std::cos(theta)), 0.0, 1.0);
        double idx = static_cast<double>(n_points) + x * static_cast<double>(n_points - 1);
        std::optional<Point> pt = interpolateUpperToLower(idx);
        if (!pt || !std::isfinite(pt->real()) || !std::isfinite(pt->imag()))
            return std::nullopt;
        out.points.push_back(*pt);
    }

    return out;
    // END AI
}

std::optional<SeligAirfoil> SeligAirfoil::deserialize(absl::string_view serialized) {
    // START AI (Google Antigravity)
    if (serialized.empty())
        return std::nullopt;

    SeligAirfoil out;
    std::istringstream stream{std::string(serialized)};
    std::string line;
    bool seen_first_line = false;

    while (std::getline(stream, line)) {
        if (line.find_first_not_of(" \t\r\n") == std::string::npos)
            continue;

        std::istringstream line_stream(line);
        double x = 0.0;
        double y = 0.0;
        std::string extra;

        if ((line_stream >> x >> y) && !(line_stream >> extra) && std::isfinite(x) &&
            std::isfinite(y)) {
            out.points.emplace_back(x, y);
            seen_first_line = true;
        } else if (!seen_first_line) {
            // First non-empty line is the Selig airfoil name/header
            seen_first_line = true;
        } else {
            return std::nullopt;
        }
    }

    if (out.points.size() < 3)
        return std::nullopt;

    size_t le_idx = 0;
    double x_min = out.points[0].real();
    double x_max = out.points[0].real();
    for (size_t i = 1; i < out.points.size(); i++) {
        double x = out.points[i].real();
        if (x < x_min) {
            x_min = x;
            le_idx = i;
        }
        if (x > x_max)
            x_max = x;
    }

    // Must start and end near the trailing edge with a leading edge in between
    double x_span = x_max - x_min;
    if (x_span <= 0.0 || le_idx == 0 || le_idx + 1 >= out.points.size())
        return std::nullopt;
    if (out.points.front().real() <= x_min || out.points.back().real() <= x_min)
        return std::nullopt;
    if (std::abs(out.points.front().real() - out.points.back().real()) > 0.1 * x_span)
        return std::nullopt;

    return out;
    // END AI
}

std::optional<UulAirfoil> SeligAirfoil::toUulAirfoil() const {
    // START AI (Google Antigravity)
    if (points.size() < 3)
        return std::nullopt;

    for (const Point& p : points) {
        if (!std::isfinite(p.real()) || !std::isfinite(p.imag()))
            return std::nullopt;
    }

    size_t le_idx = 0;
    for (size_t i = 1; i < points.size(); i++) {
        if (points[i].real() < points[le_idx].real())
            le_idx = i;
    }

    if (le_idx == 0 || le_idx + 1 >= points.size())
        return std::nullopt;

    // Require chord normalized near [0, 1]
    double x_le = points[le_idx].real();
    double x_te_upper = points.front().real();
    double x_te_lower = points.back().real();
    if (x_le < -0.05 || x_le > 0.05 || x_te_upper < 0.95 || x_te_upper > 1.05 ||
        x_te_lower < 0.95 || x_te_lower > 1.05)
        return std::nullopt;

    // Require monotonic x along upper (TE -> LE) and lower (LE -> TE) surfaces
    for (size_t i = 0; i < le_idx; i++) {
        if (points[i + 1].real() > points[i].real())
            return std::nullopt;
    }
    for (size_t i = le_idx; i + 1 < points.size(); i++) {
        if (points[i + 1].real() < points[i].real())
            return std::nullopt;
    }

    std::vector<Point> upper_pts(points.begin(), points.begin() + le_idx + 1);
    std::reverse(upper_pts.begin(), upper_pts.end());
    std::vector<Point> lower_pts(points.begin() + le_idx, points.end());

    auto sampleY = [](const std::vector<Point>& surface, double x) -> double {
        if (x <= surface.front().real())
            return surface.front().imag();
        if (x >= surface.back().real())
            return surface.back().imag();

        for (size_t i = 0; i + 1 < surface.size(); i++) {
            double x0 = surface[i].real();
            double x1 = surface[i + 1].real();
            if (x0 <= x && x <= x1) {
                if (x1 == x0)
                    return surface[i].imag();
                double t = (x - x0) / (x1 - x0);
                return surface[i].imag() + t * (surface[i + 1].imag() - surface[i].imag());
            }
        }

        return surface.back().imag();
    };

    UulAirfoil out;
    for (uint64_t i = 0; i < UulAirfoil::n_points; i++) {
        double x = static_cast<double>(i) / (UulAirfoil::n_points - 1);
        out.upper[i] = sampleY(upper_pts, x);
        out.lower[i] = sampleY(lower_pts, x);
    }

    if (!out.isValid())
        return std::nullopt;

    return out;
    // END AI
}

std::string SeligAirfoil::serialize() const {
    // START AI (Google Antigravity)
    std::ostringstream out;
    out << "Airfoil\n";
    out << std::fixed << std::setprecision(6);

    for (const Point& p : points) {
        out << p.real() << ' ' << p.imag() << '\n';
    }

    return out.str();
    // END AI
}

} // namespace afo
