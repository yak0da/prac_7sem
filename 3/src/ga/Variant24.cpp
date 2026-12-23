#include "ga/Variant24.hpp"
#include "ga/LifeFitness.hpp"
#include "ga/ReverseMutation.hpp"
#include "ga/RouletteSelection.hpp"
#include "ga/UniformCrossover.hpp"

GeneticAlgorithm makeVariant24(Config config, std::uint64_t seed) {
    return {config,
            seed,
            std::make_unique<RouletteSelection>(),
            std::make_unique<UniformCrossover>(),
            std::make_unique<ReverseMutation>(),
            std::make_unique<LifeFitness>()};
}
