#pragma once

#include "func/function.hpp"

// Возвращает приближение к корню f(x) = 0 градиентным спуском для f(x)^2 / 2.
// Из начальной точки x0 выполняет iterations шагов с коэффициентом step.
// Дополнительной проверки сходимости нет.
double FindRoot(const TFunction& f, double x0, double step, int iterations);
