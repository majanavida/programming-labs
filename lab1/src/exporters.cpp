#include "exporters.hpp"

#include <algorithm>
#include <fstream>
#include <ostream>
#include <stdexcept>
#include <string>

namespace {

void writeValue(std::ostream& output, int value, int& lineLength) {
    std::string token = std::to_string(value);
    int tokenLength = static_cast<int>(token.size());

    if (lineLength + 1 + tokenLength > 70) {
        output << '\n';
        lineLength = 0;
    }
    if (lineLength > 0) {
        output << ' ';
        ++lineLength;
    }
    output << token;
    lineLength += tokenLength;
}

int toByte(float channel) {
    return static_cast<int>(std::clamp(channel, 0.0f, 1.0f) * 255);
}

}

void PpmExporter::write(std::ostream& output, const Image& image) const {
    output << "P3\n" << image.getWidth() << ' ' << image.getHeight() << "\n255\n";
    int lineLength = 0;

    for (int y = 0; y < image.getHeight(); ++y) {
        for (int x = 0; x < image.getWidth(); ++x) {
            const Color& color = image.at(x, y);
            writeValue(output, toByte(color.r), lineLength);
            writeValue(output, toByte(color.g), lineLength);
            writeValue(output, toByte(color.b), lineLength);
        }
    }
    output << '\n';
}

void PgmExporter::write(std::ostream& output, const Image& image) const {
    output << "P2\n" << image.getWidth() << ' ' << image.getHeight() << "\n255\n";
    int lineLength = 0;

    for (int y = 0; y < image.getHeight(); ++y) {
        for (int x = 0; x < image.getWidth(); ++x) {
            writeValue(output, image.at(x, y).gray(), lineLength);
        }
    }
    output << '\n';
}

void saveImage(const Canvas& canvas, const std::string& path, bool ppm) {
    std::ofstream file(path);
    if (!file) {
        throw std::runtime_error("Не удалось открыть файл: " + path);
    }

    PpmExporter ppmExporter;
    PgmExporter pgmExporter;
    const IPNMExporter& exporter = ppm
        ? static_cast<const IPNMExporter&>(ppmExporter)
        : pgmExporter;
    exporter.write(file, canvas.getImage());

    file.close();
    if (!file) {
        throw std::runtime_error("Ошибка записи файла: " + path);
    }
}
