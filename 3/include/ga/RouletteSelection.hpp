#pragma once
#include "ga/Interfaces.hpp"

class RouletteSelection final : public ISelection {
    std::discrete_distribution<std::size_t> wheel;

public:
    void prepare(const Population &) override;
    std::size_t pick(Random &rng) override { return wheel(rng); }
};
