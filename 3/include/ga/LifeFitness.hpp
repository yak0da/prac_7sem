#pragma once
#include "ga/Interfaces.hpp"
#include "life/GameOfLife.hpp"

class LifeFitness final : public IFitness {
    GameOfLife game;

public:
    Evaluation evaluate(const Field &) override;
};
