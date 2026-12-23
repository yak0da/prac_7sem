#include "ga/LifeFitness.hpp"

Evaluation LifeFitness::evaluate(const Field &initial) {
    Field after = game.simulate(initial, 100);
    bool valid = after != game.step(after);
    return {valid ? after.countAlive() : 10000, valid, after};
}
