# Airfoil optimizer

* Multiple backends & wrappers for measuring airfoil coefficients
* Custom Fitness function
* Genetic algorithm

## Backends

* NeuralFoil: fast and accurate
* XFOIL: slow and accurate
* Hybrid: combine the above along with existing airfoil data.

## Fitness function

Fitness functions are injected at link time into the binary using `LD_PRELOAD`.

> Note: I am pretty sure linker symbol injection is not nearly as simple on windows. WSL recommended.

## Compilation & Usage

### compile the binary `airfoil_optimizer.out`

In `4-fiban`, run:

```bash
c++ -std=c++20 -fno-exceptions -fno-rtti -Wall -Wextra -O2  *.cpp -o airfoil_optimizer.out
```

### To compile a fitness function

Compile a fitness function into a shared library with a single function defined.

Example:

```cpp
#include "fitness_function.h"

namespace afo{

double fitnessFunction(const UulAirfoil& airfoil, const Measurer& measurer) {
    double fitness = 1.0;
    return fitness;
}

} // namespace afo

```

This example can be compiled with:

```bash
c++ -std=c++20 -fno-exceptions -fno-rtti -Wall -Wextra -O2 -shared fitness_function.cpp -o fitness_funciton.so
```

### Run the optimizer

```bash

LD_PRELOAD=fitness_function.so airfoil_optimizer.out --target-fitness 100
```
