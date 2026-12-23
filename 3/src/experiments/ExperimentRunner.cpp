#include "experiments/ExperimentRunner.hpp"
#include "ga/Variant24.hpp"
#include <cmath>
#include <ctime>
#include <iostream>
#include <set>

bool ExperimentRunner::runOne(int i, int n, std::uint64_t seed) {
    if (i < 0 || i > 9 || n < 1 || n > 10)
        throw std::invalid_argument("Допустимы серии 0–9 и прогоны 1–10");
    double p = 0.0004 * std::pow(1.5, i);
    auto start = std::clock();
    auto result = makeVariant24({p}, seed).run();
    auto stop = std::clock();
    if (start == std::clock_t(-1) || stop == std::clock_t(-1) || stop < start)
        throw std::runtime_error("Недоступен таймер CPU");
    double seconds = double(stop - start) / CLOCKS_PER_SEC;
    writer.save(i, n, p, seed, seconds, result);
    std::cout << "Серия " << i << ", прогон " << n << ", seed " << seed << ", Pmut " << p
              << ", поколений " << result.generations << ", CPU " << seconds << " с";
    if (result.best)
        std::cout << ", рекорд " << result.best->score << " в поколении "
                  << result.best->generation;
    else
        std::cout << ", нет допустимого решения";
    std::cout << std::endl;
    return result.best.has_value();
}

void ExperimentRunner::research() {
    std::random_device device;
    std::set<std::uint64_t> used;
    bool success = true;
    for (int i = 0; i < 10; ++i)
        for (int n = 1; n <= 10; ++n) {
            std::uint64_t seed = (std::uint64_t(device()) << 32) | device();
            while (!used.insert(seed).second)
                ++seed;
            if (!runOne(i, n, seed))
                success = false;
        }
    if (!success)
        throw std::runtime_error("Не все прогоны нашли допустимое решение");
}
