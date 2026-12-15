#include "func/factory.hpp"
#include "func/function.hpp"
#include "func/root.hpp"

#include <memory>

#include <gmock/gmock.h>
#include <gtest/gtest.h>

using ::testing::DoubleEq;
using ::testing::HasSubstr;
using ::testing::InSequence;
using ::testing::Return;
using ::testing::StrictMock;
using ::testing::ThrowsMessage;

namespace {

// Интерфейс для проверки вызовов значения и производной при поиске корня.
class EvalOracle {
public:
    virtual ~EvalOracle() = default;
    virtual double Value(double x) = 0;
    virtual double Deriv(double x) = 0;
};

// Через GoogleMock задаёт результаты вычислений на каждой итерации.
class MockEval : public EvalOracle {
public:
    MOCK_METHOD(double, Value, (double), (override));
    MOCK_METHOD(double, Deriv, (double), (override));
};

}  // namespace

// Сверяем результаты нескольких шагов, в том числе случая с нулём итераций.
TEST(Root, GradientStepUsesValueTimesDerivative) {
    const auto square = *FuncFactory().Create("power", 2);
    EXPECT_THAT(FindRoot(square, 1.0, 0.5, 1), DoubleEq(0.0));
    EXPECT_THAT(FindRoot(square, 1.0, 0.5, 2), DoubleEq(0.0));

    const auto ident = *FuncFactory().Create("ident");
    EXPECT_THAT(FindRoot(ident, 8.0, 0.5, 0), DoubleEq(8.0));
    EXPECT_THAT(FindRoot(ident, 8.0, 0.5, 3), DoubleEq(1.0));

    const auto shifted = ident - *FuncFactory().Create("const", 2.0);
    EXPECT_THAT(FindRoot(shifted, 0.0, 0.5, 1), DoubleEq(1.0));
    EXPECT_THAT(FindRoot(shifted, 0.0, 0.5, 2), DoubleEq(1.5));
    EXPECT_THAT(FindRoot(shifted, 0.0, 0.5, 3), DoubleEq(1.75));

    const auto constant = *FuncFactory().Create("const", 5.0);
    EXPECT_THAT(FindRoot(constant, 3.0, 0.5, 20), DoubleEq(3.0));
}

// Проверяем исключение при отрицательном числе итераций.
TEST(Root, RejectsNegativeIterationCount) {
    const auto ident = *FuncFactory().Create("ident");
    EXPECT_THAT([&] { FindRoot(ident, 0.0, 0.1, -1); },
                ThrowsMessage<std::logic_error>(HasSubstr("iterations")));
}

// На каждом шаге ожидаем сначала значение, затем производную в той же точке.
TEST(Root, CallsValueThenDerivativeOnEveryIteration) {
    auto mock = std::make_shared<StrictMock<MockEval>>();
    TFunction f(
        [mock](double x) { return mock->Value(x); },
        [mock](double x) { return mock->Deriv(x); },
        "oracle");

    {
        InSequence sequence;
        EXPECT_CALL(*mock, Value(10.0)).WillOnce(Return(4.0));
        EXPECT_CALL(*mock, Deriv(10.0)).WillOnce(Return(2.0));
        EXPECT_CALL(*mock, Value(8.0)).WillOnce(Return(4.0));
        EXPECT_CALL(*mock, Deriv(8.0)).WillOnce(Return(2.0));
    }

    EXPECT_THAT(FindRoot(f, 10.0, 0.25, 2), DoubleEq(6.0));
}
