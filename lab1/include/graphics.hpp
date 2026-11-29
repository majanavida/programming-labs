#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

struct Color {
    float r{0};
    float g{0};
    float b{0};
    float a{1};

    static Color fromBytes(int red, int green, int blue);
    Color lerp(const Color& other, float t) const;
    Color blend(const Color& background) const;
    Color operator+(const Color& other) const;
    Color operator*(float value) const;
    uint8_t gray() const;
};

class Image {
public:
    Image(int width, int height);

    void resize(int width, int height);
    int getWidth() const;
    int getHeight() const;
    Color* data();
    const Color* data() const;
    Color& at(int x, int y);
    const Color& at(int x, int y) const;
    void clear(Color color);

private:
    std::size_t index(int x, int y) const;

    int width{0};
    int height{0};
    std::vector<Color> pixels;
};

class Canvas {
public:
    Canvas(int width, int height);

    Image& getImage();
    const Image& getImage() const;
    void clear(Color color);
    void setPenColor(Color color);
    void pixel(int x, int y);
    void pixel(int x, int y, Color color, float coverage = 1);
    void lineWu(double x0, double y0, double x1, double y1, Color color);
    void thickLine(long long x0, long long y0, long long x1, long long y1,
                   int thickness, Color color);

private:
    void lineBresenham(long long x0, long long y0, long long x1, long long y1,
                       Color color);

    Image image;
    Color penColor;
};
