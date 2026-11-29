#include "svg.hpp"

#include <algorithm>
#include <cmath>
#include <iostream>
#include <sstream>

namespace {
constexpr double maxNumber = 1e100;
constexpr double pi = 3.141592653589793;

struct EndOfInput {};

std::string readLine(const std::string& prompt) {
    std::cout << prompt;
    std::string line;
    if (!std::getline(std::cin, line)) {
        throw EndOfInput{};
    }

    size_t start = line.find_first_not_of(" \t\r");
    if (start == std::string::npos) {
        return "";
    }
    return line.substr(start, line.find_last_not_of(" \t\r") - start + 1);
}

template <typename T>
T readNumber(const std::string& prompt, T minimum, T maximum) {
    while (true) {
        std::istringstream input(readLine(prompt));
        T value;
        if (input >> value && (input >> std::ws).eof() && value >= minimum && value <= maximum) {
            return value;
        }
        std::cout << "Ошибка. Введите число от " << minimum << " до " << maximum << ".\n";
    }
}

double readPositive(const std::string& prompt) {
    return readNumber(prompt, 1e-100, maxNumber);
}

Point readPoint(const std::string& prompt) {
    while (true) {
        std::istringstream input(readLine(prompt));
        Point point;
        if (input >> point.x && (input.peek() == ' ' || input.peek() == '\t') &&
            input >> point.y && (input >> std::ws).eof() &&
            std::abs(point.x) <= maxNumber && std::abs(point.y) <= maxNumber) {
            return point;
        }
        std::cout << "Ошибка. Введите две конечные координаты через пробел.\n";
    }
}

std::string readColor(const std::string& prompt) {
    while (true) {
        std::string color = readLine(prompt);
        if (isColor(color)) {
            return color;
        }
        std::cout << "Ошибка. Введите #RGB, #RRGGBB, имя цвета, none или rgb(r,g,b).\n";
    }
}

std::string readStyle(const std::string& prompt, const std::vector<std::string>& options) {
    while (true) {
        std::string value = readLine(prompt);
        if (std::find(options.begin(), options.end(), value) != options.end()) {
            return value;
        }
        std::cout << "Ошибка. Выберите одно из указанных значений.\n";
    }
}

std::string readDashArray() {
    while (true) {
        std::string text = readLine("Штрихи (none или длины через пробел/запятую): ");
        if (text == "none") {
            return text;
        }

        std::istringstream input(text);
        double length;
        while (input >> length && length >= 0 && length <= maxNumber) {
            int separator = input.peek();
            input >> std::ws;
            if (input.eof()) {
                return text;
            }
            if (input.peek() == ',') {
                input.get();
            } else if (separator != ' ' && separator != '\t') {
                break;
            }
        }
        std::cout << "Ошибка. Введите неотрицательные длины штрихов или none.\n";
    }
}

Point readCanvas(SVGDocumentBuilder& builder) {
    double width = readPositive("Ширина холста: ");
    double height = readPositive("Высота холста: ");
    builder.setSize(width, height);
    builder.setViewBox({0, 0}, width, height);
    return {width, height};
}

SVGDocument rectangleScene() {
    SVGDocumentBuilder builder;
    readCanvas(builder);
    Point origin = readPoint("Начало viewBox (min-x min-y): ");
    double viewWidth = readPositive("Ширина viewBox: ");
    double viewHeight = readPositive("Высота viewBox: ");
    builder.setViewBox(origin, viewWidth, viewHeight);

    Point center = readPoint("Центр прямоугольника (cx cy): ");
    double width = readPositive("Ширина прямоугольника: ");
    double height = readPositive("Высота прямоугольника: ");
    double rx = readNumber("Радиус скругления rx: ", 0.0, width / 2);
    double ry = readNumber("Радиус скругления ry: ", 0.0, height / 2);
    double angle = readNumber("Угол поворота в градусах: ", -maxNumber, maxNumber);
    Point shift = readPoint("Сдвиг (dx dy): ");
    double sx = readPositive("Масштаб по x: ");
    double sy = readPositive("Масштаб по y: ");

    Point corner{center.x - width / 2, center.y - height / 2};
    auto rect = std::make_unique<Rect>(corner, width, height, rx, ry);
    rect->stroke = readColor("Цвет контура: ");
    rect->fill = readColor("Цвет заливки: ");
    rect->strokeWidth = readNumber("Толщина контура: ", 0.0, maxNumber);
    // переносы до и после масштаба удерживают центр на месте
    rect->transform = translate(shift) + ' ' + rotate(angle, center) + ' ' +
                      translate(center) + ' ' + scale(sx, sy) + ' ' +
                      translate({-center.x, -center.y});
    builder.add(std::move(rect));
    return builder.build();
}

SVGDocument groupScene() {
    SVGDocumentBuilder builder;
    Point canvas = readCanvas(builder);
    int levels = readNumber("Количество уровней (2–100): ", 2, 100);
    double stepScale = readPositive("Шаг масштабирования: ");
    Point stepShift = readPoint("Шаг сдвига (dx dy): ");
    Point shift = readPoint("Сдвиг главной группы (dx dy): ");
    double angle = readNumber("Поворот главной группы в градусах: ", -maxNumber, maxNumber);
    double radians = std::remainder(angle, 360.0) * pi / 180;
    double cosine = std::cos(radians);
    double sine = std::sin(radians);

    builder.addLinearGradient("square-gradient", {0, 0}, {1, 1},
                              {{0, "#194A66"}, {0.55, "#1DA89F"}, {1, "#87D9C0"}});
    builder.addRadialGradient("circle-gradient", {0.5, 0.5}, {0.35, 0.3}, 0.5,
                              {{0, "#FFF7DC"}, {0.55, "#FFAE50"}, {1, "#C64E24"}});

    double size = std::min(canvas.x, canvas.y) / 3;
    std::unique_ptr<Group> innerGroup;
    for (int level = levels; level >= 1; --level) {
        auto group = std::make_unique<Group>();
        group->id = "level-" + std::to_string(level);
        if (level == 1) {
            group->transform = matrix(cosine, sine, -sine, cosine, shift.x, shift.y).value();
            group->stroke = "#173747";
            group->strokeWidth = size * 0.012;
        } else {
            group->transform = translate(stepShift) + ' ' + scale(stepScale, stepScale);
        }

        auto square = std::make_unique<Rect>(Point{0, 0}, size, size);
        square->fill = "url(#square-gradient)";
        group->add(std::move(square));

        auto circle = std::make_unique<Circle>(Point{size * 0.36, size * 0.36}, size * 0.22);
        circle->fill = "url(#circle-gradient)";
        circle->opacity = 0.95;
        circle->transform = translate({size * 0.03, 0});
        group->add(std::move(circle));

        auto line = std::make_unique<Line>(Point{size * 0.16, size * 0.66},
                                          Point{size * 0.61, size * 0.66});
        line->stroke = "#D5F5EF";
        group->add(std::move(line));

        auto polyline = std::make_unique<Polyline>(std::vector<Point>{
            {size * 0.16, size * 0.83}, {size * 0.30, size * 0.74},
            {size * 0.42, size * 0.82}, {size * 0.61, size * 0.70}});
        polyline->fill = "none";
        polyline->stroke = "#D5F5EF";
        group->add(std::move(polyline));

        if (innerGroup) {
            group->add(std::move(innerGroup));
        }
        innerGroup = std::move(group);
    }

    builder.add(std::move(innerGroup));
    return builder.build();
}

SVGDocument pathScene() {
    SVGDocumentBuilder builder;
    readCanvas(builder);
    Point start = readPoint("Начало контура M (x y): ");
    Point lineEnd = readPoint("Конец прямой L (x y): ");
    Point control1 = readPoint("Первая управляющая точка C (x y): ");
    Point control2 = readPoint("Вторая управляющая точка C (x y): ");
    Point cubicEnd = readPoint("Конец кубической кривой C (x y): ");
    Point control = readPoint("Управляющая точка Q (x y): ");
    Point quadEnd = readPoint("Конец квадратичной кривой Q (x y): ");
    int closed = readNumber("Замкнуть контур (0 — нет, 1 — да): ", 0, 1);

    auto path = std::make_unique<Path>();
    path->moveTo(start).lineTo(lineEnd).cubicTo(control1, control2, cubicEnd).quadTo(control, quadEnd);
    if (closed == 1) {
        path->closePath();
    }
    path->fill = "none";
    path->stroke = readColor("Цвет контура: ");
    path->strokeWidth = readNumber("Толщина контура: ", 0.0, maxNumber);
    path->dashArray = readDashArray();
    path->lineCap = readStyle("Конец штриха (butt / round / square): ", {"butt", "round", "square"});
    path->lineJoin = readStyle("Соединение линий (miter / round / bevel): ", {"miter", "round", "bevel"});
    builder.add(std::move(path));
    return builder.build();
}

SVGDocument chessboardScene() {
    int rows = readNumber("Количество строк N (1–200): ", 1, 200);
    int columns = readNumber("Количество столбцов M (1–200): ", 1, 200);
    const double cellSize = 50;
    double compressedHeight = rows * cellSize * 0.5;
    double cosine = std::sqrt(0.5);
    double extent = (columns * cellSize + compressedHeight) * cosine;
    double margin = extent * 0.07 + 3;

    SVGDocumentBuilder builder;
    builder.setSize(640, 640);
    builder.setViewBox({0, 0}, extent + 2 * margin, extent + 2 * margin);

    Rect cellTemplate({0, 0}, cellSize, cellSize);
    cellTemplate.id = "cell_id";
    builder.addDefinition(cellTemplate);

    auto board = std::make_unique<Group>();
    board->id = "chessboard";
    board->stroke = "#475569";
    board->strokeWidth = 0.55;
    board->transform = translate({margin + compressedHeight * cosine, margin}) + ' ' +
                       rotate(45) + ' ' + scale(1, 0.5);

    auto light = std::make_unique<Group>();
    light->id = "light-cells";
    light->fill = "white";
    auto dark = std::make_unique<Group>();
    dark->id = "dark-cells";
    dark->fill = "black";

    for (int row = 0; row < rows; ++row) {
        for (int column = 0; column < columns; ++column) {
            Point corner{column * cellSize, row * cellSize};
            Point center{corner.x + cellSize / 2, corner.y + cellSize / 2};
            bool isLight = (row + column) % 2 == 0;
            auto cell = std::make_unique<Use>(cellTemplate.id, corner);
            cell->transform = rotate(isLight ? 90 : 180, center);
            if (isLight) {
                light->add(std::move(cell));
            } else {
                dark->add(std::move(cell));
            }
        }
    }

    board->add(std::move(light));
    board->add(std::move(dark));
    builder.add(std::move(board));
    return builder.build();
}

void saveDocument(const SVGDocument& document) {
    while (true) {
        std::string fileName = readLine("Имя выходного файла: ");
        if (!fileName.empty() && document.save(fileName)) {
            std::cout << "Файл сохранён: " << fileName << "\n";
            return;
        }
        std::cout << "Ошибка. Не удалось записать файл. Проверьте имя и путь.\n";
    }
}
}

int main() {
    try {
        while (true) {
            std::cout << "\n=== Генератор векторной графики SVG (C++17) ===\n"
                      << "1. Трансформируемый прямоугольник (Rect)\n"
                      << "2. Иерархическая группа вложенных объектов (Composite)\n"
                      << "3. Криволинейный контур Безье (Path)\n"
                      << "4. Вариант 2 — шахматная доска с <use>\n"
                      << "0. Выход\n";

            int choice = readNumber("Выберите пункт меню: ", 0, 4);
            try {
                switch (choice) {
                    case 0: return 0;
                    case 1: saveDocument(rectangleScene()); break;
                    case 2: saveDocument(groupScene()); break;
                    case 3: saveDocument(pathScene()); break;
                    case 4: saveDocument(chessboardScene()); break;
                }
            } catch (const char* message) {
                std::cout << "Ошибка. " << message << '\n';
            }
        }
    } catch (const EndOfInput&) {
        return 0;
    }
}
