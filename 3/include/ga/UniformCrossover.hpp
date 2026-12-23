#pragma once
#include "ga/Interfaces.hpp"

class UniformCrossover final : public ICrossover {
public:
    Field cross(const Field &, const Field &, Random &) override;
};
