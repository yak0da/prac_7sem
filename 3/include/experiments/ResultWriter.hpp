#pragma once
#include "ga/Types.hpp"
#include <fstream>

class ResultWriter {
    std::filesystem::path dir;
    std::ofstream csv;

public:
    explicit ResultWriter(const std::filesystem::path &);
    void save(int series, int run, double probability, std::uint64_t seed, double seconds,
              const RunResult &);
};
