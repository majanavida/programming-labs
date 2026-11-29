#pragma once

#include "graphics.hpp"

#include <vector>

class IShape {
public:
    virtual ~IShape() = default;
    virtual void draw(Canvas& canvas) const = 0;
};

class Rectangle : public IShape {
public:
    Rectangle(int cx, int cy, int w, int h, Color outline, Color fill,
              int thickness, bool filled);
    void draw(Canvas& canvas) const override;

private:
    int cx;
    int cy;
    int w;
    int h;
    Color outline;
    Color fill;
    int thickness;
    bool filled;
};

class NestedSquares : public IShape {
public:
    NestedSquares(int cx, int cy, int side, int count, int step,
                  Color start, Color end);
    void draw(Canvas& canvas) const override;

private:
    int cx;
    int cy;
    int side;
    int count;
    int step;
    Color start;
    Color end;
};

class LineSegment : public IShape {
public:
    LineSegment(int x0, int y0, int x1, int y1, Color color,
                bool antialias, int thickness);
    void draw(Canvas& canvas) const override;

private:
    int x0;
    int y0;
    int x1;
    int y1;
    Color color;
    bool antialias;
    int thickness;
};

struct Point {
    int x;
    int y;
};

class Polygon : public IShape {
public:
    Polygon(std::vector<Point> points, Color color);
    void draw(Canvas& canvas) const override;

private:
    std::vector<Point> points;
    Color color;
};
