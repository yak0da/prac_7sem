#include "func/factory.hpp"
#include "func/plot.hpp"

#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include <gmock/gmock.h>
#include <gtest/gtest.h>

using ::testing::Eq;
using ::testing::HasSubstr;
using ::testing::ThrowsMessage;

namespace {

// Читает файл целиком для побайтового сравнения с ожидаемым SVG.
std::string ReadFile(const std::filesystem::path& path) {
    std::ifstream in(path, std::ios::binary);
    std::ostringstream buffer;
    buffer << in.rdbuf();
    return buffer.str();
}

// Считает непересекающиеся вхождения подстроки, например тега polyline.
int Count(const std::string& text, const std::string& needle) {
    int count = 0;
    for (size_t pos = 0; (pos = text.find(needle, pos)) != std::string::npos; pos += needle.size()) {
        ++count;
    }
    return count;
}

}  // namespace

// Проверяем концы отрезка и промежуточную точку по диапазону Y.
TEST(Plot, IncludesBothEndpointsAndUniformMiddle) {
    FuncFactory factory;
    const auto line = *factory.Create("ident");
    const auto ends = RenderSvg(line, 0.0, 3.0, 4);
    EXPECT_THAT(ends, HasSubstr("n=4"));
    EXPECT_THAT(ends, HasSubstr("a=0.000000"));
    EXPECT_THAT(ends, HasSubstr("b=3.000000"));
    EXPECT_THAT(ends, HasSubstr("valid=4"));
    EXPECT_THAT(ends, HasSubstr("segments=1"));
    EXPECT_THAT(ends, HasSubstr("ymin=0.000000"));
    EXPECT_THAT(ends, HasSubstr("ymax=3.000000"));

    const auto hill = *factory.Create("polynomial", {-1.0, 2.0, -1.0});
    const auto middle = RenderSvg(hill, 0.0, 2.0, 3, 10.0);
    EXPECT_THAT(middle, HasSubstr("ymin=-1.000000"));
    EXPECT_THAT(middle, HasSubstr("ymax=0.000000"));
    EXPECT_THAT(middle, HasSubstr("valid=3"));
}

// Проверяем аргументы функции и координаты SVG на очень широких отрезках.
TEST(Plot, PreservesEndpointsAndCoordinatesOnWideIntervals) {
    std::vector<double> inputs;
    const TFunction probe(
        [&inputs](double x) {
            inputs.push_back(x);
            return x;
        },
        [](double) { return 1.0; },
        "x");

    RenderSvg(probe, -1e16, 1.0, 3, 1e17);
    EXPECT_THAT(inputs, ::testing::ElementsAre(-1e16, -5e15, 1.0));

    inputs.clear();
    const auto svg = RenderSvg(probe, -1e308, 1e308, 3, 1e308);
    EXPECT_THAT(inputs, ::testing::ElementsAre(-1e308, 0.0, 1e308));
    EXPECT_THAT(svg, HasSubstr("points=\"40.00,440.00 400.00,230.00 760.00,20.00\""));
}

// Проверяем разрывы из-за бесконечности, NaN и превышения порога.
TEST(Plot, BreaksOnNonFiniteValuesAndThreshold) {
    FuncFactory factory;
    const auto reciprocal = *factory.Create("const", 1.0) / *factory.Create("ident");
    const auto split = RenderSvg(reciprocal, -1.0, 1.0, 5, 100.0);
    EXPECT_THAT(split, HasSubstr("valid=4"));
    EXPECT_THAT(split, HasSubstr("segments=2"));
    EXPECT_THAT(split, HasSubstr("circles=0"));
    EXPECT_EQ(Count(split, "<polyline"), 2);

    const auto sqrt = *factory.Create("power", 0.5);
    const auto gap = RenderSvg(sqrt, -1.0, 1.0, 5, 10.0);
    EXPECT_THAT(gap, HasSubstr("valid=3"));
    EXPECT_THAT(gap, HasSubstr("segments=1"));

    const auto line = *factory.Create("ident");
    const auto inside = RenderSvg(line, -2.0, 2.0, 5, 2.0);
    const auto clipped = RenderSvg(line, -2.0, 2.0, 5, 1.999);
    EXPECT_THAT(inside, HasSubstr("valid=5"));
    EXPECT_THAT(inside, HasSubstr("segments=1"));
    EXPECT_THAT(clipped, HasSubstr("valid=3"));
    EXPECT_THAT(clipped, HasSubstr("ymin=-1.000000"));
    EXPECT_THAT(clipped, HasSubstr("ymax=1.000000"));
}

// Для выборки без пригодных точек ожидаем рамку и отсутствие кривой.
TEST(Plot, EmptySampleDrawsNoCurve) {
    const auto sqrt = *FuncFactory().Create("power", 0.5);
    const auto svg = RenderSvg(sqrt, -2.0, -1.0, 5, 1e6);
    EXPECT_THAT(svg, HasSubstr("valid=0"));
    EXPECT_THAT(svg, HasSubstr("segments=0"));
    EXPECT_THAT(svg, HasSubstr("circles=0"));
    EXPECT_THAT(svg, HasSubstr("ymin=-1.000000"));
    EXPECT_THAT(svg, HasSubstr("ymax=1.000000"));
    EXPECT_THAT(svg, HasSubstr("<svg"));
    EXPECT_THAT(svg, HasSubstr("<rect"));
    EXPECT_EQ(Count(svg, "<polyline"), 0);
    EXPECT_EQ(Count(svg, "<circle"), 0);
}

// Для постоянного значения проверяем расширение диапазона Y.
TEST(Plot, FlatSampleGetsANonZeroVerticalRange) {
    const auto constant = *FuncFactory().Create("const", 5.0);
    const auto svg = RenderSvg(constant, 1.0, 1.0, 4, 10.0);
    EXPECT_THAT(svg, HasSubstr("valid=4"));
    EXPECT_THAT(svg, HasSubstr("ymin=4.000000"));
    EXPECT_THAT(svg, HasSubstr("ymax=6.000000"));
    EXPECT_EQ(Count(svg, "<polyline"), 1);
}

// Проверяем размеры холста и совпадение SVG при записи в разные файлы.
TEST(Plot, OutputIsDeterministicAndDoesNotEmbedThePath) {
    const auto power = *FuncFactory().Create("power", 2);
    const auto first = RenderSvg(power, -2.0, 2.0, 400, kDefaultPlotThreshold, 640, 360);
    const auto second = RenderSvg(power, -2.0, 2.0, 400, kDefaultPlotThreshold, 640, 360);
    EXPECT_THAT(second, Eq(first));
    EXPECT_THAT(first, HasSubstr("width=\"640\" height=\"360\" viewBox=\"0 0 640 360\""));
    EXPECT_THAT(first, HasSubstr("width=\"560.00\" height=\"300.00\""));
    EXPECT_EQ(first.find("power.svg"), std::string::npos);

    const auto dir = std::filesystem::temp_directory_path() / "func_plot_test";
    std::filesystem::create_directories(dir);
    const auto left = dir / "power.svg";
    const auto right = dir / "power_copy.svg";
    PlotSvg(power, -2.0, 2.0, 400, left.string(), kDefaultPlotThreshold, 640, 360);
    PlotSvg(power, -2.0, 2.0, 400, right.string(), kDefaultPlotThreshold, 640, 360);
    EXPECT_THAT(ReadFile(left), Eq(first));
    EXPECT_THAT(ReadFile(right), Eq(first));
}

// Проверяем исключения для неверного отрезка, числа точек, порога и размеров.
TEST(Plot, RejectsBadArguments) {
    const auto line = *FuncFactory().Create("ident");
    EXPECT_THAT([&] { RenderSvg(line, 1.0, 0.0, 10, 1.0); },
                ThrowsMessage<std::logic_error>(HasSubstr("interval")));
    EXPECT_THAT([&] { RenderSvg(line, 0.0, 1.0, 1, 1.0); },
                ThrowsMessage<std::logic_error>(HasSubstr("sample")));
    EXPECT_THAT([&] { RenderSvg(line, 0.0, 1.0, 10, -0.1); },
                ThrowsMessage<std::logic_error>(HasSubstr("threshold")));
    EXPECT_THAT([&] { RenderSvg(line, 0.0, 1.0, 10, 1.0, 80, 480); },
                ThrowsMessage<std::logic_error>(HasSubstr("dimensions")));
    EXPECT_THAT([&] { RenderSvg(line, 0.0, 1.0, 10, 1.0, 800, 60); },
                ThrowsMessage<std::logic_error>(HasSubstr("dimensions")));
}
