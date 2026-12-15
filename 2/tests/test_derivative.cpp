#include "func/factory.hpp"

#include <cmath>

#include <gmock/gmock.h>
#include <gtest/gtest.h>

using ::testing::DoubleEq;
using ::testing::DoubleNear;

namespace {

// Создаёт функцию без параметра и возвращает её объект для проверки производной.
TFunction Make(const char* type) {
    return *FuncFactory().Create(type);
}

// Создаёт функцию с числовым параметром.
TFunction Make(const char* type, double param) {
    return *FuncFactory().Create(type, param);
}

}  // namespace

// Сверяем производные основных функций с известными значениями.
TEST(Derivative, BasicFunctions) {
    EXPECT_THAT(Make("ident").GetDeriv(-7.5), DoubleEq(1.0));
    EXPECT_THAT(Make("const", 4.0).GetDeriv(12.0), DoubleEq(0.0));
    EXPECT_THAT(Make("power", 2.0).GetDeriv(3.0), DoubleEq(6.0));
    EXPECT_THAT(Make("power", 3.0).GetDeriv(2.0), DoubleEq(12.0));
    EXPECT_THAT(Make("exp").GetDeriv(0.0), DoubleEq(1.0));

    const auto poly = *FuncFactory().Create("polynomial", {7, 0, 3, 15});
    EXPECT_THAT(poly.GetDeriv(1.0), DoubleEq(51.0));
    EXPECT_THAT(poly.GetDeriv(0.0), DoubleEq(0.0));
    EXPECT_THAT((*FuncFactory().Create("polynomial", {5.0})).GetDeriv(3.0), DoubleEq(0.0));
}

// Проверяем правила суммы, разности, произведения и частного на выражениях.
TEST(Derivative, ArithmeticRules) {
    FuncFactory factory;
    const auto f = *factory.Create("power", 2);
    const auto g = *factory.Create("polynomial", {7, 0, 3, 15});
    const auto p = f + g;

    EXPECT_THAT(p.GetDeriv(1.0), DoubleEq(53.0));
    EXPECT_THAT(p.GetDeriv(3.0), DoubleEq(429.0));
    EXPECT_THAT((f - g).GetDeriv(3.0), DoubleEq(6.0 - 423.0));
    EXPECT_THAT((f - f).GetDeriv(5.0), DoubleEq(0.0));
    EXPECT_THAT((f - f)(5.0), DoubleEq(0.0));

    const auto square = *factory.Create("power", 2);
    const auto cube = *factory.Create("power", 3);
    EXPECT_THAT((square * cube)(2.0), DoubleEq(32.0));
    EXPECT_THAT((square * cube).GetDeriv(2.0), DoubleEq(80.0));

    const auto scaled = (f + *factory.Create("exp")) * *factory.Create("const", 2.0);
    EXPECT_THAT(scaled(0.0), DoubleEq(2.0));
    EXPECT_THAT(scaled.GetDeriv(0.0), DoubleEq(2.0));

    const auto quotient = *factory.Create("const", 1.0) / *factory.Create("ident");
    EXPECT_THAT(quotient.GetDeriv(2.0), DoubleEq(-0.25));

    const auto ratio = f / *factory.Create("ident");
    EXPECT_THAT(ratio(4.0), DoubleEq(4.0));
    EXPECT_THAT(ratio.GetDeriv(4.0), DoubleEq(1.0));
}

// Сравниваем аналитическую производную с приближением по соседним точкам.
TEST(Derivative, AgreesWithCentralDifference) {
    FuncFactory factory;
    const auto f = (*factory.Create("power", 2) + *factory.Create("exp")) /
                   (*factory.Create("ident") + *factory.Create("const", 2.0));
    const double x = 1.25;
    const double h = 1e-6;
    const double numeric = (f(x + h) - f(x - h)) / (2.0 * h);
    EXPECT_THAT(f.GetDeriv(x), DoubleNear(numeric, 1e-6));
    EXPECT_THAT(std::abs(f.GetDeriv(x)), ::testing::Gt(0.0));
}

// Проверяем частное на очень малых и больших числах, где квадрат знаменателя ненадёжен.
TEST(Derivative, QuotientUsesRepresentableScale) {
    FuncFactory factory;
    const auto x = factory.Create("ident");
    const auto small = factory.Create("const", 1e-200);
    const auto large = factory.Create("const", 1e200);
    EXPECT_THAT((*x / *small).GetDeriv(0.0), DoubleEq(1e200));
    EXPECT_THAT((*x / *large).GetDeriv(0.0), DoubleEq(1e-200));

    const auto numerator = factory.Create("const", 1e200);
    const auto denominator = factory.Create("polynomial", {1e-110, 1e-300});
    EXPECT_THAT((*numerator / *denominator).GetDeriv(0.0) / -1e120, DoubleNear(1.0, 1e-12));
}
