#pragma once
#include "ga/Interfaces.hpp"
#include <memory>

class GeneticAlgorithm {
    Config config;
    Random rng;
    std::unique_ptr<ISelection> selection;
    std::unique_ptr<ICrossover> crossover;
    std::unique_ptr<IMutation> mutation;
    std::unique_ptr<IFitness> fitness;
    Population population, next;
    bool evaluate(RunResult &);
    void reproduce();

public:
    GeneticAlgorithm(Config, std::uint64_t, std::unique_ptr<ISelection>,
                     std::unique_ptr<ICrossover>, std::unique_ptr<IMutation>,
                     std::unique_ptr<IFitness>);
    RunResult run();
};
