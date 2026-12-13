#include "func/library.hpp"

#include <iostream>
#include <stdexcept>

int main() {
    FuncFactory factory;
    const auto square = factory.Create("power", 2);
    const auto polynomial = factory.Create("polynomial", {7, 0, 3, 15});
    const auto sum = *square + *polynomial;

    std::cout << square->ToString() << " at x = 10: " << (*square)(10.0) << '\n';
    std::cout << polynomial->ToString() << " at x = 10: " << (*polynomial)(10.0) << '\n';
    std::cout << "square'(3) = " << square->GetDeriv(3.0) << '\n';
    std::cout << "sum'(1) = " << sum.GetDeriv(1.0) << '\n';

    try {
        (void)(*square + "abc");
    } catch (const std::logic_error& error) {
        std::cout << "logic_error: " << error.what() << '\n';
    }

    const auto two = factory.Create("const", 2);
    const auto equation = *square - *two;
    const double root = FindRoot(equation, 2.0, 0.1, 100);
    std::cout << "Positive root of x^2 - 2: " << root << '\n';

    PlotSvg(*square, -2.0, 2.0, 400, "power.svg");
    PlotSvg(equation, -2.0, 2.0, 400, "equation.svg");
    std::cout << "Saved power.svg and equation.svg\n";
}
