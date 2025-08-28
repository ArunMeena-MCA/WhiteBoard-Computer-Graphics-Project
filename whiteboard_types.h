#pragma once

#include <vector>
#include <string>
#include <deque>

enum class DrawingTool {
    PEN,
    BRUSH,
    MARKER,
    HIGHLIGHTER,
    ERASER,
    LINE,
    RECTANGLE,
    SQUARE,
    CIRCLE,
    ELLIPSE,
    TRIANGLE,
    POLYGON,
    FILL_BUCKET,
    SELECT
};

struct Point {
    float x, y;
    float r, g, b;
    float size;
    float alpha;
    bool isEraser;
};

struct Shape {
    std::vector<Point> points;
    DrawingTool tool;
    float startX, startY;
    float endX, endY;
    float r, g, b, a;
    float size;
    bool filled;
    std::vector<float> extraPoints;
    std::string text;
    bool selected;
    float offsetX, offsetY;
};

// Global constants
const int SMOOTH_FACTOR = 12;
const int MAX_UNDO_STATES = 50; 