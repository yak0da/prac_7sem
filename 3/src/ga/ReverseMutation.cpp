#include "ga/ReverseMutation.hpp"

void ReverseMutation::apply(Field &f, double p, Random &rng) {
    std::bernoulli_distribution mutate(p);
    for (int i = 0; i < Field::size; ++i)
        if (mutate(rng))
            f.reverseFrom(i);
}
