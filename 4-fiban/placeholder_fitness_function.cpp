#include "measurer.hpp"
#include <iostream>

namespace afo {

double fitnessFunction(const UulAirfoil& airfoil, Measurer& measurer) {
    (void)airfoil;
    (void)measurer;
    // std::cout << "Error: The fitness function was not overriden!" << std::endl;
    return 0.;
    exit(1);
}

} // namespace afo
