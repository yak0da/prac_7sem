#pragma once
#include "ga/Interfaces.hpp"

class ReverseMutation final : public IMutation {
public:
    void apply(Field &, double probability, Random &) override;
};
