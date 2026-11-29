#pragma once

#include "graphics.hpp"

class FloodFill {
public:
    static void fill(Canvas& canvas, int x, int y, Color replacement,
                     float tolerance);
};

class TruchetTiling {
public:
    TruchetTiling(int cols, int rows, Color c0, Color c1, int margin = 0);
    void draw(Canvas& canvas) const;

private:
    void arc(Canvas& canvas, int x, int y, int xDirection, int yDirection,
             float radius, Color color) const;

    int cols;
    int rows;
    Color c0;
    Color c1;
    int margin;
};
