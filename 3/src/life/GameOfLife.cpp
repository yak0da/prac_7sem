#include "life/GameOfLife.hpp"
#include <cstdint>
#include <stdexcept>

namespace {
using Row = std::uint64_t;
constexpr int N = Field::side;
constexpr Row mask = (Row{1} << N) - 1;
using Board = std::array<Row, N + 2>;

// Each bit position counts its own eight neighbours in parallel.
// Counts 0 and 8 coincide modulo 8, both yield a dead cell.
Row evolve(Row above, Row here, Row below) {
    Row ones = 0, twos = 0, fours = 0;
    auto add = [&](Row bits) {
        Row carry = ones & bits;
        ones ^= bits;
        fours ^= twos & carry;
        twos ^= carry;
    };
    add(above << 1);
    add(above);
    add(above >> 1);
    add(here << 1);
    add(here >> 1);
    add(below << 1);
    add(below);
    add(below >> 1);
    return mask & ~fours & twos & (ones | here);
}
} // namespace

Field GameOfLife::simulate(const Field &f, int steps) const {
    if (steps < 0)
        throw std::invalid_argument("Отрицательное число шагов");
    Board a{}, b{};
    for (int r = 0; r < N; ++r)
        for (int c = 0; c < N; ++c)
            a[r + 1] |= Row(f[r * N + c]) << c;
    Board *current = &a, *next = &b;
    for (int i = 0; i < steps; ++i) {
        const auto &rows = *current;
        Row changed = 0;
        for (int r = 1; r <= N; ++r) {
            (*next)[r] = evolve(rows[r - 1], rows[r], rows[r + 1]);
            changed |= (*next)[r] ^ rows[r];
        }
        if (!changed)
            break;
        std::swap(current, next);
    }
    Field result;
    for (int r = 0; r < N; ++r)
        for (int c = 0; c < N; ++c)
            result[r * N + c] = ((*current)[r + 1] >> c) & 1;
    return result;
}
