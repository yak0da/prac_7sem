#pragma once
#include <array>
#include <filesystem>
#include <string>

class Field {
public:
    static constexpr int side = 50, size = side * side;
    bool get(int row, int col) const;
    void set(int row, int col, bool value);
    bool operator[](int i) const { return cells[i]; }
    bool &operator[](int i) { return cells[i]; }
    int countAlive() const;
    void reverseFrom(int i);
    bool operator==(const Field &) const = default;
    std::string render() const;
    static Field load(const std::filesystem::path &);

private:
    std::array<bool, size> cells{};
};
