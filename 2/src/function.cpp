#include "func/function.hpp"

#include <algorithm>
#include <cmath>

// Переносит переданные функторы и строку в поля нового объекта.
TFunction::TFunction(Functor value, Functor deriv, std::string repr)
    : value_(std::move(value)), deriv_(std::move(deriv)), repr_(std::move(repr)) {
    if (!value_ || !deriv_) {
        throw std::logic_error("function value and derivative must be set");
    }
}

// Подставляет x в сохранённый функтор значения.
double TFunction::operator()(double x) const {
    return value_(x);
}

// Подставляет x в сохранённый функтор производной.
double TFunction::GetDeriv(double x) const {
    return deriv_(x);
}

// Возвращает формулу в том виде, в котором её сохранили.
std::string TFunction::ToString() const {
    return repr_;
}

namespace {

// Оборачивает формулы операндов в скобки, чтобы отразить порядок операций.
std::string Combine(const TFunction& lhs, const char* op, const TFunction& rhs) {
    return "(" + lhs.ToString() + ")" + op + "(" + rhs.ToString() + ")";
}

// Считает (f' * g - f * g') / g² по значениям и производным в одной точке.
double QuotientDerivative(double f, double df, double g, double dg) {
    if (g == 0.0 || !std::isfinite(g) || !std::isfinite(dg) ||
        !std::isfinite(f) || !std::isfinite(df)) {
        return (df * g - f * dg) / (g * g);
    }

    // Храним степени двойки отдельно, чтобы промежуточные произведения не переполнялись.
    int ef, edf, eg, edg;
    const double gf = std::frexp(g, &eg);
    const double left = std::frexp(df, &edf) * gf;
    const double right = std::frexp(f, &ef) * std::frexp(dg, &edg);
    const int leftExponent = edf + eg;
    const int rightExponent = ef + edg;
    const int common = left == 0.0 ? rightExponent :
                       right == 0.0 ? leftExponent : std::max(leftExponent, rightExponent);
    const double diff = std::scalbn(left, leftExponent - common) -
                        std::scalbn(right, rightExponent - common);
    return std::scalbn(diff / (gf * gf), common - 2 * eg);
}

}  // namespace

// Создаёт сумму функций. Лямбды хранят копии функторов операндов.
TFunction operator+(const TFunction& lhs, const TFunction& rhs) {
    auto lv = lhs.value_;
    auto rv = rhs.value_;
    auto ld = lhs.deriv_;
    auto rd = rhs.deriv_;
    return TFunction(
        [lv, rv](double x) { return lv(x) + rv(x); },
        [ld, rd](double x) { return ld(x) + rd(x); },
        Combine(lhs, "+", rhs));
}

// Создаёт разность функций. Её производная равна разности производных.
TFunction operator-(const TFunction& lhs, const TFunction& rhs) {
    auto lv = lhs.value_;
    auto rv = rhs.value_;
    auto ld = lhs.deriv_;
    auto rd = rhs.deriv_;
    return TFunction(
        [lv, rv](double x) { return lv(x) - rv(x); },
        [ld, rd](double x) { return ld(x) - rd(x); },
        Combine(lhs, "-", rhs));
}

// Создаёт произведение функций и применяет правило (f * g)' = f' * g + f * g'.
TFunction operator*(const TFunction& lhs, const TFunction& rhs) {
    auto lv = lhs.value_;
    auto rv = rhs.value_;
    auto ld = lhs.deriv_;
    auto rd = rhs.deriv_;
    return TFunction(
        [lv, rv](double x) { return lv(x) * rv(x); },
        [lv, rv, ld, rd](double x) { return ld(x) * rv(x) + lv(x) * rd(x); },
        Combine(lhs, "*", rhs));
}

// Создаёт частное функций. Для производной использует QuotientDerivative.
TFunction operator/(const TFunction& lhs, const TFunction& rhs) {
    auto lv = lhs.value_;
    auto rv = rhs.value_;
    auto ld = lhs.deriv_;
    auto rd = rhs.deriv_;
    return TFunction(
        [lv, rv](double x) { return lv(x) / rv(x); },
        [lv, rv, ld, rd](double x) {
            const double g = rv(x);
            return QuotientDerivative(lv(x), ld(x), g, rd(x));
        },
        Combine(lhs, "/", rhs));
}
