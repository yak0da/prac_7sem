#include "visualization/Visualizer.hpp"
#include <chrono>
#include <thread>

void Visualizer::show(Field f, const GameOfLife &game, std::ostream &out) const {
    using namespace std::chrono;
    auto next = steady_clock::now();
    out << "\033[2J";
    for (int step = 0; step <= 100; ++step) {
        if (step)
            f = game.step(f);
        std::this_thread::sleep_until(next);
        out << "\033[H" << f.render() << std::flush;
        next += milliseconds(500);
    }
    out << '\n';
}
