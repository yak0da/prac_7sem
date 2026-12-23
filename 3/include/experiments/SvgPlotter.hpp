#pragma once
#include "experiments/Statistics.hpp"

class SvgPlotter {
public:
    static void plot(const Series &, const std::filesystem::path &);
};
