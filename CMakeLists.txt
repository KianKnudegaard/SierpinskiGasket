cmake_minimum_required(VERSION 3.16)
project(SierpinskiGasket VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# ── vcpkg provides GLFW and GLAD via the toolchain file ──────────────────────
find_package(glfw3  CONFIG REQUIRED)
find_package(glad   CONFIG REQUIRED)
# (OpenGL itself is still found via the system)
find_package(OpenGL REQUIRED)

# ── Helper function: one executable per source file ──────────────────────────
function(add_gasket_target TARGET_NAME SOURCE_FILE)
    add_executable(${TARGET_NAME} ${SOURCE_FILE})
    target_include_directories(${TARGET_NAME} PRIVATE
        ${CMAKE_SOURCE_DIR}/include   # local include/ for anything extra
    )
    target_link_libraries(${TARGET_NAME} PRIVATE
        glfw
        glad::glad
        OpenGL::GL
    )
endfunction()

# ── Targets ──────────────────────────────────────────────────────────────────
add_gasket_target(gasket2D_chaos     src/gasket2D_chaos.cpp)
add_gasket_target(gasket2D_recursive src/gasket2D_recursive.cpp)
add_gasket_target(gasket3D           src/gasket3D.cpp)
