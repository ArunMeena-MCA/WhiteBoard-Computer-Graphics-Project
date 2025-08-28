#include "whiteboard_drawing.h"
#include <cmath>
#include <queue>
#include <ctime>
#include <sstream>
#include <iomanip>
#include <fstream>
#include <imgui.h>

void drawShape(const Shape& shape) {
    if (shape.points.empty() && shape.tool <= DrawingTool::ERASER) return;

    glLineWidth(shape.size);
    
    // Draw selection highlight only for selected shapes and non-drawing tools
    if (shape.selected && shape.tool > DrawingTool::ERASER) {
        glLineWidth(2.0f);
        glColor4f(0.0f, 0.5f, 1.0f, 1.0f);
        float padding = 0.02f;
        
        if (shape.tool == DrawingTool::POLYGON) {
            // For polygon, draw a bounding box around all points
            float minX = shape.points[0].x;
            float maxX = shape.points[0].x;
            float minY = shape.points[0].y;
            float maxY = shape.points[0].y;
            
            for (const auto& p : shape.points) {
                minX = std::min(minX, p.x);
                maxX = std::max(maxX, p.x);
                minY = std::min(minY, p.y);
                maxY = std::max(maxY, p.y);
            }
            
            glBegin(GL_LINE_LOOP);
            glVertex2f(minX - padding, minY - padding);
            glVertex2f(maxX + padding, minY - padding);
            glVertex2f(maxX + padding, maxY + padding);
            glVertex2f(minX - padding, maxY + padding);
            glEnd();
        } else {
            glBegin(GL_LINE_LOOP);
            glVertex2f(std::min(shape.startX, shape.endX) - padding, 
                      std::min(shape.startY, shape.endY) - padding);
            glVertex2f(std::max(shape.startX, shape.endX) + padding, 
                      std::min(shape.startY, shape.endY) - padding);
            glVertex2f(std::max(shape.startX, shape.endX) + padding, 
                      std::max(shape.startY, shape.endY) + padding);
            glVertex2f(std::min(shape.startX, shape.endX) - padding, 
                      std::max(shape.startY, shape.endY) + padding);
            glEnd();
        }
    }

    switch (shape.tool) {
        case DrawingTool::POLYGON: {
            glColor4f(shape.r, shape.g, shape.b, shape.a);
            
            if (shape.filled) {
                glBegin(GL_POLYGON);
                for (const auto& p : shape.points) {
                    glVertex2f(p.x, p.y);
                }
                glEnd();
            }
            
            glBegin(GL_LINE_LOOP);
            for (const auto& p : shape.points) {
                glVertex2f(p.x, p.y);
            }
            glEnd();
            break;
        }
        
        case DrawingTool::PEN:
        case DrawingTool::BRUSH:
        case DrawingTool::MARKER:
        case DrawingTool::HIGHLIGHTER:
        case DrawingTool::ERASER: {
            if (shape.tool == DrawingTool::ERASER) {
                glColor4f(1.0f, 1.0f, 1.0f, 1.0f);
            } else {
                glColor4f(shape.r, shape.g, shape.b, shape.a);
            }
            
            glEnable(GL_BLEND);
            glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
            
            if (!shape.points.empty()) {
                // Enable anti-aliasing for smoother lines
                glEnable(GL_LINE_SMOOTH);
                glEnable(GL_POINT_SMOOTH);
                
                // Draw lines between points with anti-aliasing
                glLineWidth(shape.size);
                glBegin(GL_LINE_STRIP);
                for (const auto& p : shape.points) {
                    if (shape.tool == DrawingTool::ERASER) {
                        glColor4f(1.0f, 1.0f, 1.0f, 1.0f);
                    } else {
                        glColor4f(p.r, p.g, p.b, p.alpha);
                    }
                    glVertex2f(p.x, p.y);
                }
                glEnd();
                
                // Draw points with anti-aliasing for smoother appearance
                glPointSize(shape.size);
                glBegin(GL_POINTS);
                for (const auto& p : shape.points) {
                    if (shape.tool == DrawingTool::ERASER) {
                        glColor4f(1.0f, 1.0f, 1.0f, 1.0f);
                    } else {
                        glColor4f(p.r, p.g, p.b, p.alpha);
                    }
                    glVertex2f(p.x, p.y);
                }
                glEnd();
                
                glDisable(GL_LINE_SMOOTH);
                glDisable(GL_POINT_SMOOTH);
            }
            break;
        }

        case DrawingTool::LINE:
            glBegin(GL_LINES);
            glColor4f(shape.r, shape.g, shape.b, shape.a);
            glVertex2f(shape.startX, shape.startY);
            glVertex2f(shape.endX, shape.endY);
            glEnd();
            break;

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
            glColor4f(shape.r, shape.g, shape.b, shape.a);
            glVertex2f(shape.startX, shape.startY);
            glVertex2f(shape.startX + width, shape.startY);
            glVertex2f(shape.startX + width, shape.startY + height);
            glVertex2f(shape.startX, shape.startY + height);
            glEnd();
            break;
        }

        case DrawingTool::CIRCLE:
        case DrawingTool::ELLIPSE: {
            float radiusX = std::abs(shape.endX - shape.startX);
            float radiusY = shape.tool == DrawingTool::CIRCLE ? radiusX : std::abs(shape.endY - shape.startY);
            
            if (shape.filled) {
                glBegin(GL_TRIANGLE_FAN);
                glColor4f(shape.r, shape.g, shape.b, shape.a);
                glVertex2f(shape.startX, shape.startY); // Center
                for (int i = 0; i <= 360; i++) {
                    float angle = i * 3.14159f / 180.0f;
                    glVertex2f(shape.startX + cos(angle) * radiusX,
                             shape.startY + sin(angle) * radiusY);
                }
                glEnd();
            }
            
            glBegin(GL_LINE_LOOP);
            glColor4f(shape.r, shape.g, shape.b, shape.a);
            for (int i = 0; i < 360; i++) {
                float angle = i * 3.14159f / 180.0f;
                glVertex2f(shape.startX + cos(angle) * radiusX,
                         shape.startY + sin(angle) * radiusY);
            }
            glEnd();
            break;
        }

        case DrawingTool::TRIANGLE: {
            float dx = shape.endX - shape.startX;
            float dy = shape.endY - shape.startY;
            
            if (shape.filled) {
                glBegin(GL_TRIANGLES);
                glColor4f(shape.r, shape.g, shape.b, shape.a);
                glVertex2f(shape.startX, shape.startY);
                glVertex2f(shape.endX, shape.endY);
                glVertex2f(shape.startX - dx, shape.endY);
                glEnd();
            }
            
            glBegin(GL_LINE_LOOP);
            glColor4f(shape.r, shape.g, shape.b, shape.a);
            glVertex2f(shape.startX, shape.startY);
            glVertex2f(shape.endX, shape.endY);
            glVertex2f(shape.startX - dx, shape.endY);
            glEnd();
            break;
        }
    }
}

void renderShapes(const std::vector<Shape>& shapes) {
    for (const auto& shape : shapes) {
        drawShape(shape);
    }
}

void drawGrid(int width, int height, float gridSize) {
    glLineWidth(1.0f);
    glColor4f(0.8f, 0.8f, 0.8f, 0.3f);
    glBegin(GL_LINES);
    
    for (float x = 0; x < width; x += gridSize) {
        float normalizedX = (x / width) * 2 - 1;
        glVertex2f(normalizedX, -1.0f);
        glVertex2f(normalizedX, 1.0f);
    }
    
    for (float y = 0; y < height; y += gridSize) {
        float normalizedY = -(y / height) * 2 + 1;
        glVertex2f(-1.0f, normalizedY);
        glVertex2f(1.0f, normalizedY);
    }
    
    glEnd();
}

void floodFill(int x, int y, float targetR, float targetG, float targetB,
               float newR, float newG, float newB, float tolerance) {
    int width, height;
    GLFWwindow* window = glfwGetCurrentContext();
    glfwGetFramebufferSize(window, &width, &height);
    
    // Save current OpenGL state
    GLint viewport[4];
    glGetIntegerv(GL_VIEWPORT, viewport);
    
    // Set up for pixel reading
    glViewport(0, 0, width, height);
    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    glOrtho(0, width, 0, height, -1, 1);
    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();
    
    // Read pixels
    std::vector<unsigned char> buffer(width * height * 4);
    glReadPixels(0, 0, width, height, GL_RGBA, GL_UNSIGNED_BYTE, buffer.data());
    
    // Restore OpenGL state
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);
    glPopMatrix();
    glViewport(viewport[0], viewport[1], viewport[2], viewport[3]);
    
    // Flip Y coordinate since OpenGL and screen coordinates are different
    y = height - y;
    
    std::queue<std::pair<int, int>> pixels;
    pixels.push({x, y});
    
    while (!pixels.empty()) {
        auto [px, py] = pixels.front();
        pixels.pop();
        
        if (px < 0 || px >= width || py < 0 || py >= height) continue;
        
        int idx = (py * width + px) * 4;
        float r = buffer[idx] / 255.0f;
        float g = buffer[idx + 1] / 255.0f;
        float b = buffer[idx + 2] / 255.0f;
        
        if (std::abs(r - targetR) <= tolerance &&
            std::abs(g - targetG) <= tolerance &&
            std::abs(b - targetB) <= tolerance) {
            
            buffer[idx] = static_cast<unsigned char>(newR * 255);
            buffer[idx + 1] = static_cast<unsigned char>(newG * 255);
            buffer[idx + 2] = static_cast<unsigned char>(newB * 255);
            buffer[idx + 3] = 255; // Full opacity
            
            pixels.push({px + 1, py});
            pixels.push({px - 1, py});
            pixels.push({px, py + 1});
            pixels.push({px, py - 1});
        }
    }
    
    // Set up for pixel drawing
    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    glOrtho(0, width, 0, height, -1, 1);
    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();
    
    // Draw the modified pixels
    glRasterPos2i(0, 0);
    glDrawPixels(width, height, GL_RGBA, GL_UNSIGNED_BYTE, buffer.data());
    
    // Restore OpenGL state
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);
    glPopMatrix();
    glViewport(viewport[0], viewport[1], viewport[2], viewport[3]);
}

void moveShape(Shape& shape, float dx, float dy) {
    shape.startX += dx;
    shape.startY += dy;
    shape.endX += dx;
    shape.endY += dy;
    
    for (auto& point : shape.points) {
        point.x += dx;
        point.y += dy;
    }
    
    for (size_t i = 0; i < shape.extraPoints.size(); i += 2) {
        shape.extraPoints[i] += dx;
        shape.extraPoints[i + 1] += dy;
    }
}

bool isPointInShape(const Shape& shape, float x, float y) {
    switch (shape.tool) {
        case DrawingTool::RECTANGLE:
        case DrawingTool::SQUARE: {
            float minX = std::min(shape.startX, shape.endX);
            float maxX = std::max(shape.startX, shape.endX);
            float minY = std::min(shape.startY, shape.endY);
            float maxY = std::max(shape.startY, shape.endY);
            return x >= minX && x <= maxX && y >= minY && y <= maxY;
        }
        case DrawingTool::CIRCLE:
        case DrawingTool::ELLIPSE: {
            float radiusX = std::abs(shape.endX - shape.startX);
            float radiusY = shape.tool == DrawingTool::CIRCLE ? radiusX : std::abs(shape.endY - shape.startY);
            float dx = (x - shape.startX) / radiusX;
            float dy = (y - shape.startY) / radiusY;
            return (dx * dx + dy * dy) <= 1.0f;
        }
        default:
            // For other shapes, check if point is near any vertex or line
            if (shape.points.empty()) {
                return false;
            }
            
            // Check distance to points
            for (const auto& p : shape.points) {
                float dx = x - p.x;
                float dy = y - p.y;
                if (dx * dx + dy * dy <= (p.size * p.size)) {
                    return true;
                }
            }
            
            // Check distance to lines between points
            for (size_t i = 1; i < shape.points.size(); ++i) {
                const Point& p1 = shape.points[i - 1];
                const Point& p2 = shape.points[i];
                
                float lineLength = std::sqrt(std::pow(p2.x - p1.x, 2) + std::pow(p2.y - p1.y, 2));
                if (lineLength < 0.0001f) continue;
                
                float t = ((x - p1.x) * (p2.x - p1.x) + (y - p1.y) * (p2.y - p1.y)) / (lineLength * lineLength);
                if (t < 0.0f || t > 1.0f) continue;
                
                float projX = p1.x + t * (p2.x - p1.x);
                float projY = p1.y + t * (p2.y - p1.y);
                float distSq = std::pow(x - projX, 2) + std::pow(y - projY, 2);
                
                if (distSq <= (p1.size * p1.size)) {
                    return true;
                }
            }
            return false;
    }
}

std::vector<Point> interpolatePoints(const Point& p1, const Point& p2, int steps) {
    std::vector<Point> result;
    result.reserve(steps + 1);
    
    // Use cubic interpolation for smoother curves
    for (int i = 0; i <= steps; i++) {
        float t = static_cast<float>(i) / steps;
        // Cubic interpolation formula
        float t2 = t * t;
        float t3 = t2 * t;
        
        // Hermite interpolation coefficients
        float h1 = 2*t3 - 3*t2 + 1;
        float h2 = -2*t3 + 3*t2;
        float h3 = t3 - 2*t2 + t;
        float h4 = t3 - t2;
        
        Point p{
            h1 * p1.x + h2 * p2.x + h3 * (p2.x - p1.x) + h4 * (p2.x - p1.x),
            h1 * p1.y + h2 * p2.y + h3 * (p2.y - p1.y) + h4 * (p2.y - p1.y),
            p1.r, p1.g, p1.b,
            p1.size,
            p1.alpha,
            p1.isEraser
        };
        result.push_back(p);
    }
    return result;
}

Point getSmoothPoint(const std::deque<Point>& smoothBuffer) {
    if (smoothBuffer.empty()) {
        return Point{0, 0, 0, 0, 0, 0, 0, false};
    }
    
    if (smoothBuffer.size() == 1) {
        return smoothBuffer.front();
    }
    
    float x = 0, y = 0;
    float totalWeight = 0;
    
    // Use exponential weights for better smoothing
    for (size_t i = 0; i < smoothBuffer.size(); ++i) {
        float weight = std::exp(-0.5f * (smoothBuffer.size() - i - 1));
        x += smoothBuffer[i].x * weight;
        y += smoothBuffer[i].y * weight;
        totalWeight += weight;
    }
    
    Point result = smoothBuffer.back();
    result.x = x / totalWeight;
    result.y = y / totalWeight;
    return result;
}

bool saveCanvasAsImage(const std::string& filename) {
    int width, height;
    glfwGetFramebufferSize(glfwGetCurrentContext(), &width, &height);
    
    std::vector<unsigned char> pixels(width * height * 3);
    glReadPixels(0, 0, width, height, GL_RGB, GL_UNSIGNED_BYTE, pixels.data());
    
    std::ofstream file(filename, std::ios::binary);
    if (!file) {
        return false;
    }
    
    file << "P6\n" << width << " " << height << "\n255\n";
    
    // Flip the image vertically as OpenGL's coordinate system is different
    for (int y = height - 1; y >= 0; --y) {
        file.write(reinterpret_cast<char*>(pixels.data() + y * width * 3), width * 3);
    }
    
    return true;
}

std::string generateTimestampFilename() {
    auto now = std::time(nullptr);
    auto tm = *std::localtime(&now);
    std::ostringstream oss;
    oss << "whiteboard_" 
        << std::put_time(&tm, "%Y%m%d_%H%M%S")
        << ".ppm";
    return oss.str();
} 