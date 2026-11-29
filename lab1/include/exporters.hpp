#pragma once

#include "graphics.hpp"

#include <iosfwd>
#include <string>

class IPNMExporter {
public:
    virtual ~IPNMExporter() = default;
    virtual void write(std::ostream& out, const Image& image) const = 0;
};

class PpmExporter : public IPNMExporter {
public:
    void write(std::ostream& out, const Image& image) const override;
};

class PgmExporter : public IPNMExporter {
public:
    void write(std::ostream& out, const Image& image) const override;
};

void saveImage(const Canvas& canvas, const std::string& path, bool ppm);
