#include <algorithm>
#include <cmath>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

#pragma pack(push, 1)
struct WavHeader {
    char chunkId[4] = {'R', 'I', 'F', 'F'};
    uint32_t chunkSize;
    char format[4] = {'W', 'A', 'V', 'E'};
    char subchunk1Id[4] = {'f', 'm', 't', ' '};
    uint32_t subchunk1Size = 16;
    uint16_t audioFormat = 1;
    uint16_t numChannels = 1;
    uint32_t sampleRate;
    uint32_t byteRate;
    uint16_t blockAlign = 2;
    uint16_t bitsPerSample = 16;
    char subchunk2Id[4] = {'d', 'a', 't', 'a'};
    uint32_t subchunk2Size;
};
#pragma pack(pop)

static_assert(sizeof(WavHeader) == 44);

int16_t clamp(double value) {
    return static_cast<int16_t>(std::clamp(value, -32768.0, 32767.0));
}

bool write_wav(const std::string& path, const std::vector<int16_t>& data,
               uint32_t rate) {
    std::ofstream file(path, std::ios::binary);
    WavHeader header;
    header.sampleRate = rate;
    header.byteRate = rate * header.blockAlign;
    header.subchunk2Size = data.size() * sizeof(int16_t);
    header.chunkSize = 36 + header.subchunk2Size;

    file.write(reinterpret_cast<const char*>(&header), sizeof(header));
    file.write(reinterpret_cast<const char*>(data.data()), header.subchunk2Size);
    file.close();
    if (!file) {
        std::cerr << "Ошибка записи файла " << path << '\n';
        return false;
    }
    return true;
}

bool read_wav(const std::string& path, std::vector<int16_t>& data,
              uint32_t& rate) {
    std::ifstream file(path, std::ios::binary);
    WavHeader header;
    file.read(reinterpret_cast<char*>(&header), sizeof(header));

    if (!file || std::string(header.chunkId, 4) != "RIFF" ||
        std::string(header.format, 4) != "WAVE" ||
        std::string(header.subchunk1Id, 4) != "fmt " ||
        std::string(header.subchunk2Id, 4) != "data" ||
        header.subchunk1Size != 16 || header.audioFormat != 1 ||
        header.numChannels != 1 || header.bitsPerSample != 16 ||
        header.sampleRate == 0 || header.subchunk2Size % 2 != 0) {
        std::cerr << "Не удалось прочитать заголовок PCM 16-bit Mono: "
                  << path << '\n';
        return false;
    }

    rate = header.sampleRate;
    data.resize(header.subchunk2Size / sizeof(int16_t));
    if (!file.read(reinterpret_cast<char*>(data.data()), header.subchunk2Size)) {
        std::cerr << "Неполные аудиоданные в файле " << path << '\n';
        return false;
    }
    return true;
}

bool make_sine(const std::string& path, double freq, int seconds,
               double amp, uint32_t rate = 44100) {
    const double pi = std::acos(-1.0);
    std::vector<int16_t> data(rate * seconds);
    for (size_t i = 0; i < data.size(); ++i) {
        double phase = 2.0 * pi * freq * i / rate;
        data[i] = clamp(32767.0 * amp * std::sin(phase));
    }
    return write_wav(path, data, rate);
}

void change_volume(std::vector<int16_t>& data, double factor) {
    for (int16_t& sample : data) {
        sample = clamp(sample * factor);
    }
}

std::pair<std::vector<int16_t>, uint32_t> decimate(
    const std::vector<int16_t>& data, uint32_t rate, int N) {
    std::vector<int16_t> new_data;
    for (size_t i = 0; i < data.size(); i += N) {
        new_data.push_back(data[i]);
    }
    return {new_data, rate / N};
}

int main() {
    if (!make_sine("input.wav", 440.0, 3, 0.5) ||
        !make_sine("clipping.wav", 440.0, 3, 2.0)) {
        return 1;
    }

    std::vector<int16_t> data;
    uint32_t rate;
    if (!read_wav("input.wav", data, rate)) {
        return 1;
    }

    change_volume(data, 0.5);
    if (!write_wav("volume.wav", data, rate)) {
        return 1;
    }

    auto [result, new_rate] = decimate(data, rate, 4);
    if (!write_wav("output.wav", result, new_rate)) {
        return 1;
    }

    std::cout << "input.wav: " << data.size() << " семплов, " << rate << " Гц\n";
    std::cout << "output.wav: " << result.size() << " семплов, "
              << new_rate << " Гц\n";
    return 0;
}
