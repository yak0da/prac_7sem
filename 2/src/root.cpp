#include "func/root.hpp"

#include <stdexcept>

// Начинает с x0 и возвращает точку, полученную после заданного числа шагов.
double FindRoot(const TFunction& f, double x0, double step, int iterations) {
    if (iterations < 0) {
        throw std::logic_error("iterations must be non-negative");
    }
    double x = x0;
    for (int i = 0; i < iterations; ++i) {
        const double value = f(x);
        const double derivative = f.GetDeriv(x);
        // Производная f(x)^2 / 2 равна f(x) * f'(x).
        x -= step * value * derivative;
    }
    return x;
}
