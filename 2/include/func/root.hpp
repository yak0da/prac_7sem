#pragma once

#include "func/function.hpp"

// Ищет корень f(x) = 0 градиентным спуском для f(x)^2 / 2:
// x := x - step * f(x) * f'(x). Сходимость не проверяется.
double FindRoot(const TFunction& f, double x0, double step, int iterations);
