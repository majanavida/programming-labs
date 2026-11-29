#include "algorithms.hpp"
#include "exporters.hpp"
#include "shapes.hpp"

#include <algorithm>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

std::string readLine(const std::string& prompt) {
    std::cout << prompt;

    std::string line;
    if (!std::getline(std::cin, line)) {
        throw std::runtime_error("Ввод завершен");
    }
    return line;
}

int readInt(const std::string& prompt) {
    std::istringstream input(readLine(prompt));
    int value;
    char extra;

    if (!(input >> value) || (input >> extra)) {
        throw std::invalid_argument("Введите целое число");
    }
    return value;
}

float readFloat(const std::string& prompt) {
    std::istringstream input(readLine(prompt));
    float value;
    char extra;

    if (!(input >> value) || (input >> extra)) {
        throw std::invalid_argument("Введите число");
    }
    return value;
}

Color readColor(const std::string& prompt) {
    std::istringstream input(readLine(prompt));
    int red;
    int green;
    int blue;
    char extra;

    if (!(input >> red >> green >> blue) || (input >> extra)) {
        throw std::invalid_argument("Введите три числа RGB");
    }
    return Color::fromBytes(red, green, blue);
}

void exportChoice(const Canvas& canvas) {
    int format = readInt("Формат файла (1 - PPM P3, 2 - PGM P2): ");
    if (format != 1 && format != 2) {
        throw std::invalid_argument("Выберите формат 1 или 2");
    }

    std::string path = readLine("Имя файла: ");
    if (path.empty()) {
        throw std::invalid_argument("Имя файла не должно быть пустым");
    }

    saveImage(canvas, path, format == 1);
    std::cout << "Файл сохранен: " << path << '\n';
}

Canvas demoRectangles(int width, int height) {
    Canvas canvas(width, height);
    canvas.clear(Color::fromBytes(24, 28, 40));

    Rectangle rectangle(width / 2, height / 2, width * 2 / 3, height / 2,
                        Color::fromBytes(255, 210, 70),
                        Color::fromBytes(60, 110, 170), 3, true);
    rectangle.draw(canvas);

    NestedSquares squares(width / 2, height / 2, std::min(width, height) / 2,
                          5, 8, Color::fromBytes(255, 70, 70),
                          Color::fromBytes(70, 240, 170));
    squares.draw(canvas);
    return canvas;
}

Canvas demoLines(int width, int height) {
    Canvas canvas(width, height);
    canvas.clear(Color::fromBytes(20, 20, 30));

    LineSegment smoothLine(width / 10, height / 5, width * 9 / 10,
                           height * 4 / 5, Color::fromBytes(255, 128, 0), true, 1);
    smoothLine.draw(canvas);
    canvas.thickLine(width / 10, height * 4 / 5, width * 9 / 10,
                     height / 5, 9, Color::fromBytes(70, 180, 255));
    return canvas;
}

Canvas demoFill(int width, int height) {
    Canvas canvas(width, height);
    canvas.clear(Color::fromBytes(28, 28, 40));

    Polygon polygon({{width / 2, height / 6},
                     {width * 5 / 6, height / 2},
                     {width / 2, height * 5 / 6},
                     {width / 6, height / 2}},
                    Color::fromBytes(240, 220, 120));
    polygon.draw(canvas);
    FloodFill::fill(canvas, width / 2, height / 2,
                    Color::fromBytes(70, 130, 210), 0);
    return canvas;
}

Canvas demoTruchet(int width, int height) {
    Canvas canvas(width, height);
    TruchetTiling pattern(8, 8, Color::fromBytes(35, 55, 90),
                          Color::fromBytes(55, 80, 120));
    pattern.draw(canvas);
    return canvas;
}

void rectangleInput(Canvas& canvas) {
    canvas.clear(readColor("Цвет фона RGB: "));

    int centerX = readInt("cx: ");
    int centerY = readInt("cy: ");
    int rectangleWidth = readInt("Ширина: ");
    int rectangleHeight = readInt("Высота: ");
    Color outline = readColor("Цвет контура RGB: ");
    Color fill = readColor("Цвет заливки RGB: ");
    int thickness = readInt("Толщина контура: ");
    int isFilled = readInt("Заливать? (1/0): ");

    if (isFilled != 0 && isFilled != 1) {
        throw std::invalid_argument("Введите 1 или 0");
    }

    Rectangle rectangle(centerX, centerY, rectangleWidth, rectangleHeight,
                        outline, fill, thickness, isFilled == 1);
    rectangle.draw(canvas);

    int side = readInt("Сторона квадратов: ");
    int count = readInt("Количество квадратов: ");
    int step = readInt("Шаг уменьшения: ");
    Color start = readColor("Начальный цвет RGB: ");
    Color end = readColor("Конечный цвет RGB: ");

    NestedSquares squares(centerX, centerY, side, count, step, start, end);
    squares.draw(canvas);
}

void lineInput(Canvas& canvas) {
    canvas.clear(readColor("Цвет фона RGB: "));

    int x0 = readInt("x0: ");
    int y0 = readInt("y0: ");
    int x1 = readInt("x1: ");
    int y1 = readInt("y1: ");
    int algorithm = readInt("Алгоритм (1 - Ву, 2 - Брезенхем): ");

    if (algorithm != 1 && algorithm != 2) {
        throw std::invalid_argument("Выберите 1 или 2");
    }

    Color color = readColor("Цвет линии RGB: ");
    int thickness = algorithm == 2 ? readInt("Толщина: ") : 1;
    LineSegment line(x0, y0, x1, y1, color, algorithm == 1, thickness);
    line.draw(canvas);
}

void fillInput(Canvas& canvas) {
    canvas.clear(readColor("Цвет фона RGB: "));

    int count = readInt("Количество вершин (не менее 3): ");
    if (count < 3) {
        throw std::invalid_argument("Укажите не менее 3 вершин");
    }

    std::vector<Point> points;
    for (int i = 0; i < count; ++i) {
        int x = readInt("x вершины: ");
        int y = readInt("y вершины: ");
        points.push_back({x, y});
    }

    Color outline = readColor("Цвет контура RGB: ");
    Polygon polygon(std::move(points), outline);
    polygon.draw(canvas);

    int seedX = readInt("x затравки: ");
    int seedY = readInt("y затравки: ");
    Color fill = readColor("Цвет заливки RGB: ");
    float tolerance = readFloat("Допуск цвета (0..441): ");
    FloodFill::fill(canvas, seedX, seedY, fill, tolerance);
}

void truchetInput(Canvas& canvas) {
    int cols = readInt("Клеток по X: ");
    int rows = readInt("Клеток по Y: ");
    Color c0 = readColor("Цвет C0 RGB: ");
    Color c1 = readColor("Цвет C1 RGB: ");
    int margin = readInt("Отступ от края (не меньше 0): ");

    TruchetTiling pattern(cols, rows, c0, c1, margin);
    pattern.draw(canvas);
}

void saveSample(const std::string& name, const Canvas& canvas) {
    std::string path = "samples/" + name;
    saveImage(canvas, path + ".ppm", true);
    saveImage(canvas, path + ".pgm", false);
}

void generateSamples() {
    const int size = 256;
    saveSample("rectangles", demoRectangles(size, size));
    saveSample("lines", demoLines(size, size));
    saveSample("flood_fill", demoFill(size, size));
    saveSample("truchet", demoTruchet(size, size));
}

int main(int argc, char* argv[]) {
    try {
        if (argc == 2 && std::string(argv[1]) == "--samples") {
            generateSamples();
            return 0;
        }

        while (true) {
            std::cout << "\n=== Графический генератор Netpbm ===\n"
                      << "1. Прямоугольник и вложенные квадраты\n"
                      << "2. Отрезок Ву и толстая линия\n"
                      << "3. Многоугольник и Flood Fill\n"
                      << "4. Доска с узорами Трюше (вариант 2)\n"
                      << "0. Выход\n";

            try {
                int choice = readInt("Выберите пункт: ");
                if (choice == 0) {
                    break;
                }

                if (choice < 1 || choice > 4) {
                    throw std::invalid_argument("Нет такого пункта меню");
                }

                int width = readInt("Ширина холста: ");
                int height = readInt("Высота холста: ");
                Canvas canvas(width, height);

                if (choice == 1) {
                    rectangleInput(canvas);
                } else if (choice == 2) {
                    lineInput(canvas);
                } else if (choice == 3) {
                    fillInput(canvas);
                } else {
                    truchetInput(canvas);
                }

                exportChoice(canvas);
            } catch (const std::exception& error) {
                if (std::cin.fail()) {
                    break;
                }
                std::cout << "Ошибка: " << error.what() << '\n';
            }
        }
    } catch (const std::exception& error) {
        std::cerr << "Ошибка: " << error.what() << '\n';
        return 1;
    }

    return 0;
}
