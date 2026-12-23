#include "ga/GeneticAlgorithm.hpp"
#include <stdexcept>

GeneticAlgorithm::GeneticAlgorithm(Config cfg, std::uint64_t seed, std::unique_ptr<ISelection> s,
                                   std::unique_ptr<ICrossover> c, std::unique_ptr<IMutation> m,
                                   std::unique_ptr<IFitness> f)
    : config(cfg), rng(seed), selection(std::move(s)), crossover(std::move(c)),
      mutation(std::move(m)), fitness(std::move(f)) {
    if (!selection || !crossover || !mutation || !fitness)
        throw std::invalid_argument("Не задана операция ГА");
    for (double p : {cfg.mutation, cfg.crossover})
        if (!(p >= 0 && p <= 1))
            throw std::invalid_argument("Вероятность вне [0,1]");
}

bool GeneticAlgorithm::evaluate(RunResult &result) {
    bool improved = false;
    for (auto &individual : population) {
        auto value = fitness->evaluate(individual.field);
        individual.score = value.score;
        if (value.valid && (!result.best || value.score < result.best->score)) {
            result.best =
                BestSolution{individual.field, value.after100, value.score, result.generations};
            improved = true;
        }
    }
    return improved;
}

void GeneticAlgorithm::reproduce() {
    selection->prepare(population);
    std::bernoulli_distribution useCrossover(config.crossover);
    next.clear();
    for (int i = 0; i < Config::populationSize; ++i) {
        const auto &a = population[selection->pick(rng)].field;
        const auto &b = population[selection->pick(rng)].field;
        Field child = useCrossover(rng) ? crossover->cross(a, b, rng) : a;
        mutation->apply(child, config.mutation, rng);
        next.push_back({child});
    }
    population.swap(next);
}

RunResult GeneticAlgorithm::run() {
    population.resize(Config::populationSize);
    next.reserve(Config::populationSize);
    std::bernoulli_distribution alive(0.75);
    for (auto &individual : population)
        for (int i = 0; i < Field::size; ++i)
            individual.field[i] = alive(rng);
    RunResult result;
    evaluate(result);
    int stalled = 0;
    while (stalled < Config::patience) {
        reproduce();
        ++result.generations;
        stalled = evaluate(result) ? 0 : stalled + 1;
    }
    return result;
}
