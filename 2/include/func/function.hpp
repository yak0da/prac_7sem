#pragma once

#include <concepts>
#include <functional>
#include <memory>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>

// Функция одной переменной. Хранит правила вычисления значения и производной
// и строковое представление формулы.
class TFunction {
public:
    using Functor = std::function<double(double)>;

    // Принимает два вызываемых объекта и текст формулы. Пустой функтор — ошибка.
    explicit TFunction(Functor value, Functor deriv, std::string repr);

    // Позволяет вычислить значение функции записью f(x).
    double operator()(double x) const;
    // Вычисляет производную в точке x и возвращает число.
    double GetDeriv(double x) const;
    // Возвращает текст формулы, сохранённый при создании объекта.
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

// Копии указателя владеют одним объектом. Он живёт до исчезновения последнего владельца.
using TFunctionPtr = std::shared_ptr<TFunction>;

// Каждый оператор возвращает новую функцию, которую можно вычислять и комбинировать дальше.
TFunction operator+(const TFunction& lhs, const TFunction& rhs);
TFunction operator-(const TFunction& lhs, const TFunction& rhs);
TFunction operator*(const TFunction& lhs, const TFunction& rhs);
TFunction operator/(const TFunction& lhs, const TFunction& rhs);

namespace func_detail {

// Формирует сообщение об ошибке с именем оператора и выбрасывает исключение.
[[noreturn]] inline void UnsupportedOperand(const char* op) {
    throw std::logic_error(std::string("unsupported operand type for operator") + op);
}

}  // namespace func_detail

// Сравниваем тип без const и ссылок, чтобы, например, const TFunction& считался функцией.
template<typename T>
concept IsTFunction = std::same_as<std::remove_cvref_t<T>, TFunction>;

// Для каждого оператора есть два варианта с чужим типом, слева и справа.
// Например, f + "abc" компилируется и выбрасывает std::logic_error при выполнении.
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
