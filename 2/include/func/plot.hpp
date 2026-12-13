#pragma once

#include "func/function.hpp"

#include <string>

inline constexpr double kDefaultPlotThreshold = 1e6;

// N точек на [a, b], включая концы. Неконечные значения и |y| > threshold
// разрывают линию. Если конечных точек внутри порога нет, ось y — [-1, 1],
// линия не рисуется. Одинаковый вход даёт одинаковую строку.
// The canvas must be wider than 80 and taller than 60 to fit the margins.
std::string RenderSvg(const TFunction& f, double a, double b, int n,
                      double threshold = kDefaultPlotThreshold,
                      int width = 800, int height = 480);

void PlotSvg(const TFunction& f, double a, double b, int n, const std::string& path,
             double threshold = kDefaultPlotThreshold,
             int width = 800, int height = 480);
