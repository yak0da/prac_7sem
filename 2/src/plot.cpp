#include "func/plot.hpp"

#include <algorithm>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <limits>
#include <locale>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

constexpr double kLeft = 40.0;
constexpr double kTop = 20.0;
constexpr double kRightMargin = 40.0;
constexpr double kBottomMargin = 40.0;

// Точка выборки. ok показывает, можно ли включить её в кривую.
struct Sample {
    double x;
    double y;
    bool ok;
};

// Форматирует число с заданной точностью и точкой в качестве разделителя.
std::string FormatFixed(double value, int precision) {
    if (!std::isfinite(value) || value == 0.0) value = 0.0;
    std::ostringstream os;
    os.imbue(std::locale::classic());
    os.setf(std::ios::fixed);
    os << std::setprecision(precision) << value;
    return os.str();
}

// Отклоняет неверный отрезок, число точек, порог или размер холста.
void ValidatePlotArgs(double a, double b, int n, double threshold, int width, int height) {
    if (n < 2) {
        throw std::logic_error("sample count must be at least 2");
    }
    if (!std::isfinite(a) || !std::isfinite(b) || !(a <= b)) {
        throw std::logic_error("invalid plot interval");
    }
    if (!std::isfinite(threshold) || threshold < 0.0) {
        throw std::logic_error("invalid plot threshold");
    }
    if (width <= kLeft + kRightMargin || height <= kTop + kBottomMargin) {
        throw std::logic_error("plot dimensions must leave room for the margins");
    }
}

// Вычисляет положение значения внутри диапазона как долю от 0 до 1.
double IntervalPosition(double value, double lower, double upper) {
    if (lower == upper) return 0.5;
    const double span = upper - lower;
    if (std::isfinite(span)) return (value - lower) / span;
    // Уменьшаем числа вдвое перед вычитанием, если полная длина переполняется.
    return (value / 2.0 - lower / 2.0) / (upper / 2.0 - lower / 2.0);
}

}  // namespace

// Вычисляет точки, переводит их в координаты холста и собирает текст SVG.
std::string RenderSvg(const TFunction& f, double a, double b, int n,
                      double threshold, int width, int height) {
    ValidatePlotArgs(a, b, n, threshold, width, height);
    const double right = width - kRightMargin;
    const double bottom = height - kBottomMargin;

    std::vector<Sample> samples;
    samples.reserve(static_cast<size_t>(n));
    bool any = false;
    double ymin = 0.0;
    double ymax = 0.0;
    int valid = 0;

    // t пробегает от 0 до 1, поэтому выборка включает обе границы отрезка.
    for (int i = 0; i < n; ++i) {
        const double t = static_cast<double>(i) / static_cast<double>(n - 1);
        const double x = std::lerp(a, b, t);
        const double y = f(x);
        const bool ok = std::isfinite(y) && !(std::abs(y) > threshold);
        samples.push_back(Sample{x, y, ok});
        if (!ok) continue;
        ++valid;
        if (!any) {
            ymin = ymax = y;
            any = true;
        } else {
            ymin = std::min(ymin, y);
            ymax = std::max(ymax, y);
        }
    }

    // Для пустой выборки берём диапазон по умолчанию, для постоянной расширяем его.
    if (!any) {
        ymin = -1.0;
        ymax = 1.0;
    } else if (ymin == ymax) {
        const double pad = std::max(1.0, std::abs(ymin) * 1e-6);
        const double limit = std::numeric_limits<double>::max();
        ymin = std::max(-limit, ymin - pad);
        ymax = std::min(limit, ymax + pad);
    }

    // Координаты SVG растут вправо и вниз. Больший y рисуем ближе к верхнему краю.
    const auto mapX = [&](double x) {
        return std::lerp(kLeft, right, IntervalPosition(x, a, b));
    };
    const auto mapY = [&](double y) {
        return std::lerp(bottom, kTop, IntervalPosition(y, ymin, ymax));
    };

    std::ostringstream shapes;
    shapes.imbue(std::locale::classic());
    int segments = 0;
    int circles = 0;
    std::vector<Sample> run;
    // Записывает накопленный участок. Одна точка рисуется кругом, несколько — ломаной.
    const auto flush = [&]() {
        if (run.empty()) return;
        if (run.size() == 1) {
            ++circles;
            shapes << "<circle cx=\"" << FormatFixed(mapX(run[0].x), 2)
                   << "\" cy=\"" << FormatFixed(mapY(run[0].y), 2)
                   << "\" r=\"2.00\" fill=\"#1f4e79\"/>\n";
        } else {
            ++segments;
            shapes << "<polyline fill=\"none\" stroke=\"#1f4e79\" stroke-width=\"1.50\" points=\"";
            for (size_t i = 0; i < run.size(); ++i) {
                if (i != 0) shapes << ' ';
                shapes << FormatFixed(mapX(run[i].x), 2) << ',' << FormatFixed(mapY(run[i].y), 2);
            }
            shapes << "\"/>\n";
        }
        run.clear();
    };

    // Непригодная точка заканчивает участок, оставляя разрыв в линии.
    for (const Sample& sample : samples) {
        if (!sample.ok) {
            flush();
            continue;
        }
        run.push_back(sample);
    }
    flush();

    std::ostringstream os;
    os.imbue(std::locale::classic());
    os << "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n";
    os << "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"" << width
       << "\" height=\"" << height << "\" viewBox=\"0 0 " << width << ' ' << height << "\">\n";
    os << "<rect x=\"0.00\" y=\"0.00\" width=\"" << width << ".00\" height=\"" << height
       << ".00\" fill=\"#ffffff\"/>\n";
    os << "<rect x=\"" << FormatFixed(kLeft, 2) << "\" y=\"" << FormatFixed(kTop, 2)
       << "\" width=\"" << FormatFixed(right - kLeft, 2)
       << "\" height=\"" << FormatFixed(bottom - kTop, 2)
       << "\" fill=\"none\" stroke=\"#cccccc\" stroke-width=\"1\"/>\n";

    if (ymin < 0.0 && ymax > 0.0) {
        const std::string y0 = FormatFixed(mapY(0.0), 2);
        os << "<line x1=\"" << FormatFixed(kLeft, 2) << "\" y1=\"" << y0
           << "\" x2=\"" << FormatFixed(right, 2) << "\" y2=\"" << y0
           << "\" stroke=\"#888888\" stroke-width=\"1\"/>\n";
    }
    if (a < 0.0 && b > 0.0) {
        const std::string x0 = FormatFixed(mapX(0.0), 2);
        os << "<line x1=\"" << x0 << "\" y1=\"" << FormatFixed(kTop, 2)
           << "\" x2=\"" << x0 << "\" y2=\"" << FormatFixed(bottom, 2)
           << "\" stroke=\"#888888\" stroke-width=\"1\"/>\n";
    }

    // Комментарий SVG хранит статистику выборки, которую проверяют тесты.
    os << shapes.str();
    os << "<!-- n=" << n
       << " a=" << FormatFixed(a, 6)
       << " b=" << FormatFixed(b, 6)
       << " valid=" << valid
       << " segments=" << segments
       << " circles=" << circles
       << " ymin=" << FormatFixed(ymin, 6)
       << " ymax=" << FormatFixed(ymax, 6)
       << " -->\n";
    os << "</svg>\n";
    return os.str();
}

// Записывает сформированный SVG в двоичном режиме и проверяет результат записи.
void PlotSvg(const TFunction& f, double a, double b, int n, const std::string& path,
             double threshold, int width, int height) {
    const std::string svg = RenderSvg(f, a, b, n, threshold, width, height);
    std::ofstream out(path, std::ios::binary);
    if (!out) {
        throw std::runtime_error("failed to open plot file");
    }
    out.write(svg.data(), static_cast<std::streamsize>(svg.size()));
    if (!out) {
        throw std::runtime_error("failed to write plot file");
    }
}
