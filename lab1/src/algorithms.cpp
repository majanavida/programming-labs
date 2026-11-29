#include "algorithms.hpp"
#include "shapes.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <queue>
#include <stdexcept>
#include <vector>

void FloodFill::fill(Canvas& canvas, int seedX, int seedY,
                     Color replacement, float tolerance) {
    Image& image = canvas.getImage();
    int width = image.getWidth();
    int height = image.getHeight();
    if (seedX < 0 || seedY < 0 || seedX >= width || seedY >= height) {
        throw std::out_of_range("Точка заливки вне холста");
    }
    if (!std::isfinite(tolerance) || tolerance < 0) {
        throw std::invalid_argument("Допуск должен быть конечным неотрицательным числом");
    }

    Color target = image.at(seedX, seedY) * 255;
    float limitSquared = tolerance * tolerance;
    std::vector<bool> visited(static_cast<std::size_t>(width) * height);

    std::queue<Point> pending;
    pending.push({seedX, seedY});
    visited[static_cast<std::size_t>(seedY) * width + seedX] = true;
    image.at(seedX, seedY) = replacement;

    while (!pending.empty()) {
        Point current = pending.front();
        pending.pop();

        Point neighbors[] = {
            {current.x - 1, current.y},
            {current.x + 1, current.y},
            {current.x, current.y - 1},
            {current.x, current.y + 1}
        };

        for (Point neighbor : neighbors) {
            int x = neighbor.x;
            int y = neighbor.y;
            if (x < 0 || y < 0 || x >= width || y >= height) {
                continue;
            }

            std::size_t index = static_cast<std::size_t>(y) * width + x;
            if (visited[index]) {
                continue;
            }

            visited[index] = true;
            Color& pixel = image.at(x, y);
            float red = pixel.r * 255 - target.r;
            float green = pixel.g * 255 - target.g;
            float blue = pixel.b * 255 - target.b;
            if (red * red + green * green + blue * blue <= limitSquared) {
                pixel = replacement;
                pending.push(neighbor);
            }
        }
    }
}

TruchetTiling::TruchetTiling(int cols, int rows, Color c0, Color c1, int margin)
    : cols(cols), rows(rows), c0(c0), c1(c1), margin(margin) {
    if (cols < 1 || rows < 1 || margin < 0) {
        throw std::invalid_argument("Неверное число клеток или отступ");
    }
}

void TruchetTiling::draw(Canvas& canvas) const {
    int width = canvas.getImage().getWidth();
    int height = canvas.getImage().getHeight();
    if (margin > std::min(width, height) / 2) {
        throw std::invalid_argument("Отступ слишком большой для холста");
    }

    int side = std::min((width - 2 * margin) / cols, (height - 2 * margin) / rows);
    if (side < 2) {
        throw std::invalid_argument("Для узора нужны клетки не менее 2 пикселей");
    }

    int left = (width - cols * side) / 2;
    int top = (height - rows * side) / 2;
    float radius = (side - 1) / 2.0f;

    for (int row = 0; row < rows; ++row) {
        for (int col = 0; col < cols; ++col) {
            int x = left + col * side;
            int y = top + row * side;
            Color tileColor = (col % 2 == row % 2) ? c0 : c1;

            canvas.setPenColor(tileColor);
            for (int dy = 0; dy < side; ++dy) {
                for (int dx = 0; dx < side; ++dx) {
                    canvas.pixel(x + dx, y + dy);
                }
            }

            bool flipped = col % 2 != 0 && row % 2 != 0;
            Color arcColor = tileColor.lerp({1, 1, 1, 1}, 0.45f);
            int xDirection = flipped ? 1 : -1;
            int upperX = flipped ? x : x + side - 1;
            int lowerX = flipped ? x + side - 1 : x;
            arc(canvas, upperX, y, xDirection, 1, radius, arcColor);
            arc(canvas, lowerX, y + side - 1, -xDirection, -1, radius, arcColor);
        }
    }
}

void TruchetTiling::arc(Canvas& canvas, int x, int y, int xDirection,
                        int yDirection, float radius, Color color) const {
    // строим половину четверти окружности и отражаем её через диагональ
    float diagonal = radius / std::sqrt(2.0f);
    for (int offset = 0; offset <= diagonal; ++offset) {
        float distance = std::sqrt(radius * radius - offset * static_cast<float>(offset));
        int near = static_cast<int>(distance);
        float fraction = distance - near;

        canvas.pixel(x + xDirection * offset, y + yDirection * near,
                     color, 1 - fraction);
        canvas.pixel(x + xDirection * offset, y + yDirection * (near + 1),
                     color, fraction);
        if (near != offset) {
            canvas.pixel(x + xDirection * near, y + yDirection * offset,
                         color, 1 - fraction);
        }
        canvas.pixel(x + xDirection * (near + 1), y + yDirection * offset,
                     color, fraction);
    }
}
