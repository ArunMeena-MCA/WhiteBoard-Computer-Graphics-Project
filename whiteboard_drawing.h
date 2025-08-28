#pragma once

#include "whiteboard_types.h"
#include <GL/glew.h>
#include <GLFW/glfw3.h>

// Drawing functions
void drawShape(const Shape& shape);
void renderShapes(const std::vector<Shape>& shapes);
void drawGrid(int width, int height, float gridSize);
void floodFill(int x, int y, float targetR, float targetG, float targetB,
               float newR, float newG, float newB, float tolerance);

// Shape manipulation
void moveShape(Shape& shape, float dx, float dy);
bool isPointInShape(const Shape& shape, float x, float y);
std::vector<Point> interpolatePoints(const Point& p1, const Point& p2, int steps);
Point getSmoothPoint(const std::deque<Point>& smoothBuffer);

// File operations
bool saveCanvasAsImage(const std::string& filename);
std::string generateTimestampFilename(); 