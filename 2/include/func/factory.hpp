#pragma once

#include "func/function.hpp"

#include <any>
#include <cmath>
#include <functional>
#include <initializer_list>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <unordered_map>
#include <utility>
#include <vector>

namespace func_detail {

template<typename T>
struct IsArithmeticVector : std::false_type {};

template<typename T, typename Alloc>
struct IsArithmeticVector<std::vector<T, Alloc>>
    : std::bool_constant<std::is_arithmetic_v<T> && !std::is_same_v<T, bool>> {};

template<typename T>
struct IsArithmeticList : std::false_type {};

template<typename T>
struct IsArithmeticList<std::initializer_list<T>>
    : std::bool_constant<std::is_arithmetic_v<T> && !std::is_same_v<T, bool>> {};

}  // namespace func_detail

class FuncFactory {
public:
    using Creator = std::function<TFunctionPtr(const std::any&)>;

    FuncFactory();

    TFunctionPtr Create(const std::string& type) const;

    template<typename T>
    TFunctionPtr Create(const std::string& type, T&& param) const;

    template<typename T>
    TFunctionPtr Create(const std::string& type, std::initializer_list<T> values) const;

    void Register(std::string type, Creator creator);

private:
    TFunctionPtr CreateImpl(const std::string& type, const std::any& param) const;

    std::unordered_map<std::string, Creator> creators_;
};

template<typename T>
TFunctionPtr FuncFactory::Create(const std::string& type, T&& param) const {
    using Raw = std::decay_t<T>;
    if constexpr (std::is_arithmetic_v<Raw> && !std::is_same_v<Raw, bool>) {
        const double number = static_cast<double>(param);
        if (!std::isfinite(number)) {
            throw std::logic_error("invalid parameter for type \"" + type + "\"");
        }
        return CreateImpl(type, std::any(number));
    } else if constexpr (func_detail::IsArithmeticVector<Raw>::value ||
                         func_detail::IsArithmeticList<Raw>::value) {
        std::vector<double> coeffs;
        coeffs.reserve(param.size());
        for (const auto value : param) {
            const double number = static_cast<double>(value);
            if (!std::isfinite(number)) {
                throw std::logic_error("invalid parameter for type \"" + type + "\"");
            }
            coeffs.push_back(number);
        }
        return CreateImpl(type, std::any(std::move(coeffs)));
    } else {
        return CreateImpl(type, std::any(Raw(std::forward<T>(param))));
    }
}

template<typename T>
TFunctionPtr FuncFactory::Create(const std::string& type, std::initializer_list<T> values) const {
    if constexpr (!std::is_arithmetic_v<T> || std::is_same_v<T, bool>) {
        throw std::logic_error("invalid parameter for type \"" + type + "\"");
    } else {
        std::vector<double> coeffs;
        coeffs.reserve(values.size());
        for (const T value : values) {
            const double number = static_cast<double>(value);
            if (!std::isfinite(number)) {
                throw std::logic_error("invalid parameter for type \"" + type + "\"");
            }
            coeffs.push_back(number);
        }
        return CreateImpl(type, std::any(std::move(coeffs)));
    }
}
