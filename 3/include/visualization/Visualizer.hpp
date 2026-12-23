#pragma once
#include "life/GameOfLife.hpp"
#include <ostream>

class Visualizer {
public:
    void show(Field field, const GameOfLife &, std::ostream &) const;
};
