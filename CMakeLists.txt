
cmake_minimum_required(VERSION 3.16)

project(FileSystemSimulator)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include_directories(include)

add_library(fs_core
    src/filesystem.cpp
    src/disk.cpp
    src/bitmap.cpp
    src/allocation.cpp
    src/directory.cpp
)

add_executable(FileSystemSimulator
    src/main.cpp
)

target_link_libraries(FileSystemSimulator
    PRIVATE fs_core
)

enable_testing()

add_executable(test_core
    tests/test_core.cpp
)

target_link_libraries(test_core
    PRIVATE fs_core
)

add_test(
    NAME CoreTests
    COMMAND test_core
)

# ---------------- Dear ImGui GUI (optional) ----------------
find_package(glfw3 QUIET)
find_package(OpenGL QUIET)

if (glfw3_FOUND AND OpenGL_FOUND)
    set(IMGUI_DIR ${CMAKE_SOURCE_DIR}/third_party/imgui)

    add_executable(FileSystemGUI
        src/gui_main.cpp
        ${IMGUI_DIR}/imgui.cpp
        ${IMGUI_DIR}/imgui_draw.cpp
        ${IMGUI_DIR}/imgui_tables.cpp
        ${IMGUI_DIR}/imgui_widgets.cpp
        ${IMGUI_DIR}/backends/imgui_impl_glfw.cpp
        ${IMGUI_DIR}/backends/imgui_impl_opengl3.cpp
    )

    target_include_directories(FileSystemGUI PRIVATE
        ${IMGUI_DIR} ${IMGUI_DIR}/backends)

    target_link_libraries(FileSystemGUI PRIVATE
        fs_core glfw OpenGL::GL)
else()
    message(STATUS "GLFW/OpenGL not found - FileSystemGUI will not be built")
endif()
