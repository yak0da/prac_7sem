#pragma once
#include <array>
#include <filesystem>

struct Summary {
    int quality = 2501, worst = 0, bestRun = 0;
    double seconds = 0;
    int spread() const { return worst - quality; }
};
using Series = std::array<Summary, 10>;

class Statistics {
public:
    static Series read(const std::filesystem::path &);
};
