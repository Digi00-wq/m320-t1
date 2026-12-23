#include "airfoil.hpp"
#include <optional>

struct MeasureResult {
    double cl, cd, cm, conf;
};

class Measurer {
    virtual std::optional<MeasureResult> measure(const Airfoil& airfoil, double alpha, double re,
                                                 double tu) = 0;

    virtual ~Measurer() = 0;
};
