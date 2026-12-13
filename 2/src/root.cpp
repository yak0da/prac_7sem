#include "func/root.hpp"

#include <stdexcept>

double FindRoot(const TFunction& f, double x0, double step, int iterations) {
    if (iterations < 0) {
        throw std::logic_error("iterations must be non-negative");
    }
    double x = x0;
    for (int i = 0; i < iterations; ++i) {
        const double value = f(x);
        const double derivative = f.GetDeriv(x);
        x -= step * value * derivative;
    }
    return x;
}
