#include "experiments/Statistics.hpp"
#include <algorithm>
#include <cmath>
#include <fstream>
#include <set>
#include <sstream>

Series Statistics::read(const std::filesystem::path &csv) {
    std::ifstream in(csv);
    std::string line;
    if (!std::getline(in, line) ||
        line != "series,run,p_mut,seed,status,best_score,cpu_seconds,generations,best_generation")
        throw std::runtime_error("Не удалось прочитать заголовок " + csv.string());
    Series series{};
    bool seen[10][10]{};
    std::set<std::uint64_t> seeds;
    int count = 0;
    while (std::getline(in, line)) {
        auto error = std::runtime_error("Ошибка CSV в строке " + std::to_string(count + 2));
        if (std::count(line.begin(), line.end(), ',') != 8 || line.find(",,") != std::string::npos)
            throw error;
        std::replace(line.begin(), line.end(), ',', ' ');
        std::istringstream row(line);
        std::string status;
        int i, n, score, generations, best;
        double p, time;
        std::uint64_t seed;
        if (!(row >> i >> n >> p >> seed >> status >> score >> time >> generations >> best) ||
            !(row >> std::ws).eof() || i < 0 || i >= 10 || n < 1 || n > 10 || seen[i][n - 1] ||
            !seeds.insert(seed).second || status != "ok" || !std::isfinite(time) || time < 0 ||
            score < 1 || score > 2500 || best < 0 || generations < 50 || generations - 50 != best ||
            !std::isfinite(p) || std::abs(p - 0.0004 * std::pow(1.5, i)) > 1e-14)
            throw error;
        seen[i][n - 1] = true;
        ++count;
        auto &summary = series[i];
        if (score < summary.quality) {
            summary.quality = score;
            summary.bestRun = n;
        }
        summary.worst = std::max(summary.worst, score);
        summary.seconds = std::max(summary.seconds, time);
    }
    if (count != 100 || in.bad())
        throw std::runtime_error("Нужны 10 полных серий по 10 прогонов");
    return series;
}
