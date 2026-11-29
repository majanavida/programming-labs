#include "shapes.hpp"

#include <algorithm>
#include <cstddef>
#include <stdexcept>
#include <utility>

Rectangle::Rectangle(int cx, int cy, int width, int height, Color outline,
                     Color fill, int thickness, bool filled)
    : cx(cx), cy(cy), w(width), h(height), outline(outline), fill(fill),
      thickness(thickness), filled(filled) {
    if (w < 1 || h < 1 || thickness < 1) {
        throw std::invalid_argument("Размеры и толщина должны быть положительными");
    }
}

void Rectangle::draw(Canvas& canvas) const {
    long long left = static_cast<long long>(cx) - w / 2;
    long long right = left + w - 1;
    long long top = static_cast<long long>(cy) - h / 2;
    long long bottom = top + h - 1;

    if (filled) {
        const Image& image = canvas.getImage();
        long long lastX = std::min<long long>(right, image.getWidth() - 1);
        long long lastY = std::min<long long>(bottom, image.getHeight() - 1);

        for (long long y = std::max(0LL, top); y <= lastY; ++y) {
            for (long long x = std::max(0LL, left); x <= lastX; ++x) {
                canvas.pixel(static_cast<int>(x), static_cast<int>(y), fill);
            }
        }
    }

    canvas.thickLine(left, top, right, top, thickness, outline);
    canvas.thickLine(right, top, right, bottom, thickness, outline);
    canvas.thickLine(right, bottom, left, bottom, thickness, outline);
    canvas.thickLine(left, bottom, left, top, thickness, outline);
}

NestedSquares::NestedSquares(int cx, int cy, int side, int count, int step,
                             Color start, Color end)
    : cx(cx), cy(cy), side(side), count(count), step(step),
      start(start), end(end) {
    if (side < 1 || count < 1 || step < 0) {
        throw std::invalid_argument("Неверные параметры квадратов");
    }
}

void NestedSquares::draw(Canvas& canvas) const {
    long long currentSide = side;
    for (int i = 0; i < count && currentSide > 0; ++i) {
        float t = count == 1 ? 0 : static_cast<float>(i) / (count - 1);
        Color color = start.lerp(end, t);
        int size = static_cast<int>(currentSide);
        Rectangle square(cx, cy, size, size, color, {}, 1, false);
        square.draw(canvas);
        currentSide -= 2LL * step;
    }
}

LineSegment::LineSegment(int x0, int y0, int x1, int y1, Color color,
                         bool antialias, int thickness)
    : x0(x0), y0(y0), x1(x1), y1(y1), color(color),
      antialias(antialias), thickness(thickness) {
}

void LineSegment::draw(Canvas& canvas) const {
    if (antialias) {
        canvas.lineWu(x0, y0, x1, y1, color);
    } else {
        canvas.thickLine(x0, y0, x1, y1, thickness, color);
    }
}

Polygon::Polygon(std::vector<Point> points, Color color)
    : points(std::move(points)), color(color) {
}

void Polygon::draw(Canvas& canvas) const {
    if (points.size() < 3) {
        throw std::invalid_argument("У многоугольника должно быть хотя бы 3 точки");
    }

    for (std::size_t i = 0; i < points.size(); ++i) {
        const Point& current = points[i];
        const Point& next = points[(i + 1) % points.size()];
        canvas.thickLine(current.x, current.y, next.x, next.y, 1, color);
    }
}
