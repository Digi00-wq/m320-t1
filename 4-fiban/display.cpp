#include "display.hpp"
#include "airfoil.hpp"
#include <algorithm>
#include <cfloat>
#include <iostream>

namespace afo {

std::string airfoilAsciiString(UulAirfoil airfoil) {
    double min = DBL_MAX;
    for (double p : airfoil.lower) {
        min = std::min(min, p);
    }

    double max = -DBL_MAX;
    for (double p : airfoil.upper) {
        max = std::max(max, p);
    }

    std::cout << min << ' ' << max << std::endl;

    std::string s;

    double step = 1. / UulAirfoil::n_points;

    double start = std::trunc(max * UulAirfoil::n_points) / UulAirfoil::n_points + 2 * step;
    // Subtract tiny amount to account for floating point error.
    double end = std::trunc(min * UulAirfoil::n_points) / UulAirfoil::n_points - 2 * step - 1e-6;

    // Monospace terminals have double the height of characters than width, so we step double
    for (double y = start; y >= end; y -= 2. * step) {
        for (size_t i = 0; i < UulAirfoil::n_points; i++) {
            bool inside = y > airfoil.lower[i] && y < airfoil.upper[i];

            double dist_upper = y - airfoil.upper[i];
            double dist_lower = y - airfoil.lower[i];

            char c;

            if (std::abs(dist_upper) < 0.5 * step) {
                if (dist_upper > 0)
                    c = ',';
                else
                    c = 'z';
            } else if (std::abs(dist_lower) < 0.5 * step) {
                if (dist_lower > 0) {
                    c = '"';
                } else
                    c = '`';
            } else {
                if (inside)
                    c = '#';
                else
                    c = '-';
            }

            s += c;
        }
        s += '\n';
        std::cout << y << std::endl;
    }

    return s;
}

} // namespace afo
