#include "experiments/ExperimentRunner.hpp"
#include "experiments/SvgPlotter.hpp"
#include "visualization/Visualizer.hpp"
#include <charconv>
#include <iostream>

namespace fs = std::filesystem;
namespace {
template <class T> T number(std::string_view value) {
    T result{};
    auto end = value.data() + value.size();
    auto [ptr, error] = std::from_chars(value.data(), end, result);
    if (error != std::errc{} || ptr != end)
        throw std::invalid_argument("Ожидалось целое число");
    return result;
}
void graphs(const fs::path &dir) {
    auto data = Statistics::read(dir / "statistics.csv");
    SvgPlotter::plot(data, dir / "graphs");
    std::cout << "Серия  Качество  Разброс  Макс. CPU (с)\n";
    for (int i = 0; i < 10; ++i)
        std::cout << i << "      " << data[i].quality << "         " << data[i].spread()
                  << "        " << data[i].seconds << '\n';
}
} // namespace

int main(int argc, char **argv) try {
    std::string_view mode = argc > 1 ? argv[1] : "--help";
    if (mode == "--help") {
        std::cout << "genetic --run [--series 0..9] [--run-number 1..10] [--seed N] [--out DIR]\n"
                  << "genetic --research [--out DIR]\ngenetic --plot [--out DIR]\n"
                  << "genetic --visualize [FILE_OR_DIR]\n";
        return 0;
    }
    if (mode == "--visualize" && argc <= 3) {
        fs::path file = argc == 3 ? argv[2] : "results";
        if (fs::is_directory(file)) {
            auto summaries = Statistics::read(file / "statistics.csv");
            int best = 0;
            for (int j = 1; j < 10; ++j)
                if (summaries[j].quality < summaries[best].quality)
                    best = j;
            file /= "solutions";
            file /= "series_" + std::to_string(best) + "_run_" +
                    std::to_string(summaries[best].bestRun) + "_sol.txt";
        }
        Visualizer{}.show(Field::load(file), GameOfLife{}, std::cout);
        return 0;
    }
    if (mode != "--run" && mode != "--research" && mode != "--plot")
        throw std::invalid_argument("Проверьте режим и аргументы по --help");
    fs::path dir = mode == "--run" ? "results/single" : "results";
    bool customDir = false;
    int i = 0, n = 1;
    std::optional<std::uint64_t> seed;
    for (int j = 2; j < argc; j += 2) {
        std::string_view key = argv[j];
        if (j + 1 >= argc)
            throw std::invalid_argument("Нет значения параметра");
        const char *value = argv[j + 1];
        if (key == "--out") {
            customDir = true;
            dir = value;
        } else if (mode == "--run" && key == "--series")
            i = number<int>(value);
        else if (mode == "--run" && key == "--run-number")
            n = number<int>(value);
        else if (mode == "--run" && key == "--seed")
            seed = number<std::uint64_t>(value);
        else
            throw std::invalid_argument("Неизвестный параметр " + std::string(key));
    }
    if (mode == "--plot") {
        graphs(dir);
        return 0;
    }
    if (i < 0 || i > 9 || n < 1 || n > 10)
        throw std::invalid_argument("Допустимы серии 0–9 и прогоны 1–10");
    if (!customDir && fs::exists(dir)) {
        auto base = dir.string();
        int suffix = 2;
        while (fs::exists(dir))
            dir = base + "-" + std::to_string(suffix++);
    }
    std::cout << "Папка результатов: " << dir << std::endl;
    if (fs::exists(dir / "statistics.csv") || fs::exists(dir / "solutions"))
        throw std::runtime_error("Результаты уже существуют. Укажите новую папку через --out DIR");
    ExperimentRunner runner(dir);
    if (mode == "--run") {
        if (!seed)
            seed = std::random_device{}();
        return runner.runOne(i, n, *seed) ? 0 : 2;
    }
    runner.research();
    graphs(dir);
    return 0;
} catch (const std::exception &e) {
    std::cerr << "Ошибка: " << e.what() << '\n';
    return 1;
}
