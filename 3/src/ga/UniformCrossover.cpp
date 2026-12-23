#include "ga/UniformCrossover.hpp"

Field UniformCrossover::cross(const Field &a, const Field &b, Random &rng) {
    Field child;
    Random::result_type mask = 0;
    for (int i = 0; i < Field::size; ++i) {
        if (i % 64 == 0)
            mask = rng();
        child[i] = (mask & 1) ? a[i] : b[i];
        mask >>= 1;
    }
    return child;
}
