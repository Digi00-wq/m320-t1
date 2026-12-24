#pragma once

#include "measurer.hpp"
#include <iostream>

namespace afo {

[[noreturn]] double fitnessFunction(const UulAirfoil& airfoil, const Measurer& measurer) {
    (void)airfoil;
    (void)measurer;
    std::cout << "Error: The fitness function was not overriden!" << std::endl;
    exit(1);
}

} // namespace afo
