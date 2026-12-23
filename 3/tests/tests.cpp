#include "experiments/Statistics.hpp"
#include "ga/LifeFitness.hpp"
#include "ga/ReverseMutation.hpp"
#include "ga/RouletteSelection.hpp"
#include "ga/UniformCrossover.hpp"
#include "ga/Variant24.hpp"
#include <algorithm>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>

#define CHECK(condition)                                                                           \
    do {                                                                                           \
        if (!(condition))                                                                          \
            throw std::runtime_error(#condition);                                                  \
    } while (false)

template <class F> void rejects(F action) {
    try {
        action();
    } catch (const std::exception &) {
        return;
    }
    throw std::runtime_error("Expected exception");
}

Field reference(const Field &f) {
    Field next;
    for (int r = 0; r < Field::side; ++r)
        for (int c = 0; c < Field::side; ++c) {
            int count = 0;
            for (int y = -1; y <= 1; ++y)
                for (int x = -1; x <= 1; ++x)
                    if (y || x)
                        count += f.get(r + y, c + x);
            next.set(r, c, count == 3 || (count == 2 && f.get(r, c)));
        }
    return next;
}

void life() {
    GameOfLife game;
    LifeFitness fitness;
    Field f;
    CHECK(game.step(f) == f);
    f[0] = true;
    CHECK(game.step(f) == Field{});
    f[1] = f[50] = f[51] = true;
    CHECK(game.step(f) == f);
    CHECK(fitness.evaluate(f).score == 10000);
    f = {};
    f[49] = f[50] = f[99] = true;
    CHECK(game.step(f) == Field{});
    f = {};
    f[51] = f[52] = f[53] = true;
    CHECK(game.step(f) != f && game.simulate(f, 2) == f && fitness.evaluate(f).score == 3);
    f = {};
    for (auto [x, y] :
         {std::pair{32, 31}, {5, 5}, {31, 30}, {4, 3}, {32, 30}, {5, 4}, {4, 5}, {31, 31}, {3, 5}})
        f.set(y - 1, x - 1, true);
    auto value = fitness.evaluate(f);
    CHECK(value.valid && value.score == 1 && value.after100.get(29, 29));
    CHECK(game.step(value.after100) == Field{});
    Random rng(17);
    for (int k = 0; k < 8; ++k) {
        Field a;
        if (!k) {
            a[46 * 50 + 47] = a[47 * 50 + 48] = a[48 * 50 + 46] = a[48 * 50 + 47] =
                a[48 * 50 + 48] = true;
        } else
            for (int i = 0; i < Field::size; ++i)
                a[i] = rng() % 8 < unsigned(k);
        Field original = a, b = a;
        for (int t = 0; t < 101; ++t) {
            b = reference(b);
            if (t == 0 || t == 99 || t == 100)
                CHECK(b == game.simulate(a, t + 1));
        }
        CHECK(a == original);
    }
}

void operations() {
    Random rng(55), masks(55);
    Field a, b;
    for (int i = 0; i < Field::size; ++i)
        a[i] = true;
    Field child = UniformCrossover{}.cross(a, b, rng);
    std::uint64_t word = 0;
    for (int i = 0; i < Field::size; ++i) {
        if (i % 64 == 0)
            word = masks();
        CHECK(child[i] == bool((word >> (i % 64)) & 1));
    }
    Field before = child;
    ReverseMutation mutation;
    mutation.apply(child, 0, rng);
    CHECK(child == before);
    child.reverseFrom(2499);
    CHECK(child == before);
    child.reverseFrom(0);
    for (int i = 0; i < 2500; ++i)
        CHECK(child[i] == before[2499 - i]);
    auto expected = child.render();
    std::erase(expected, '\n');
    for (int i = 0; i < 2500; ++i)
        std::reverse(expected.begin() + i, expected.end());
    mutation.apply(child, 1, rng);
    for (int i = 0; i < 2500; ++i)
        CHECK(child[i] == (expected[i] == 'X'));
    CHECK(child.countAlive() == before.countAlive());
    RouletteSelection wheel;
    wheel.prepare({{a, 12}, {b, 25}});
    int picked = 0;
    for (int i = 0; i < 30000; ++i)
        picked += wheel.pick(rng) == 0;
    CHECK(picked > 19000 && picked < 21000);
    wheel.prepare({{a, 10000}});
    CHECK(wheel.pick(rng) == 0 && wheel.pick(rng) == 0);
    rejects([] { makeVariant24({-0.1}, 0); });
    rejects([] { makeVariant24({NAN}, 0); });
}

struct Script : IFitness {
    int calls = 0;
    bool valid;
    explicit Script(bool v) : valid(v) {}
    Evaluation evaluate(const Field &) override {
        int g = calls++ / 100;
        return {g == 50 ? 2 : 3, valid, {}};
    }
};
struct NoCross : ICrossover {
    Field cross(const Field &, const Field &, Random &) override {
        throw std::runtime_error("unexpected crossover");
    }
};
struct Counter : IMutation {
    int count = 0;
    void apply(Field &, double, Random &) override { ++count; }
};
void stop() {
    for (bool valid : {false, true}) {
        auto counter = std::make_unique<Counter>();
        auto *observer = counter.get();
        GeneticAlgorithm ga({0, 0}, 123, std::make_unique<RouletteSelection>(),
                            std::make_unique<NoCross>(), std::move(counter),
                            std::make_unique<Script>(valid));
        auto r = ga.run();
        CHECK(r.generations == (valid ? 100 : 50));
        CHECK(observer->count == r.generations * 100);
        CHECK(bool(r.best) == valid);
        if (valid)
            CHECK(r.best->generation == 50 && r.best->score == 2);
    }
}

void statistics() {
    std::string file = "test-stats.csv";
    std::ofstream out(file);
    out << "series,run,p_mut,seed,status,best_score,cpu_seconds,generations,best_generation\n";
    for (int i = 0; i < 10; ++i)
        for (int n = 1; n <= 10; ++n)
            out << i << ',' << n << ',' << std::setprecision(17) << 0.0004 * std::pow(1.5, i) << ','
                << 10 * i + n << ",ok," << n + 2 << ',' << n * 0.25 << ",55,5\n";
    out.flush();
    auto s = Statistics::read(file);
    CHECK(s[4].quality == 3 && s[4].spread() == 9 && s[4].seconds == 2.5);
    out << "0,1,0.0004,102,ok,1,1,50,0\n";
    out.close();
    rejects([&] { Statistics::read(file); });
    std::filesystem::remove(file);
    rejects([&] { Statistics::read(file); });
}

void verify(const std::filesystem::path &dir) {
    Statistics::read(dir / "statistics.csv");
    std::ifstream in(dir / "statistics.csv");
    std::string line;
    std::getline(in, line);
    while (std::getline(in, line)) {
        std::replace(line.begin(), line.end(), ',', ' ');
        std::istringstream row(line);
        int i, n, score;
        std::string p, seed, status;
        CHECK(row >> i >> n >> p >> seed >> status >> score);
        auto prefix = "series_" + std::to_string(i) + "_run_" + std::to_string(n) + "_sol";
        auto field = Field::load(dir / "solutions" / (prefix + ".txt"));
        auto after = Field::load(dir / "solutions" / (prefix + "_after100.txt"));
        for (int t = 0; t < 100; ++t)
            field = reference(field);
        CHECK(field == after && after.countAlive() == score && reference(after) != after);
    }
}

int main(int argc, char **argv) try {
    if (argc == 2)
        verify(argv[1]);
    else {
        life();
        operations();
        stop();
        statistics();
    }
    std::cout << "OK\n";
    return 0;
} catch (const std::exception &e) {
    std::cerr << e.what() << '\n';
    return 1;
}
