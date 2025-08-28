#include "whiteboard_types.h"
#include "whiteboard_drawing.h"
#include "imgui.h"
#include "imgui_impl_glfw.h"
#include "imgui_impl_opengl3.h"
#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <vector>
#include <deque>
#include <cmath>

// Global state
std::vector<Shape> shapes;
std::vector<std::vector<Shape>> undoStack;
std::vector<std::vector<Shape>> redoStack;
std::deque<Point> smoothBuffer;

DrawingTool currentTool = DrawingTool::PEN;
float currentColor[4] = {0.0f, 0.0f, 0.0f, 1.0f};
float backgroundColor[4] = {1.0f, 1.0f, 1.0f, 1.0f};
float currentSize = 2.0f;
float brushSize = 5.0f;
float markerSize = 5.0f;
float eraserSize = 20.0f;
float moveOffsetX = 0.0f;
float moveOffsetY = 0.0f;
float brushOpacity = 0.7f;

bool isDrawing = false;
bool isMovingShape = false;
bool showGrid = false;
float gridSize = 20.0f;
bool fillShapes = false;
Shape* selectedShape = nullptr;

void saveToUndoStack() {
    undoStack.push_back(shapes);
    redoStack.clear();
    if (undoStack.size() > MAX_UNDO_STATES) {
        undoStack.erase(undoStack.begin());
    }
}

int main() {
    if (!glfwInit()) return -1;

    GLFWwindow* window = glfwCreateWindow(1280, 800, "Professional Whiteboard", NULL, NULL);
    if (!window) {
        glfwTerminate();
        return -1;
    }
    glfwMakeContextCurrent(window);
    glewInit();

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO(); (void)io;
    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplOpenGL3_Init("#version 130");
    
    ImGui::StyleColorsDark();
    ImGuiStyle& style = ImGui::GetStyle();
    style.WindowRounding = 0.0f;
    style.Colors[ImGuiCol_MenuBarBg] = ImVec4(0.15f, 0.15f, 0.15f, 1.0f);
    style.Colors[ImGuiCol_Button] = ImVec4(0.2f, 0.2f, 0.2f, 1.0f);
    style.Colors[ImGuiCol_ButtonHovered] = ImVec4(0.3f, 0.3f, 0.3f, 1.0f);
    style.Colors[ImGuiCol_ButtonActive] = ImVec4(0.4f, 0.4f, 0.4f, 1.0f);

    while (!glfwWindowShouldClose(window)) {
        glfwPollEvents();

        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();

        // Main Menu Bar
        if (ImGui::BeginMainMenuBar()) {
            if (ImGui::BeginMenu("File")) {
                if (ImGui::MenuItem("Save", "Ctrl+S")) {
                    std::string filename = generateTimestampFilename();
                    saveCanvasAsImage(filename);
                }
                if (ImGui::MenuItem("Clear Canvas", "Ctrl+N")) {
                    saveToUndoStack();
                    shapes.clear();
                }
                ImGui::Separator();
                if (ImGui::MenuItem("Exit", "Alt+F4")) {
                    glfwSetWindowShouldClose(window, GLFW_TRUE);
                }
                ImGui::EndMenu();
            }
            
            if (ImGui::BeginMenu("Edit")) {
                if (ImGui::MenuItem("Undo", "Ctrl+Z", false, !undoStack.empty())) {
                    if (!undoStack.empty()) {
                        redoStack.push_back(shapes);
                        shapes = undoStack.back();
                        undoStack.pop_back();
                    }
                }
                if (ImGui::MenuItem("Redo", "Ctrl+Y", false, !redoStack.empty())) {
                    if (!redoStack.empty()) {
                        undoStack.push_back(shapes);
                        shapes = redoStack.back();
                        redoStack.pop_back();
                    }
                }
                ImGui::EndMenu();
            }
            
            if (ImGui::BeginMenu("View")) {
                ImGui::MenuItem("Show Grid", NULL, &showGrid);
                if (showGrid) {
                    ImGui::SliderFloat("Grid Size", &gridSize, 10.0f, 100.0f);
                }
                ImGui::EndMenu();
            }
            
            ImGui::EndMainMenuBar();
        }

        // Toolbar
        ImGui::SetNextWindowPos(ImVec2(0, ImGui::GetFrameHeight()));
        ImGui::SetNextWindowSize(ImVec2(ImGui::GetIO().DisplaySize.x, 80));
        ImGui::Begin("##Toolbar", nullptr, 
            ImGuiWindowFlags_NoTitleBar | 
            ImGuiWindowFlags_NoResize | 
            ImGuiWindowFlags_NoMove | 
            ImGuiWindowFlags_NoScrollbar |
            ImGuiWindowFlags_NoCollapse);

        // Drawing Tools Section
        ImGui::BeginGroup();
        const char* drawingToolNames[] = {"Pen", "Brush", "Marker", "Highlighter", "Eraser"};
        for (int i = 0; i < 5; i++) {
            if (i > 0) ImGui::SameLine();
            bool isSelected = currentTool == static_cast<DrawingTool>(i);
            if (isSelected) {
                ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.3f, 0.3f, 0.3f, 1.0f));
                ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.4f, 0.4f, 0.4f, 1.0f));
                ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.5f, 0.5f, 0.5f, 1.0f));
                ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 1.0f, 1.0f, 1.0f));
            }
            if (ImGui::Button(drawingToolNames[i], ImVec2(60, 30))) {
                currentTool = static_cast<DrawingTool>(i);
            }
            if (isSelected) {
                ImGui::PopStyleColor(4);
            }
            if (ImGui::IsItemHovered()) {
                ImGui::SetTooltip("%s", drawingToolNames[i]);
            }
        }
        ImGui::EndGroup();

        ImGui::SameLine();
        ImGui::Dummy(ImVec2(10, 1));
        ImGui::SameLine();

        // Shape Tools Section
        ImGui::BeginGroup();
        const char* shapeToolNames[] = {"Line", "Rectangle", "Square", "Circle", "Ellipse", "Triangle", "Polygon"};
        for (int i = 0; i < 7; i++) {
            if (i > 0) ImGui::SameLine();
            if (ImGui::Button(shapeToolNames[i], ImVec2(60, 30))) {
                currentTool = static_cast<DrawingTool>(i + 5);
            }
            if (ImGui::IsItemHovered()) {
                ImGui::SetTooltip("%s", shapeToolNames[i]);
            }
        }
        ImGui::EndGroup();

        ImGui::Separator();

        // Color and Properties Section
        ImGui::ColorEdit4("Color", currentColor);
        ImGui::SameLine();
        ImGui::ColorEdit4("Background", backgroundColor);
        ImGui::SameLine();
        ImGui::Checkbox("Fill Shapes", &fillShapes);
        
        // Tool-specific properties
        switch (currentTool) {
            case DrawingTool::PEN:
                ImGui::SliderFloat("Size", &currentSize, 1.0f, 10.0f);
                break;
                
            case DrawingTool::BRUSH:
                ImGui::SliderFloat("Size", &brushSize, 5.0f, 30.0f);
                break;
                
            case DrawingTool::MARKER:
                ImGui::SliderFloat("Size", &markerSize, 3.0f, 20.0f);
                break;
                
            case DrawingTool::ERASER:
                ImGui::SliderFloat("Size", &eraserSize, 10.0f, 100.0f);
                break;
                
            default: // Shapes
                ImGui::SliderFloat("Line Width", &currentSize, 1.0f, 10.0f);
                break;
        }

        ImGui::End();

        // Drawing Area
        int width, height;
        glfwGetFramebufferSize(window, &width, &height);
        glViewport(0, 0, width, height);
        glClearColor(backgroundColor[0], backgroundColor[1], backgroundColor[2], backgroundColor[3]);
        glClear(GL_COLOR_BUFFER_BIT);
        
        // Handle drawing
        if (!io.WantCaptureMouse) {
            double mouseX, mouseY;
            glfwGetCursorPos(window, &mouseX, &mouseY);
            float x = (mouseX / width) * 2 - 1;
            float y = -((mouseY / height) * 2 - 1);

            if (glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS) {
                if (currentTool == DrawingTool::POLYGON) {
                    if (!isDrawing) {
                        isDrawing = true;
                        Shape newShape;
                        newShape.tool = DrawingTool::POLYGON;
                        newShape.startX = x;
                        newShape.startY = y;
                        newShape.r = currentColor[0];
                        newShape.g = currentColor[1];
                        newShape.b = currentColor[2];
                        newShape.a = currentColor[3];
                        newShape.size = currentSize;
                        newShape.filled = fillShapes;
                        newShape.selected = false;
                        shapes.push_back(newShape);
                    }
                    // Add point to polygon
                    Point newPoint{x, y, currentColor[0], currentColor[1], currentColor[2], 
                                 currentSize, currentColor[3], false};
                    shapes.back().points.push_back(newPoint);
                } else if (currentTool == DrawingTool::SELECT) {
                    if (!isMovingShape) {
                        // Try to select a shape
                        for (auto& shape : shapes) {
                            if (isPointInShape(shape, x, y)) {
                                for (auto& s : shapes) s.selected = false;
                                shape.selected = true;
                                selectedShape = &shape;
                                isMovingShape = true;
                                moveOffsetX = x - shape.startX;
                                moveOffsetY = y - shape.startY;
                                break;
                            }
                        }
                    } else if (selectedShape) {
                        // Move the selected shape
                        float dx = x - moveOffsetX - selectedShape->startX;
                        float dy = y - moveOffsetY - selectedShape->startY;
                        moveShape(*selectedShape, dx, dy);
                    }
                } else {
                    if (!isDrawing) {
                        isDrawing = true;
                        Shape newShape;
                        newShape.tool = currentTool;
                        newShape.startX = x;
                        newShape.startY = y;
                        newShape.endX = x;
                        newShape.endY = y;
                        newShape.r = currentColor[0];
                        newShape.g = currentColor[1];
                        newShape.b = currentColor[2];
                        newShape.a = currentColor[3];
                        newShape.filled = fillShapes;
                        newShape.selected = false;
                        
                        switch (currentTool) {
                            case DrawingTool::BRUSH:
                                newShape.size = brushSize;
                                newShape.a = brushOpacity;
                                break;
                            case DrawingTool::MARKER:
                                newShape.size = markerSize;
                                newShape.a = 0.8f;
                                break;
                            case DrawingTool::ERASER:
                                newShape.size = eraserSize;
                                break;
                            default:
                                newShape.size = currentSize;
                                break;
                        }
                        shapes.push_back(newShape);
                        smoothBuffer.clear();
                    }

                    if (currentTool <= DrawingTool::ERASER) {
                        // Add point to smooth buffer
                        Point newPoint{x, y, currentColor[0], currentColor[1], currentColor[2], 
                                     shapes.back().size, 
                                     currentTool == DrawingTool::BRUSH ? brushOpacity :
                                     currentTool == DrawingTool::MARKER ? 0.8f :
                                     currentTool == DrawingTool::ERASER ? 1.0f :
                                     currentColor[3],
                                     currentTool == DrawingTool::ERASER};
                        
                        smoothBuffer.push_back(newPoint);
                        if (smoothBuffer.size() > SMOOTH_FACTOR) {
                            smoothBuffer.pop_front();
                        }
                        
                        // Get smoothed point
                        Point smoothedPoint = getSmoothPoint(smoothBuffer);
                        
                        // Add interpolated points if needed
                        if (!shapes.back().points.empty()) {
                            const Point& lastPoint = shapes.back().points.back();
                            float dist = std::sqrt(std::pow(smoothedPoint.x - lastPoint.x, 2) + 
                                                 std::pow(smoothedPoint.y - lastPoint.y, 2));
                            if (dist > 0.005f) {  // Reduced threshold for more frequent interpolation
                                int steps = static_cast<int>(dist * 100);  // Increased interpolation density
                                auto interpolated = interpolatePoints(lastPoint, smoothedPoint, steps);
                                shapes.back().points.insert(shapes.back().points.end(),
                                                        interpolated.begin(), interpolated.end());
                            }
                        }
                        
                        shapes.back().points.push_back(smoothedPoint);
                    } else if (currentTool > DrawingTool::ERASER) {
                        // Update end position for shape tools
                        shapes.back().endX = x;
                        shapes.back().endY = y;
                    }
                }
            } else {
                if (isDrawing) {
                    isDrawing = false;
                    if (!shapes.back().points.empty() || 
                              shapes.back().tool > DrawingTool::ERASER) {
                        saveToUndoStack();
                    }
                    smoothBuffer.clear();
                }
                if (isMovingShape) {
                    isMovingShape = false;
                    if (selectedShape) {
                        saveToUndoStack();
                        selectedShape = nullptr;
                    }
                }
            }
        }

        if (showGrid) {
            drawGrid(width, height, gridSize);
        }
        renderShapes(shapes);

        // Handle keyboard shortcuts
        if (io.KeyCtrl && ImGui::IsKeyPressed(ImGuiKey_Z)) {
            if (!undoStack.empty()) {
                redoStack.push_back(shapes);
                shapes = undoStack.back();
                undoStack.pop_back();
            }
        }
        if (io.KeyCtrl && ImGui::IsKeyPressed(ImGuiKey_Y)) {
            if (!redoStack.empty()) {
                undoStack.push_back(shapes);
                shapes = redoStack.back();
                redoStack.pop_back();
            }
        }
        if (io.KeyCtrl && ImGui::IsKeyPressed(ImGuiKey_S)) {
            std::string filename = generateTimestampFilename();
            saveCanvasAsImage(filename);
        }

        ImGui::Render();
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

        glfwSwapBuffers(window);
    }

    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();
    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}

void renderShape(const Shape& shape) {
    // ... existing shape rendering code ...
    // Remove text handling code
} 