#pragma once

#include "func/function.hpp"

#include <string>

inline constexpr double kDefaultPlotThreshold = 1e6;

// Возвращает текст SVG по n равномерным точкам на [a, b], включая концы.
// Неконечные значения и |y| > threshold разрывают линию. Если пригодных точек
// нет, остаётся рамка с диапазоном Y от -1 до 1. Размеры холста задаются
// в пикселях. Ширина должна быть больше 80, высота — больше 60.
std::string RenderSvg(const TFunction& f, double a, double b, int n,
                      double threshold = kDefaultPlotThreshold,
                      int width = 800, int height = 480);

// Строит тот же SVG и записывает его в файл по пути path.
void PlotSvg(const TFunction& f, double a, double b, int n, const std::string& path,
             double threshold = kDefaultPlotThreshold,
             int width = 800, int height = 480);
