#pragma once
#include "life/Field.hpp"

class GameOfLife {
public:
    Field simulate(const Field &, int steps) const;
    Field step(const Field &f) const { return simulate(f, 1); }
};
