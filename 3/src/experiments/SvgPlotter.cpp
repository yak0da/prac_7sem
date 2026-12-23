#include "experiments/SvgPlotter.hpp"
#include <algorithm>
#include <cmath>
#include <fstream>
#include <iomanip>

namespace {
void draw(const std::filesystem::path &path, const Series &series, auto metric, const char *title,
          const char *unit, const char *color, bool fractional = false) {
    std::ofstream out;
    out.exceptions(std::ios::failbit | std::ios::badbit);
    out.open(path);
    double peak = 0;
    for (auto &s : series)
        peak = std::max(peak, double(metric(s)));
    double tick = fractional ? std::max(0.001, std::ceil(peak * 200) / 1000)
                             : std::max(1.0, std::ceil(peak / 5));
    auto x = [](int i) { return 94 + 80 * i; };
    auto y = [&](int i) { return 366 - 50 * metric(series[i]) / tick; };
    out << R"(<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 900 450" width="900" height="450" font-family="Arial,sans-serif" fill="#192e43">
<rect width="900" height="450" fill="#f8fafc"/>
<text x="54" y="46" font-size="26" font-weight="bold">)"
        << title << R"(</text>
<text x="54" y="74" fill="#536579">)"
        << unit << " · 10 прогонов в серии</text>\n";
    out << std::fixed << std::setprecision(fractional ? 3 : 0);
    for (int k = 0; k <= 5; ++k) {
        int pos = 366 - 50 * k;
        out << "<path d=\"M75 " << pos << "H838\" stroke=\"#d9e3eb\"/><text x=\"64\" y=\""
            << pos + 5 << "\" text-anchor=\"end\">" << k * tick << "</text>\n";
    }
    out << "<polyline fill=\"none\" stroke=\"" << color << "\" stroke-width=\"3\" points=\"";
    for (int i = 0; i < 10; ++i)
        out << x(i) << ',' << y(i) << ' ';
    out << "\"/><g text-anchor=\"middle\">\n";
    for (int i = 0; i < 10; ++i) {
        out << "<circle cx=\"" << x(i) << "\" cy=\"" << y(i) << "\" r=\"5\" fill=\"" << color
            << "\"/>"
            << "<text x=\"" << x(i) << "\" y=\"" << y(i) - 14 << "\" font-weight=\"bold\">"
            << metric(series[i]) << "</text>"
            << "<text x=\"" << x(i) << "\" y=\"393\">" << i << "</text>\n";
    }
    out << "<text x=\"454\" y=\"429\">Номер серии i</text></g></svg>\n";
    out.close();
}
} // namespace
void SvgPlotter::plot(const Series &s, const std::filesystem::path &dir) {
    std::filesystem::create_directories(dir);
    draw(
        dir / "quality.svg", s, [](auto &v) { return v.quality; }, "Качество решения",
        "Минимум живых клеток", "#006d77");
    draw(
        dir / "spread.svg", s, [](auto &v) { return v.spread(); }, "Разброс результатов",
        "Максимум минус минимум, клеток", "#975320");
    draw(
        dir / "time.svg", s, [](auto &v) { return v.seconds; }, "Процессорное время",
        "Максимум за прогон, с", "#4156ac", true);
}
