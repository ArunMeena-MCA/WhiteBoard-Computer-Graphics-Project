cmake_minimum_required(VERSION 3.10)
project(whiteboard)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Find required packages
find_package(OpenGL REQUIRED)
find_package(GLEW REQUIRED)
find_package(glfw3 REQUIRED)

# Add ImGui source files
set(IMGUI_DIR ${CMAKE_CURRENT_SOURCE_DIR}/imgui)
set(IMGUI_SOURCES
    ${IMGUI_DIR}/imgui.cpp
    ${IMGUI_DIR}/imgui_draw.cpp
    ${IMGUI_DIR}/imgui_widgets.cpp
    ${IMGUI_DIR}/imgui_tables.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/imgui_impl_glfw.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/imgui_impl_opengl3.cpp
)

# Add project source files
set(PROJECT_SOURCES
    whiteboard_main.cpp
    whiteboard_drawing.cpp
)

# Create executable
add_executable(whiteboard ${PROJECT_SOURCES} ${IMGUI_SOURCES})

# Include directories
target_include_directories(whiteboard PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${IMGUI_DIR}
)

# Link libraries
target_link_libraries(whiteboard PRIVATE
    OpenGL::GL
    GLEW::GLEW
    glfw
)

# Add compile definitions
target_compile_definitions(whiteboard PRIVATE
    IMGUI_IMPL_OPENGL_LOADER_GLEW
)

# Copy ImGui configuration file
configure_file(${CMAKE_CURRENT_SOURCE_DIR}/imgui.ini ${CMAKE_CURRENT_BINARY_DIR}/imgui.ini COPYONLY) 