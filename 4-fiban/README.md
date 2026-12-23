# Airfoil optimizer

* Multiple backends & wrappers for measuring airfoil coefficients
* Custom Fitness function
* Genetic algorithm

## Backends

* NeuralFoil: fast and accurate
* XFOIL: slow and accurate
* optionally,  CFD: extremely slow and more accurate

## Fitness function

Fitness functions are injected at link time into the binary using `LD_PRELOAD`.
