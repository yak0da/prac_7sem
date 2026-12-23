#pragma once
#include "life/Field.hpp"
#include <optional>
#include <random>
#include <vector>

using Random = std::mt19937_64;
struct Config {
    double mutation;
    double crossover = 0.8;
    static constexpr int populationSize = 100, patience = 50;
};
struct Individual {
    Field field;
    int score = 0;
};
using Population = std::vector<Individual>;
struct Evaluation {
    int score;
    bool valid;
    Field after100;
};
struct BestSolution {
    Field initial, after100;
    int score, generation;
};
struct RunResult {
    std::optional<BestSolution> best;
    int generations = 0;
};
