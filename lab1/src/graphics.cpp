#include "graphics.hpp"

#include <algorithm>
#include <cmath>
#include <stdexcept>

Color Color::fromBytes(int red, int green, int blue) {
    if (red < 0 || red > 255 || green < 0 || green > 255 || blue < 0 || blue > 255) {
        throw std::invalid_argument("Каналы цвета должны быть от 0 до 255");
    }
    return {red / 255.0f, green / 255.0f, blue / 255.0f, 1};
}

Color Color::lerp(const Color& other, float t) const {
    return {r + (other.r - r) * t,
            g + (other.g - g) * t,
            b + (other.b - b) * t,
            a + (other.a - a) * t};
}

Color Color::blend(const Color& background) const {
    return {r * a + background.r * (1 - a),
            g * a + background.g * (1 - a),
            b * a + background.b * (1 - a),
            1};
}

Color Color::operator+(const Color& other) const {
    return {r + other.r, g + other.g, b + other.b, 1};
}

Color Color::operator*(float value) const {
    return {r * value, g * value, b * value, a};
}

uint8_t Color::gray() const {
    float value = 0.299f * r + 0.587f * g + 0.114f * b;
    return static_cast<uint8_t>(std::clamp(value, 0.0f, 1.0f) * 255);
}

Image::Image(int width, int height) {
    resize(width, height);
}

void Image::resize(int width, int height) {
    if (width <= 0 || height <= 0) {
        throw std::invalid_argument("Размеры холста должны быть положительными");
    }

    if (static_cast<std::size_t>(height) > pixels.max_size() / width) {
        throw std::length_error("Холст слишком большой");
    }

    pixels.assign(static_cast<std::size_t>(width) * height, Color{});
    this->width = width;
    this->height = height;
}

int Image::getWidth() const {
    return width;
}

int Image::getHeight() const {
    return height;
}

Color* Image::data() {
    return pixels.data();
}

const Color* Image::data() const {
    return pixels.data();
}

Color& Image::at(int x, int y) {
    return pixels[index(x, y)];
}

const Color& Image::at(int x, int y) const {
    return pixels[index(x, y)];
}

std::size_t Image::index(int x, int y) const {
    if (x < 0 || x >= width || y < 0 || y >= height) {
        throw std::out_of_range("Пиксель вне холста");
    }
    return static_cast<std::size_t>(y) * width + x;
}

void Image::clear(Color color) {
    std::fill(pixels.begin(), pixels.end(), color);
}

Canvas::Canvas(int width, int height)
    : image(width, height) {
}

Image& Canvas::getImage() {
    return image;
}

const Image& Canvas::getImage() const {
    return image;
}

void Canvas::clear(Color color) {
    image.clear(color);
}

void Canvas::setPenColor(Color color) {
    penColor = color;
}

void Canvas::pixel(int x, int y) {
    pixel(x, y, penColor);
}

void Canvas::pixel(int x, int y, Color color, float coverage) {
    if (x < 0 || y < 0 || x >= image.getWidth() || y >= image.getHeight()) {
        return;
    }

    color.a = std::clamp(color.a * coverage, 0.0f, 1.0f);
    Color& pixel = image.at(x, y);
    pixel = color.blend(pixel);
}

void Canvas::lineWu(double x0, double y0, double x1, double y1, Color color) {
    bool steep = std::abs(y1 - y0) > std::abs(x1 - x0);
    if (steep) {
        std::swap(x0, y0);
        std::swap(x1, y1);
    }
    if (x0 > x1) {
        std::swap(x0, x1);
        std::swap(y0, y1);
    }

    int width = steep ? image.getHeight() : image.getWidth();
    int height = steep ? image.getWidth() : image.getHeight();
    if (x1 < 0 || x0 >= width) {
        return;
    }

    double dx = x1 - x0;
    if (dx == 0) {
        pixel(static_cast<int>(std::round(x0)),
              static_cast<int>(std::round(y0)), color);
        return;
    }

    double gradient = (y1 - y0) / dx;
    int startX = static_cast<int>(std::max(0.0, std::ceil(x0)));
    int endX = static_cast<int>(std::min<double>(width - 1, std::floor(x1)));

    for (int x = startX; x <= endX; ++x) {
        double y = y0 + (x - x0) * gradient;
        if (y <= -1 || y >= height) {
            continue;
        }

        int pixelY = static_cast<int>(std::floor(y));
        float fraction = static_cast<float>(y - pixelY);

        if (steep) {
            pixel(pixelY, x, color, 1 - fraction);
            pixel(pixelY + 1, x, color, fraction);
        } else {
            pixel(x, pixelY, color, 1 - fraction);
            pixel(x, pixelY + 1, color, fraction);
        }
    }
}

void Canvas::lineBresenham(long long x0, long long y0, long long x1,
                           long long y1, Color color) {
    bool steep = std::abs(y1 - y0) > std::abs(x1 - x0);
    if (steep) {
        std::swap(x0, y0);
        std::swap(x1, y1);
    }

    long long dx = std::abs(x1 - x0);
    long long dy = std::abs(y1 - y0);
    int stepX = x0 <= x1 ? 1 : -1;
    int stepY = y0 <= y1 ? 1 : -1;
    int width = steep ? image.getHeight() : image.getWidth();
    int height = steep ? image.getWidth() : image.getHeight();

    long long first = stepX > 0 ? -x0 : x0 - (width - 1);
    long long last = stepX > 0 ? width - 1 - x0 : x0;
    first = std::max(0LL, first);
    last = std::min(dx, last);

    for (long long step = first; step <= last; ++step) {
        // считаем шаг по второй оси сразу от начала, даже если начало за кадром
        auto offset = dx == 0 ? 0ULL
            : (static_cast<unsigned long long>(step) * dy + dx / 2) / dx;
        long long x = x0 + stepX * step;
        long long y = y0 + stepY * static_cast<long long>(offset);
        if (y < 0 || y >= height) {
            continue;
        }

        if (steep) {
            pixel(static_cast<int>(y), static_cast<int>(x), color);
        } else {
            pixel(static_cast<int>(x), static_cast<int>(y), color);
        }
    }
}

void Canvas::thickLine(long long x0, long long y0, long long x1, long long y1,
                       int thickness, Color color) {
    if (thickness < 1) {
        throw std::invalid_argument("Толщина линии должна быть не меньше 1");
    }
    if (thickness == 1) {
        lineBresenham(x0, y0, x1, y1, color);
        return;
    }

    if (x0 > x1 || (x0 == x1 && y0 > y1)) {
        std::swap(x0, x1);
        std::swap(y0, y1);
    }

    double dx = static_cast<double>(x1 - x0);
    double dy = static_cast<double>(y1 - y0);
    double length = std::hypot(dx, dy);
    double directionX = length == 0 ? 1 : dx / length;
    double directionY = length == 0 ? 0 : dy / length;
    double half = thickness / 2.0;
    double start = length == 0 ? -half : -0.5;
    double end = length == 0 ? half : length + 0.5;

    long long left = std::max(0LL, x0 - thickness);
    long long right = std::min<long long>(image.getWidth() - 1, x1 + thickness);
    long long top = std::max(0LL, std::min(y0, y1) - thickness);
    long long bottom = std::min<long long>(image.getHeight() - 1,
                                           std::max(y0, y1) + thickness);

    // проекции вдоль отрезка и на нормаль задают границы полосы
    for (long long y = top; y <= bottom; ++y) {
        for (long long x = left; x <= right; ++x) {
            double along = (x - x0) * directionX + (y - y0) * directionY;
            double across = (y - y0) * directionX - (x - x0) * directionY;
            if (along >= start && along < end && across >= -half && across < half) {
                pixel(static_cast<int>(x), static_cast<int>(y), color);
            }
        }
    }
}
