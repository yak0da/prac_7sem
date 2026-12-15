#include "func/library.hpp"

#include <iostream>
#include <stdexcept>

// Показывает создание функций, вычисления, поиск корня и запись графиков.
int main() {
    FuncFactory factory;
    const auto square = factory.Create("power", 2);
    const auto polynomial = factory.Create("polynomial", {7, 0, 3, 15});
    const auto sum = *square + *polynomial;

    std::cout << square->ToString() << " at x = 10: " << (*square)(10.0) << '\n';
    std::cout << polynomial->ToString() << " at x = 10: " << (*polynomial)(10.0) << '\n';
    std::cout << "square'(3) = " << square->GetDeriv(3.0) << '\n';
    std::cout << "sum'(1) = " << sum.GetDeriv(1.0) << '\n';

    // Намеренно передаём строку в оператор, чтобы показать сообщение об ошибке.
    try {
        (void)(*square + "abc");
    } catch (const std::logic_error& error) {
        std::cout << "logic_error: " << error.what() << '\n';
    }

    // Составляем x^2 - 2 и ищем корень с начальной точки x = 2.
    const auto two = factory.Create("const", 2);
    const auto equation = *square - *two;
    const double root = FindRoot(equation, 2.0, 0.1, 100);
    std::cout << "Positive root of x^2 - 2: " << root << '\n';

    // Относительные пути сохраняют оба графика в текущую рабочую папку.
    PlotSvg(*square, -2.0, 2.0, 400, "power.svg");
    PlotSvg(equation, -2.0, 2.0, 400, "equation.svg");
    std::cout << "Saved power.svg and equation.svg\n";
}
