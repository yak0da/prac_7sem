#include "life/Field.hpp"
#include <algorithm>
#include <fstream>
#include <stdexcept>

bool Field::get(int row, int col) const {
    return row >= 0 && row < side && col >= 0 && col < side && cells[row * side + col];
}

void Field::set(int row, int col, bool value) {
    if (row < 0 || row >= side || col < 0 || col >= side)
        throw std::out_of_range("Координаты вне поля");
    cells[row * side + col] = value;
}

int Field::countAlive() const { return std::count(cells.begin(), cells.end(), true); }

void Field::reverseFrom(int i) {
    if (i < 0 || i >= size)
        throw std::out_of_range("Позиция реверса вне поля");
    std::reverse(cells.begin() + i, cells.end());
}

std::string Field::render() const {
    std::string s;
    s.reserve(size + side);
    for (int i = 0; i < size; ++i) {
        if (i && i % side == 0)
            s += '\n';
        s += cells[i] ? 'X' : '-';
    }
    return s;
}

Field Field::load(const std::filesystem::path &path) {
    std::ifstream in(path);
    Field f;
    std::string line;
    auto error = std::runtime_error("Не удалось прочитать поле 50x50 из " + path.string());
    for (int r = 0; r < side; ++r) {
        if (!std::getline(in, line))
            throw error;
        if (line.ends_with('\r'))
            line.pop_back();
        if (line.size() != side || line.find_first_not_of("X-") != std::string::npos)
            throw error;
        for (int c = 0; c < side; ++c)
            f.set(r, c, line[c] == 'X');
    }
    if (std::getline(in, line))
        throw error;
    return f;
}
