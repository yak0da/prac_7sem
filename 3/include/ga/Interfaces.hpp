#pragma once
#include "ga/Types.hpp"

struct ISelection {
    virtual ~ISelection() = default;
    virtual void prepare(const Population &) = 0;
    virtual std::size_t pick(Random &) = 0;
};
struct ICrossover {
    virtual ~ICrossover() = default;
    virtual Field cross(const Field &, const Field &, Random &) = 0;
};
struct IMutation {
    virtual ~IMutation() = default;
    virtual void apply(Field &, double probability, Random &) = 0;
};
struct IFitness {
    virtual ~IFitness() = default;
    virtual Evaluation evaluate(const Field &) = 0;
};
