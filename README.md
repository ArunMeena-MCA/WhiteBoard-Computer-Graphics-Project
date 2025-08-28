# Professional Whiteboard Application
## Technical Documentation

## Table of Contents
1. [Project Overview](#project-overview)
2. [System Architecture](#system-architecture)
3. [Core Components](#core-components)
4. [Implementation Details](#implementation-details)
5. [User Interface Implementation](#user-interface-implementation)
6. [Drawing Engine](#drawing-engine)
7. [Event Handling](#event-handling)
8. [Data Management](#data-management)
9. [Performance Optimization](#performance-optimization)
10. [Build and Deployment](#build-and-deployment)
11. [Troubleshooting Guide](#troubleshooting-guide)

## Project Overview

### Purpose
The Professional Whiteboard is a high-performance drawing application designed for real-time digital sketching and annotation. Built with C++ and OpenGL, it provides a responsive and feature-rich environment for digital art creation.

### Key Technologies
- **Graphics**: OpenGL 3.3+
- **UI Framework**: Dear ImGui
- **Window Management**: GLFW
- **Build System**: CMake
- **Language**: C++17

## System Architecture

### High-Level Architecture
```
[User Input] → [Event Handler] → [Drawing Engine] → [Renderer]
     ↑              ↓               ↓                ↓
     └──────── [State Manager] ← [Shape Manager] → [OpenGL]
```

### File Structure
```
whiteboard_project/
├── src/
│   ├── whiteboard_main.cpp     # Application entry point and main loop
│   ├── whiteboard_drawing.cpp  # Drawing implementation
│   ├── whiteboard_types.h      # Data structures and enums
│   └── whiteboard_utils.cpp    # Utility functions
├── include/
│   ├── GL/                     # OpenGL headers
│   ├── GLFW/                   # GLFW headers
│   └── imgui/                  # ImGui headers
├── build/                      # Build artifacts
└── CMakeLists.txt             # Build configuration
```

## Core Components

### Data Structures
1. **Shape Class**
```cpp
struct Shape {
    std::vector<Point> points;      // Vector of points for freehand drawing
    DrawingTool tool;              // Current tool type
    float startX, startY;          // Starting coordinates
    float endX, endY;             // Ending coordinates
    float r, g, b, a;             // Color components (RGBA)
    float size;                   // Stroke/shape size
    bool filled;                  // Fill flag for shapes
    std::vector<float> extraPoints; // Additional points for complex shapes
    bool selected;                // Selection state
    float offsetX, offsetY;       // Movement offset
};
```

2. **Point Class**
```cpp
struct Point {
    float x, y;           // Position
    float r, g, b;       // Color
    float size;          // Point size
    float alpha;         // Transparency
    bool isEraser;       // Eraser flag
};
```

### State Management
```cpp
// Global State Variables
std::vector<Shape> shapes;                    // All shapes on canvas
std::vector<std::vector<Shape>> undoStack;    // Undo history
std::vector<std::vector<Shape>> redoStack;    // Redo history
std::deque<Point> smoothBuffer;               // Smoothing buffer

// Tool States
DrawingTool currentTool = DrawingTool::PEN;
float currentColor[4] = {0.0f, 0.0f, 0.0f, 1.0f};
float backgroundColor[4] = {1.0f, 1.0f, 1.0f, 1.0f};
```

## Implementation Details

### Drawing Engine Implementation

1. **Freehand Drawing**
```cpp
void handleFreehandDrawing(float x, float y) {
    if (!isDrawing) {
        // Start new shape
        Shape newShape;
        newShape.tool = currentTool;
        newShape.startX = x;
        newShape.startY = y;
        shapes.push_back(newShape);
        isDrawing = true;
    }
    
    // Add point to smooth buffer
    Point newPoint{x, y, currentColor[0], currentColor[1], currentColor[2], 
                  currentSize, currentColor[3], currentTool == DrawingTool::ERASER};
    smoothBuffer.push_back(newPoint);
    
    // Apply smoothing and add to shape
    if (smoothBuffer.size() > SMOOTH_FACTOR) {
        Point smoothedPoint = getSmoothPoint(smoothBuffer);
        shapes.back().points.push_back(smoothedPoint);
        smoothBuffer.pop_front();
    }
}
```

2. **Shape Drawing**
```cpp
void drawShape(const Shape& shape) {
    switch (shape.tool) {
        case DrawingTool::RECTANGLE:
        case DrawingTool::SQUARE: {
            float width = shape.endX - shape.startX;
            float height = shape.endY - shape.startY;
            
            if (shape.tool == DrawingTool::SQUARE) {
                float size = std::min(std::abs(width), std::abs(height));
                width = size * (width < 0 ? -1 : 1);
                height = size * (height < 0 ? -1 : 1);
            }

            if (shape.filled) {
                glBegin(GL_QUADS);
                glColor4f(shape.r, shape.g, shape.b, shape.a);
                glVertex2f(shape.startX, shape.startY);
                glVertex2f(shape.startX + width, shape.startY);
                glVertex2f(shape.startX + width, shape.startY + height);
                glVertex2f(shape.startX, shape.startY + height);
                glEnd();
            }
            
            glBegin(GL_LINE_LOOP);
            // ... border drawing code ...
            glEnd();
            break;
        }
        // ... other shape implementations ...
    }
}
```

### Point Smoothing Algorithm
```cpp
Point getSmoothPoint(const std::deque<Point>& buffer) {
    Point result{0};
    float totalWeight = 0;
    float weight = 1.0f;
    
    for (const auto& p : buffer) {
        result.x += p.x * weight;
        result.y += p.y * weight;
        totalWeight += weight;
        weight *= 0.5f;
    }
    
    result.x /= totalWeight;
    result.y /= totalWeight;
    result.r = buffer.back().r;
    result.g = buffer.back().g;
    result.b = buffer.back().b;
    result.size = buffer.back().size;
    result.alpha = buffer.back().alpha;
    
    return result;
}
```

### Event Handling System
```cpp
void handleMouseInput(GLFWwindow* window) {
    if (!io.WantCaptureMouse) {
        double mouseX, mouseY;
        glfwGetCursorPos(window, &mouseX, &mouseY);
        float x = (mouseX / width) * 2 - 1;
        float y = -((mouseY / height) * 2 - 1);

        if (glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS) {
            switch (currentTool) {
                case DrawingTool::PEN:
                case DrawingTool::BRUSH:
                case DrawingTool::MARKER:
                case DrawingTool::HIGHLIGHTER:
                case DrawingTool::ERASER:
                    handleFreehandDrawing(x, y);
                    break;
                    
                case DrawingTool::RECTANGLE:
                case DrawingTool::SQUARE:
                case DrawingTool::CIRCLE:
                case DrawingTool::ELLIPSE:
                    handleShapeDrawing(x, y);
                    break;
                    
                case DrawingTool::SELECT:
                    handleSelection(x, y);
                    break;
            }
        }
    }
}
```

## Performance Optimization

### Memory Management
1. **Vector Pre-allocation**
```cpp
// Pre-allocate memory for points
shape.points.reserve(estimated_points);

// Use shrink_to_fit() after drawing
shape.points.shrink_to_fit();
```

2. **Smooth Buffer Optimization**
```cpp
// Fixed-size deque for constant memory usage
std::deque<Point> smoothBuffer;
const size_t SMOOTH_BUFFER_SIZE = 12;
```

### Rendering Optimization
1. **OpenGL State Management**
```cpp
// Batch similar operations
void batchRender(const std::vector<Shape>& shapes) {
    // Group shapes by type
    std::vector<const Shape*> lines, rectangles, circles;
    for (const auto& shape : shapes) {
        switch (shape.tool) {
            case DrawingTool::LINE:
                lines.push_back(&shape);
                break;
            case DrawingTool::RECTANGLE:
            case DrawingTool::SQUARE:
                rectangles.push_back(&shape);
                break;
            // ... other cases
        }
    }
    
    // Render each group with minimal state changes
    renderLines(lines);
    renderRectangles(rectangles);
    renderCircles(circles);
}
```

## Build and Deployment

### CMake Configuration
```cmake
cmake_minimum_required(VERSION 3.10)
project(Whiteboard)

# Find required packages
find_package(OpenGL REQUIRED)
find_package(GLFW3 REQUIRED)

# Add source files
add_executable(whiteboard
    src/whiteboard_main.cpp
    src/whiteboard_drawing.cpp
    src/whiteboard_utils.cpp
)

# Link libraries
target_link_libraries(whiteboard
    OpenGL::GL
    glfw
    ${CMAKE_DL_LIBS}
)
```

### Build Instructions
1. **Windows (Visual Studio)**
```powershell
   mkdir build
   cd build
cmake -G "Visual Studio 16 2019" ..
   cmake --build . --config Release
   ```

2. **Linux/macOS**
```bash
   mkdir build
   cd build
   cmake ..
make -j4
```

## Troubleshooting Guide

### Common Issues and Solutions

1. **Performance Issues**
- Symptom: Slow drawing response
- Solution: 
  ```cpp
  // Reduce smooth buffer size
  const size_t SMOOTH_FACTOR = 8;  // Default: 12
  
  // Optimize point storage
  if (distance < 0.001f) continue;  // Skip close points
  ```

2. **Memory Issues**
- Symptom: Increasing memory usage
- Solution:
  ```cpp
  // Limit undo stack size
  const size_t MAX_UNDO_STATES = 50;
  if (undoStack.size() > MAX_UNDO_STATES) {
      undoStack.erase(undoStack.begin());
  }
  ```

3. **Drawing Artifacts**
- Symptom: Jagged lines
- Solution:
  ```cpp
  // Enable anti-aliasing
  glEnable(GL_LINE_SMOOTH);
  glEnable(GL_BLEND);
  glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
  ```

## Contributing Guidelines

### Code Style
```cpp
// Class names: PascalCase
class ShapeManager {};

// Function names: camelCase
void handleMouseInput();

// Constants: UPPER_CASE
const int MAX_SHAPES = 1000;

// Variables: camelCase
float strokeWidth = 2.0f;
```

### Documentation Format
```cpp
/**
 * @brief Handles the drawing of a shape
 * @param shape The shape to be drawn
 * @param context The current drawing context
 * @return true if drawing was successful
 */
bool drawShape(const Shape& shape, DrawContext& context);
```
