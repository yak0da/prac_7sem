#include "experiments/ResultWriter.hpp"
#include <iomanip>

ResultWriter::ResultWriter(const std::filesystem::path &out) : dir(out) {
    std::filesystem::create_directories(dir / "solutions");
    csv.exceptions(std::ios::badbit | std::ios::failbit);
    csv.open(dir / "statistics.csv");
    csv << "series,run,p_mut,seed,status,best_score,cpu_seconds,generations,best_generation\n";
}

void ResultWriter::save(int series, int run, double probability, std::uint64_t seed, double seconds,
                        const RunResult &result) {
    auto prefix = "series_" + std::to_string(series) + "_run_" + std::to_string(run) + "_sol";
    auto write = [&](const std::string &suffix, const Field &field) {
        std::ofstream file;
        file.exceptions(std::ios::badbit | std::ios::failbit);
        file.open(dir / "solutions" / (prefix + suffix + ".txt"));
        file << field.render() << '\n';
        file.close();
    };
    if (result.best) {
        write("", result.best->initial);
        write("_after100", result.best->after100);
    }
    csv << std::setprecision(17) << series << ',' << run << ',' << probability << ',' << seed
        << ',';
    if (result.best)
        csv << "ok," << result.best->score;
    else
        csv << "no_feasible_solution,";
    csv << ',' << seconds << ',' << result.generations << ',';
    if (result.best)
        csv << result.best->generation;
    csv << std::endl;
}
