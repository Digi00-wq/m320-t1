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

UulAirfoil::UulAirfoil(const std::string& serialized) {
    std::copy(serialized.data(), serialized.data() + n_points * sizeof(double),
              reinterpret_cast<char*>(upper.data()));
    std::copy(serialized.data() + n_points * sizeof(double),
              serialized.data() + 2 * n_points * sizeof(double),
              reinterpret_cast<char*>(lower.data()));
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

void UulAirfoil::canonicalize() {}

std::string UulAirfoil::serialize() const {
    std::string out;

    out += std::string_view(reinterpret_cast<const char*>(upper.data()), n_points * sizeof(double));
    out += std::string_view(reinterpret_cast<const char*>(lower.data()), n_points * sizeof(double));

    return out;
}

SeligAirfoil UulAirfoil::toSeligAirfoil() const {
    // START AI (Google Antigravity)
    SeligAirfoil out("");
    out.points.reserve(2 * n_points - 1);

    // Upper surface: trailing edge (x = 1) -> leading edge (x = 0)
    for (uint64_t i = 0; i < n_points; i++) {
        double theta = std::numbers::pi * static_cast<double>(i) / (n_points - 1);
        double x = std::clamp(0.5 * (1.0 + std::cos(theta)), 0.0, 1.0);
        double idx = (1.0 - x) * static_cast<double>(n_points - 1);
        out.points.push_back(*interpolateUpperToLower(idx));
    }

    // Lower surface: leading edge (x = 0) -> trailing edge (x = 1), skipping duplicate LE
    for (uint64_t i = 1; i < n_points; i++) {
        double theta = std::numbers::pi * static_cast<double>(i) / (n_points - 1);
        double x = std::clamp(0.5 * (1.0 - std::cos(theta)), 0.0, 1.0);
        double idx = static_cast<double>(n_points) + x * static_cast<double>(n_points - 1);
        out.points.push_back(*interpolateUpperToLower(idx));
    }

    return out;
    // END AI
}

SeligAirfoil::SeligAirfoil(const std::string& serialized) {
    // START AI (Google Antigravity)
    std::istringstream stream(serialized);
    std::string line;

    while (std::getline(stream, line)) {
        std::istringstream line_stream(line);
        double x = 0.0;
        double y = 0.0;
        std::string extra;

        if ((line_stream >> x >> y) && !(line_stream >> extra)) {
            points.emplace_back(x, y);
        }
    }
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

UulAirfoil SeligAirfoil::toUulAirfoil() const {
    // START AI (Google Antigravity)
    UulAirfoil out(std::string(2 * UulAirfoil::n_points * sizeof(double), '\0'));
    out.upper.fill(0.0);
    out.lower.fill(0.0);

    if (points.size() < 2)
        return out;

    size_t le_idx = 0;
    for (size_t i = 1; i < points.size(); i++) {
        if (points[i].real() < points[le_idx].real())
            le_idx = i;
    }

    std::vector<Point> upper_pts(points.begin(), points.begin() + le_idx + 1);
    std::reverse(upper_pts.begin(), upper_pts.end());
    std::vector<Point> lower_pts(points.begin() + le_idx, points.end());

    auto sampleY = [](const std::vector<Point>& surface, double x) -> double {
        if (surface.empty())
            return 0.0;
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

    for (uint64_t i = 0; i < UulAirfoil::n_points; i++) {
        double x = static_cast<double>(i) / (UulAirfoil::n_points - 1);
        out.upper[i] = sampleY(upper_pts, x);
        out.lower[i] = sampleY(lower_pts, x);
    }

    return out;
    // END AI
}

} // namespace afo
