#include "ga/RouletteSelection.hpp"

void RouletteSelection::prepare(const Population &pop) {
    std::vector<double> weights;
    weights.reserve(pop.size());
    for (const auto &member : pop)
        weights.push_back(1.0 / (1.0 + member.score));
    wheel = decltype(wheel)(weights.begin(), weights.end());
}
