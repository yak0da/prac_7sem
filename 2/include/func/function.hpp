#pragma once

#include <concepts>
#include <functional>
#include <memory>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>

class TFunction {
public:
    using Functor = std::function<double(double)>;

    explicit TFunction(Functor value, Functor deriv, std::string repr);

    double operator()(double x) const;
    double GetDeriv(double x) const;
    std::string ToString() const;

private:
    friend TFunction operator+(const TFunction& lhs, const TFunction& rhs);
    friend TFunction operator-(const TFunction& lhs, const TFunction& rhs);
    friend TFunction operator*(const TFunction& lhs, const TFunction& rhs);
    friend TFunction operator/(const TFunction& lhs, const TFunction& rhs);

    Functor value_;
    Functor deriv_;
    std::string repr_;
};

using TFunctionPtr = std::shared_ptr<TFunction>;

TFunction operator+(const TFunction& lhs, const TFunction& rhs);
TFunction operator-(const TFunction& lhs, const TFunction& rhs);
TFunction operator*(const TFunction& lhs, const TFunction& rhs);
TFunction operator/(const TFunction& lhs, const TFunction& rhs);

namespace func_detail {

[[noreturn]] inline void UnsupportedOperand(const char* op) {
    throw std::logic_error(std::string("unsupported operand type for operator") + op);
}

}  // namespace func_detail

template<typename T>
concept IsTFunction = std::same_as<std::remove_cvref_t<T>, TFunction>;

template<typename T>
    requires (!IsTFunction<T>)
TFunction operator+(const TFunction&, T&&) {
    func_detail::UnsupportedOperand("+");
}

template<typename T>
    requires (!IsTFunction<T>)
TFunction operator+(T&&, const TFunction&) {
    func_detail::UnsupportedOperand("+");
}

template<typename T>
    requires (!IsTFunction<T>)
TFunction operator-(const TFunction&, T&&) {
    func_detail::UnsupportedOperand("-");
}

template<typename T>
    requires (!IsTFunction<T>)
TFunction operator-(T&&, const TFunction&) {
    func_detail::UnsupportedOperand("-");
}

template<typename T>
    requires (!IsTFunction<T>)
TFunction operator*(const TFunction&, T&&) {
    func_detail::UnsupportedOperand("*");
}

template<typename T>
    requires (!IsTFunction<T>)
TFunction operator*(T&&, const TFunction&) {
    func_detail::UnsupportedOperand("*");
}

template<typename T>
    requires (!IsTFunction<T>)
TFunction operator/(const TFunction&, T&&) {
    func_detail::UnsupportedOperand("/");
}

template<typename T>
    requires (!IsTFunction<T>)
TFunction operator/(T&&, const TFunction&) {
    func_detail::UnsupportedOperand("/");
}
