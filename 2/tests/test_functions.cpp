#include "func/factory.hpp"
#include "func/function.hpp"

#include <cmath>
#include <limits>
#include <string>
#include <vector>

#include <gmock/gmock.h>
#include <gtest/gtest.h>

using ::testing::DoubleEq;
using ::testing::DoubleNear;
using ::testing::HasSubstr;
using ::testing::Return;
using ::testing::StrictMock;
using ::testing::ThrowsMessage;

namespace {

// Интерфейс для наблюдения за вызовами значения и производной в тесте.
class EvalOracle {
public:
    virtual ~EvalOracle() = default;
    virtual double Value(double x) = 0;
    virtual double Deriv(double x) = 0;
};

// Через GoogleMock задаёт ответы и проверяет, с какими аргументами его вызывают.
class MockEval : public EvalOracle {
public:
    MOCK_METHOD(double, Value, (double), (override));
    MOCK_METHOD(double, Deriv, (double), (override));
};

}  // namespace

// Проверяем значения, производные и строки для всех встроенных видов функций.
TEST(Functions, BasicValuesAndStrings) {
    FuncFactory factory;
    const auto ident = factory.Create("ident");
    const auto constant = factory.Create("const", -2.5);
    const auto power = factory.Create("power", 2);
    const auto exp = factory.Create("exp");
    const auto poly = factory.Create("polynomial", {7, 0, 3, 15});

    EXPECT_THAT(ident->ToString(), "x");
    EXPECT_THAT((*ident)(-4.0), DoubleEq(-4.0));
    EXPECT_THAT(ident->GetDeriv(9.0), DoubleEq(1.0));

    EXPECT_THAT(constant->ToString(), "-2.5");
    EXPECT_THAT((*constant)(100.0), DoubleEq(-2.5));
    EXPECT_THAT(constant->GetDeriv(-3.0), DoubleEq(0.0));

    EXPECT_THAT(power->ToString(), "x^(2)");
    EXPECT_THAT((*power)(10.0), DoubleEq(100.0));
    EXPECT_THAT(power->GetDeriv(3.0), DoubleEq(6.0));

    EXPECT_THAT(exp->ToString(), "e^x");
    EXPECT_THAT((*exp)(0.0), DoubleEq(1.0));
    EXPECT_THAT(exp->GetDeriv(1.0), DoubleNear(std::exp(1.0), 1e-12));

    EXPECT_THAT(poly->ToString(), "7 + 3*x^2 + 15*x^3");
    EXPECT_THAT((*poly)(10.0), DoubleEq(15307.0));
    EXPECT_THAT(poly->GetDeriv(10.0), DoubleEq(4560.0));
}

// Проверяем знаки, нулевые слагаемые и оформление коэффициента 1 в полиноме.
TEST(Functions, PolynomialShapes) {
    FuncFactory factory;
    EXPECT_THAT(factory.Create("polynomial", {0.0, 1.0, 1.0})->ToString(), "x + x^2");
    EXPECT_THAT(factory.Create("polynomial", {0, -1})->ToString(), "-x");
    EXPECT_THAT(factory.Create("polynomial", {1, 0, -1})->ToString(), "1 - x^2");
    EXPECT_THAT(factory.Create("polynomial", {0, 0, 0})->ToString(), "0");
    EXPECT_THAT((*factory.Create("polynomial", {0, 0, 0}))(5.0), DoubleEq(0.0));
    EXPECT_THAT(factory.Create("polynomial", std::vector<double>{1.5, -2.0, 0.0, 0.25})->ToString(),
                "1.5 - 2*x + 0.25*x^3");
}

// Проверяем целую, отрицательную, нулевую и дробную степени.
TEST(Functions, IntegerAndFractionalPowers) {
    FuncFactory factory;
    const auto cube = factory.Create("power", 3);
    EXPECT_THAT((*cube)(-2.0), DoubleEq(-8.0));
    EXPECT_THAT(cube->GetDeriv(2.0), DoubleEq(12.0));

    const auto inverse = factory.Create("power", -1);
    EXPECT_THAT(inverse->ToString(), "x^(-1)");
    EXPECT_THAT((*inverse)(2.0), DoubleEq(0.5));
    EXPECT_THAT(inverse->GetDeriv(2.0), DoubleEq(-0.25));

    const auto zero = factory.Create("power", 0);
    EXPECT_THAT((*zero)(0.0), DoubleEq(1.0));
    EXPECT_THAT(zero->GetDeriv(4.0), DoubleEq(0.0));

    const auto sqrt = factory.Create("power", 0.5);
    EXPECT_THAT((*sqrt)(9.0), DoubleNear(3.0, 1e-12));
    EXPECT_THAT(sqrt->GetDeriv(9.0), DoubleNear(1.0 / 6.0, 1e-12));
}

// Проверяем, что мелкие ненулевые числа сохраняются в строке и в производной.
TEST(Functions, PreservesSmallNumbersInStringsAndExponents) {
    FuncFactory factory;
    EXPECT_THAT(factory.Create("const", 1e-10)->ToString(), "1e-10");
    EXPECT_THAT(factory.Create("polynomial", {0.0, -1e-10})->ToString(), "-1e-10*x");

    const auto smallPower = factory.Create("power", 1e-11);
    EXPECT_THAT(smallPower->ToString(), "x^(1e-11)");
    EXPECT_THAT(smallPower->GetDeriv(1.0), DoubleEq(1e-11));
}

// Повторяем клиентский пример из задания и сверяем его результаты.
TEST(Functions, ClientScenarioFromAssignment) {
    FuncFactory funcFactory;
    std::vector<TFunctionPtr> cont;
    auto f = funcFactory.Create("power", 2);
    cont.push_back(f);
    auto g = funcFactory.Create("polynomial", {7, 0, 3, 15});
    cont.push_back(g);

    EXPECT_THAT((*cont[0])(10.0), DoubleEq(100.0));
    EXPECT_THAT((*cont[1])(10.0), DoubleEq(15307.0));
    EXPECT_THAT(cont[0]->ToString(), "x^(2)");
    EXPECT_THAT(cont[1]->ToString(), "7 + 3*x^2 + 15*x^3");

    auto p = *f + *g;
    EXPECT_THAT(p.GetDeriv(1.0), DoubleEq(53.0));
    EXPECT_THAT(p.GetDeriv(3.0), DoubleEq(429.0));
    EXPECT_THAT(f->GetDeriv(3.0), DoubleEq(6.0));
}

// Проверяем исключения для неизвестных имён и неподходящих параметров.
TEST(Functions, RejectsUnknownTypeAndBadParameters) {
    FuncFactory factory;
    EXPECT_THAT([&] { factory.Create("no-such"); },
                ThrowsMessage<std::logic_error>(HasSubstr("unknown function type")));
    EXPECT_THAT([&] { factory.Create("ident", 1); },
                ThrowsMessage<std::logic_error>(HasSubstr("ident")));
    EXPECT_THAT([&] { factory.Create("exp", 1.0); },
                ThrowsMessage<std::logic_error>(HasSubstr("exp")));
    EXPECT_THAT([&] { factory.Create("const"); },
                ThrowsMessage<std::logic_error>(HasSubstr("const")));
    EXPECT_THAT([&] { factory.Create("const", "abc"); },
                ThrowsMessage<std::logic_error>(HasSubstr("const")));
    EXPECT_THAT([&] { factory.Create("const", std::numeric_limits<double>::infinity()); },
                ThrowsMessage<std::logic_error>(HasSubstr("const")));
    EXPECT_THAT([&] { factory.Create("power"); },
                ThrowsMessage<std::logic_error>(HasSubstr("power")));
    EXPECT_THAT([&] { factory.Create("polynomial"); },
                ThrowsMessage<std::logic_error>(HasSubstr("polynomial")));
    EXPECT_THAT([&] { factory.Create("polynomial", std::vector<double>{}); },
                ThrowsMessage<std::logic_error>(HasSubstr("polynomial")));
    EXPECT_THAT([&] { factory.Create("polynomial", std::vector<double>{1.0, std::numeric_limits<double>::quiet_NaN()}); },
                ThrowsMessage<std::logic_error>(HasSubstr("polynomial")));
}

// Регистрируем sin в тесте и используем его в выражении с ident.
TEST(Functions, NewFunctionIsRegisteredInOnePlace) {
    FuncFactory factory;
    EXPECT_THAT([&] { factory.Create("sin"); },
                ThrowsMessage<std::logic_error>(HasSubstr("sin")));

    factory.Register("sin", [](const std::any& param) {
        if (param.has_value()) {
            throw std::logic_error("invalid parameter for type \"sin\"");
        }
        return std::make_shared<TFunction>(
            [](double x) { return std::sin(x); },
            [](double x) { return std::cos(x); },
            "sin(x)");
    });

    const auto sine = factory.Create("sin");
    const auto sum = *sine + *factory.Create("ident");
    EXPECT_THAT(sine->ToString(), "sin(x)");
    EXPECT_THAT(sum(0.0), DoubleNear(0.0, 1e-12));
    EXPECT_THAT(sum.GetDeriv(0.0), DoubleNear(2.0, 1e-12));
    EXPECT_THAT((*factory.Create("power", 2))(3.0), DoubleEq(9.0));
}

// Проверяем, что выражение вызывает оба функтора функции, созданной через реестр.
TEST(Functions, RegisteredCreatorIsInvokedThroughFunctors) {
    auto mock = std::make_shared<StrictMock<MockEval>>();
    FuncFactory factory;
    factory.Register("probe", [mock](const std::any& param) {
        if (param.has_value()) {
            throw std::logic_error("invalid parameter for type \"probe\"");
        }
        return std::make_shared<TFunction>(
            [mock](double x) { return mock->Value(x); },
            [mock](double x) { return mock->Deriv(x); },
            "probe");
    });

    EXPECT_CALL(*mock, Value(2.0)).WillOnce(Return(5.0));
    EXPECT_CALL(*mock, Deriv(2.0)).WillOnce(Return(-1.0));

    const auto probe = factory.Create("probe");
    const auto sum = *probe + *factory.Create("ident");
    EXPECT_THAT(sum(2.0), DoubleEq(7.0));
    EXPECT_THAT(sum.GetDeriv(2.0), DoubleEq(0.0));
}
