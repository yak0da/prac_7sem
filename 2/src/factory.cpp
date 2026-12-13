#include "func/factory.hpp"

#include <charconv>
#include <cmath>
#include <limits>

namespace {

std::string FormatAbs(double value) {
    const double magnitude = std::abs(value);
    if (magnitude == 0.0) return "0";

    // Shortest round-trip representation. Even a scientific double fits here.
    char buffer[64];
    const auto result = std::to_chars(buffer, buffer + sizeof(buffer), magnitude);
    return std::string(buffer, result.ptr);
}

std::string FormatNumber(double value) {
    if (value < 0.0) return "-" + FormatAbs(value);
    return FormatAbs(value);
}

double IntPow(double base, long long exponent) {
    if (exponent < 0) {
        if (base == 0.0) return std::numeric_limits<double>::infinity();
        return 1.0 / IntPow(base, -exponent);
    }
    double result = 1.0;
    while (exponent > 0) {
        if ((exponent & 1LL) != 0) result *= base;
        base *= base;
        exponent >>= 1;
    }
    return result;
}

bool AsIntegerExponent(double exponent, long long& out) {
    if (!std::isfinite(exponent)) return false;
    if (std::abs(exponent) > static_cast<double>(1LL << 40)) return false;
    if (std::trunc(exponent) != exponent) return false;
    out = static_cast<long long>(exponent);
    return true;
}

double EvalPolynomial(const std::vector<double>& coeffs, double x) {
    double y = 0.0;
    for (auto it = coeffs.rbegin(); it != coeffs.rend(); ++it) {
        y = y * x + *it;
    }
    return y;
}

std::vector<double> DerivativeCoefficients(const std::vector<double>& coeffs) {
    if (coeffs.size() <= 1) return {0.0};
    std::vector<double> deriv(coeffs.size() - 1);
    for (size_t i = 1; i < coeffs.size(); ++i) {
        deriv[i - 1] = static_cast<double>(i) * coeffs[i];
    }
    return deriv;
}

std::string PolynomialToString(const std::vector<double>& coeffs) {
    std::string result;
    bool first = true;
    for (size_t i = 0; i < coeffs.size(); ++i) {
        if (coeffs[i] == 0.0) continue;
        const bool negative = coeffs[i] < 0.0;
        const double magnitude = std::abs(coeffs[i]);
        std::string body;
        if (i == 0) {
            body = FormatAbs(magnitude);
        } else {
            const std::string xpart = (i == 1) ? "x" : ("x^" + std::to_string(i));
            body = (magnitude == 1.0) ? xpart : FormatAbs(magnitude) + "*" + xpart;
        }
        if (first) {
            result = (negative ? "-" : "") + body;
            first = false;
        } else {
            result += negative ? " - " : " + ";
            result += body;
        }
    }
    return first ? "0" : result;
}

TFunctionPtr MakeIdent(const std::any& param) {
    if (param.has_value()) {
        throw std::logic_error("invalid parameter for type \"ident\"");
    }
    return std::make_shared<TFunction>(
        [](double x) { return x; },
        [](double) { return 1.0; },
        "x");
}

TFunctionPtr MakeConst(const std::any& param) {
    const auto* value = std::any_cast<double>(&param);
    if (value == nullptr || !std::isfinite(*value)) {
        throw std::logic_error("invalid parameter for type \"const\"");
    }
    const double c = *value;
    return std::make_shared<TFunction>(
        [c](double) { return c; },
        [](double) { return 0.0; },
        FormatNumber(c));
}

TFunctionPtr MakePower(const std::any& param) {
    const auto* value = std::any_cast<double>(&param);
    if (value == nullptr || !std::isfinite(*value)) {
        throw std::logic_error("invalid parameter for type \"power\"");
    }
    const double exponent = *value;
    const std::string repr = "x^(" + FormatNumber(exponent) + ")";
    long long n = 0;
    if (AsIntegerExponent(exponent, n)) {
        if (n == 0) {
            return std::make_shared<TFunction>(
                [](double) { return 1.0; },
                [](double) { return 0.0; },
                repr);
        }
        return std::make_shared<TFunction>(
            [n](double x) { return IntPow(x, n); },
            [n](double x) { return static_cast<double>(n) * IntPow(x, n - 1); },
            repr);
    }
    return std::make_shared<TFunction>(
        [exponent](double x) { return std::pow(x, exponent); },
        [exponent](double x) { return exponent * std::pow(x, exponent - 1.0); },
        repr);
}

TFunctionPtr MakeExp(const std::any& param) {
    if (param.has_value()) {
        throw std::logic_error("invalid parameter for type \"exp\"");
    }
    return std::make_shared<TFunction>(
        [](double x) { return std::exp(x); },
        [](double x) { return std::exp(x); },
        "e^x");
}

TFunctionPtr MakePolynomial(const std::any& param) {
    const auto* coeffs = std::any_cast<std::vector<double>>(&param);
    if (coeffs == nullptr || coeffs->empty()) {
        throw std::logic_error("invalid parameter for type \"polynomial\"");
    }
    for (const double coeff : *coeffs) {
        if (!std::isfinite(coeff)) {
            throw std::logic_error("invalid parameter for type \"polynomial\"");
        }
    }
    const std::vector<double> values = *coeffs;
    const std::vector<double> deriv = DerivativeCoefficients(values);
    return std::make_shared<TFunction>(
        [values](double x) { return EvalPolynomial(values, x); },
        [deriv](double x) { return EvalPolynomial(deriv, x); },
        PolynomialToString(values));
}

}  // namespace

FuncFactory::FuncFactory() {
    // Единственное место регистрации встроенных функций.
    Register("ident", MakeIdent);
    Register("const", MakeConst);
    Register("power", MakePower);
    Register("exp", MakeExp);
    Register("polynomial", MakePolynomial);
}

TFunctionPtr FuncFactory::Create(const std::string& type) const {
    return CreateImpl(type, std::any{});
}

void FuncFactory::Register(std::string type, Creator creator) {
    creators_[std::move(type)] = std::move(creator);
}

TFunctionPtr FuncFactory::CreateImpl(const std::string& type, const std::any& param) const {
    const auto it = creators_.find(type);
    if (it == creators_.end()) {
        throw std::logic_error("unknown function type \"" + type + "\"");
    }
    return it->second(param);
}
