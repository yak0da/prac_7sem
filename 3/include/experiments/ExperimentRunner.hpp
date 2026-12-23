#pragma once
#include "experiments/ResultWriter.hpp"

class ExperimentRunner {
    ResultWriter writer;

public:
    explicit ExperimentRunner(const std::filesystem::path &dir) : writer(dir) {}
    bool runOne(int i, int n, std::uint64_t seed);
    void research();
};
