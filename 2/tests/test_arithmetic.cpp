#include "func/factory.hpp"

#include <cmath>
#include <string>

#include <gmock/gmock.h>
#include <gtest/gtest.h>

using ::testing::DoubleEq;
using ::testing::HasSubstr;
using ::testing::ThrowsMessage;

namespace {

// Создаёт функцию без параметра и возвращает сам объект для выражений в тестах.
TFunction F(const char* type) {
    return *FuncFactory().Create(type);
}

// Создаёт функцию с числовым параметром, например степень или константу.
TFunction F(const char* type, double param) {
    return *FuncFactory().Create(type, param);
}

}  // namespace

// Проверяем вычисление и копирование выражений со всеми четырьмя операциями.
TEST(Arithmetic, BuildsExpressionsFromFunctions) {
    FuncFactory factory;
    const auto power = factory.Create("power", 2);
    const auto poly = factory.Create("polynomial", {7, 0, 3, 15});
    const auto three = factory.Create("const", 3.0);
    const auto four = factory.Create("const", 4.0);

    const auto sum = *power + *poly;
    EXPECT_THAT(sum(1.0), DoubleEq(26.0));
    EXPECT_THAT(sum(10.0), DoubleEq(15407.0));

    const auto diff = *power - *poly;
    EXPECT_THAT(diff(1.0), DoubleEq(1.0 - 25.0));

    const auto product = *power * *three;
    EXPECT_THAT(product(4.0), DoubleEq(48.0));

    const auto ratio = *power / *four;
    EXPECT_THAT(ratio(10.0), DoubleEq(25.0));

    const auto restored = (*power + *poly) - *poly;
    EXPECT_THAT(restored(10.0), DoubleEq(100.0));

    const auto same = (*power * *poly) / *poly;
    EXPECT_THAT(same(2.0), DoubleEq(4.0));

    auto copied = sum;
    EXPECT_THAT(copied(1.0), DoubleEq(sum(1.0)));
}

// Проверяем, что у 1/x в нуле получается бесконечность.
TEST(Arithmetic, DivisionByZeroIsNonFinite) {
    const auto ratio = F("const", 1.0) / F("ident");
    EXPECT_TRUE(std::isinf(ratio(0.0)));
    EXPECT_THAT(ratio(2.0), DoubleEq(0.5));
}

// Проверяем исключения для чужого операнда слева и справа.
TEST(Arithmetic, RejectsUnsupportedTypes) {
    const auto f = F("power", 2.0);
    const auto expression = f + F("ident");
    const std::string text = "abc";

    EXPECT_THAT([&] { (void)(f + text); }, ThrowsMessage<std::logic_error>(HasSubstr("unsupported")));
    EXPECT_THAT([&] { (void)(text + f); }, ThrowsMessage<std::logic_error>(HasSubstr("unsupported")));
    EXPECT_THAT([&] { (void)(f + "abc"); }, ThrowsMessage<std::logic_error>(HasSubstr("unsupported")));
    EXPECT_THAT([&] { (void)("abc" + f); }, ThrowsMessage<std::logic_error>(HasSubstr("unsupported")));
    EXPECT_THAT([&] { (void)(f + 1); }, ThrowsMessage<std::logic_error>(HasSubstr("unsupported")));
    EXPECT_THAT([&] { (void)(1 + f); }, ThrowsMessage<std::logic_error>(HasSubstr("unsupported")));
    EXPECT_THAT([&] { (void)(f + 1.0); }, ThrowsMessage<std::logic_error>(HasSubstr("unsupported")));
    EXPECT_THAT([&] { (void)(1.0 + f); }, ThrowsMessage<std::logic_error>(HasSubstr("unsupported")));

    EXPECT_THAT([&] { (void)(f - text); }, ThrowsMessage<std::logic_error>(HasSubstr("unsupported")));
    EXPECT_THAT([&] { (void)(text - f); }, ThrowsMessage<std::logic_error>(HasSubstr("unsupported")));
    EXPECT_THAT([&] { (void)(f * text); }, ThrowsMessage<std::logic_error>(HasSubstr("unsupported")));
    EXPECT_THAT([&] { (void)(text * f); }, ThrowsMessage<std::logic_error>(HasSubstr("unsupported")));
    EXPECT_THAT([&] { (void)(f / text); }, ThrowsMessage<std::logic_error>(HasSubstr("unsupported")));
    EXPECT_THAT([&] { (void)(text / f); }, ThrowsMessage<std::logic_error>(HasSubstr("unsupported")));
    EXPECT_THAT([&] { (void)(expression + "abc"); },
                ThrowsMessage<std::logic_error>(HasSubstr("unsupported")));
    EXPECT_THAT([&] { (void)("abc" - expression); },
                ThrowsMessage<std::logic_error>(HasSubstr("unsupported")));
}

// Проверяем, что выражение вычисляется после уничтожения временных операндов.
TEST(Arithmetic, ChainedExpressionKeepsBothOperands) {
    const auto f = F("power", 2.0);
    const auto g = F("exp");
    const auto h = (f + g) * F("const", 2.0);
    EXPECT_THAT(h(0.0), DoubleEq(2.0));
}
