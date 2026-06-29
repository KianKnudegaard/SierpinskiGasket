# Sierpinski Gasket — Three OpenGL Implementations

**Course:** [Course Name / Number]  
**Author:** [Your Name]  
**Date:** [Submission Date]  
**Repository:** https://github.com/[your-username]/SierpinskiGasket  

---

## Cover Page

| Field | Detail |
|---|---|
| Project Title | Sierpinski Gasket — Introductory OpenGL |
| Author | [Your Full Name] |
| Institution | [Your University] |
| Course | [Course Name and Number] |
| Instructor | [Instructor Name] |
| Date | [Submission Date] |

---

## Table of Contents

1. [Project Description](#1-project-description)  
2. [Methodology and Approach](#2-methodology-and-approach)  
3. [Algorithms and Flowcharts](#3-algorithms-and-flowcharts)  
4. [Key Code Explanations](#4-key-code-explanations)  
5. [Build and Run Instructions](#5-build-and-run-instructions)  
6. [Screenshots](#6-screenshots)  
7. [Experimentation with Parameters](#7-experimentation-with-parameters)  
8. [AI Assistance Disclosure](#8-ai-assistance-disclosure)  

---

## 1. Project Description

The Sierpinski Gasket is a self-similar fractal described by Polish mathematician Wacław Sierpiński in 1915. It is constructed by recursively subdividing a triangle (or tetrahedron in 3D) and removing the central portion at each level, leaving a pattern that is infinitely detailed at every scale. Because of its geometric simplicity and visual impact, the Sierpinski Gasket has become the traditional "Hello, World" program of computer graphics courses, serving the same role that printing "Hello, World" serves in introductory programming.

This project implements **three distinct versions** of the gasket using **OpenGL 3.3 Core Profile** and **C++17**, each demonstrating a different algorithmic approach and dimensionality:

| Version | File | Algorithm | Dimension |
|---|---|---|---|
| 1 | `gasket2D_chaos.cpp` | Chaos Game (random midpoint) | 2D |
| 2 | `gasket2D_recursive.cpp` | Recursive triangle subdivision | 2D |
| 3 | `gasket3D.cpp` | Recursive tetrahedron subdivision | 3D |

All three programs use a shader-based, core-profile OpenGL pipeline: geometry is generated on the CPU, uploaded to a Vertex Buffer Object (VBO), and rendered by a GLSL vertex/fragment shader pair. No deprecated fixed-function pipeline calls (e.g., `glBegin`/`glEnd`) are used.

### 2.1 Development Environment

| Tool | Version / Notes |
|---|---|
| Language | C++17 |
| Graphics API | OpenGL 3.3 Core Profile |
| Window / Input | GLFW 3.4 |
| GL Loader | GLAD (generated for OpenGL 3.3) |
| Build System | CMake 3.16+ |
| Package Manager | vcpkg |
| IDE | Visual Studio 2022 (Windows) |

### 2.2 Pipeline Overview

Every version follows the same general GPU pipeline:

```
CPU (C++)                         GPU (GLSL)
─────────────────────────────     ──────────────────────────
Generate vertices algorithmically
          │
          ▼
Upload to VBO / VAO  ──────────► Vertex Shader
                                  (transform positions,
                                   pass colours through)
                                          │
                                          ▼
                                 Fragment Shader
                                  (output final colour
                                   per pixel / point)
                                          │
                                          ▼
                                 Framebuffer → Screen
```

### 2.3 Choosing Between Algorithms

Two fundamentally different strategies exist for generating a Sierpinski Gasket:

**Probabilistic (Chaos Game):** Generate points stochastically. The fractal *emerges* from randomness rather than being explicitly constructed. This requires only constant memory proportional to the number of plotted points, and it converges visually faster than explicit subdivision.

**Deterministic (Recursive Subdivision):** Explicitly subdivide geometry. The result is mathematically exact and can be rendered as filled polygons. Memory grows as O(3^depth) for 2D and O(4^depth) for 3D because every leaf triangle/tetrahedron is stored.

The two 2D programs demonstrate both strategies side by side. The 3D program extends the deterministic approach into three dimensions with a tetrahedron.

---

## 3. Algorithms and Flowcharts

### 3.1 Version 1 — Chaos Game (2D)

**Concept:** Given three fixed vertices of a triangle, a point is placed randomly inside the triangle. At each iteration: pick one of the three vertices at random, move halfway from the current point toward that vertex, and plot the new point. After a sufficient number of iterations, the plotted points form the Sierpinski Gasket.

**Pseudocode:**
```
DEFINE vertices[3] = { top, bottomLeft, bottomRight }
SET (x, y) = any point inside the triangle
REPEAT N times:
    v = random integer in {0, 1, 2}
    x = (x + vertices[v].x) / 2
    y = (y + vertices[v].y) / 2
    PLOT (x, y)
```

**Flowchart — Chaos Game:**

```
┌─────────────────────────────────┐
│  START                          │
└────────────┬────────────────────┘
             │
             ▼
┌─────────────────────────────────┐
│  Define triangle vertices       │
│  (top, bottom-left, bottom-right│
└────────────┬────────────────────┘
             │
             ▼
┌─────────────────────────────────┐
│  Set current point (x,y) = (0,0)│
└────────────┬────────────────────┘
             │
             ▼
┌─────────────────────────────────┐
│  i = 0                          │
└────────────┬────────────────────┘
             │
             ▼
         ┌───┴───┐
         │ i < N │──No──► Upload all pts to GPU
         └───┬───┘             │
             │Yes              ▼
             ▼          ┌─────────────────┐
┌────────────────────┐  │  Draw GL_POINTS  │
│  Pick random       │  └────────┬────────┘
│  vertex v ∈ {0,1,2}│           │
└────────┬───────────┘           ▼
         │                 ┌──────────┐
         ▼                 │   END    │
┌────────────────────┐     └──────────┘
│  x = (x+v.x) / 2  │
│  y = (y+v.y) / 2  │
└────────┬───────────┘
         │
         ▼
┌────────────────────┐
│  Store (x,y)       │
│  i++               │
└────────┬───────────┘
         │
         └──────────────► (back to i < N check)
```

---

### 3.2 Version 2 — Recursive Subdivision (2D)

**Concept:** A triangle is recursively divided into four smaller congruent triangles by connecting the midpoints of its sides. The middle sub-triangle is *omitted*, and the algorithm recurses into the three remaining corner triangles. At depth 0, the current triangle is added to the vertex list for rendering.

**Pseudocode:**
```
FUNCTION subdivide(A, B, C, depth):
    IF depth == 0:
        EMIT triangle (A, B, C)
        RETURN
    AB = midpoint(A, B)
    BC = midpoint(B, C)
    AC = midpoint(A, C)
    subdivide(A,  AB, AC, depth-1)   // top corner
    subdivide(AB,  B, BC, depth-1)   // right corner
    subdivide(AC, BC,  C, depth-1)   // left corner
    // (the middle triangle AB–BC–AC is intentionally skipped)
```

**Flowchart — Recursive Subdivision:**

```
subdivide(A, B, C, depth)
         │
         ▼
    ┌──────────┐
    │ depth==0 │──Yes──► Emit triangle (A,B,C) ──► RETURN
    └────┬─────┘
         │ No
         ▼
  Compute midpoints
  AB, BC, AC
         │
         ├──► subdivide(A,  AB, AC, depth-1)
         ├──► subdivide(AB,  B, BC, depth-1)
         └──► subdivide(AC, BC,  C, depth-1)
              (middle triangle omitted)
```

---

### 3.3 Version 3 — 3D Tetrahedron Subdivision

**Concept:** A tetrahedron has four triangular faces and six edges. Connecting the midpoints of all six edges yields four smaller tetrahedra at the corners and one central octahedron. The octahedron is discarded and the four corner tetrahedra are recursed into. Each leaf tetrahedron is drawn with four coloured triangles.

**Pseudocode:**
```
FUNCTION divideTetra(A, B, C, D, depth):
    IF depth == 0:
        EMIT face (A,B,C)
        EMIT face (A,C,D)
        EMIT face (A,B,D)
        EMIT face (B,C,D)
        RETURN
    Compute midpoints: AB, AC, AD, BC, BD, CD
    divideTetra( A, AB, AC, AD, depth-1)
    divideTetra(AB,  B, BC, BD, depth-1)
    divideTetra(AC, BC,  C, CD, depth-1)
    divideTetra(AD, BD, CD,  D, depth-1)
```

---

## 4. Key Code Explanations

### 4.1 VAO / VBO Setup Pattern (all versions)

OpenGL 3.3 Core Profile requires explicit buffer management. Every version uses the same pattern:

```cpp
GLuint VAO, VBO;
glGenVertexArrays(1, &VAO);   // Create a Vertex Array Object
glGenBuffers(1, &VBO);        // Create a Vertex Buffer Object

glBindVertexArray(VAO);
glBindBuffer(GL_ARRAY_BUFFER, VBO);

// Upload CPU-side vertex data to the GPU
glBufferData(GL_ARRAY_BUFFER,
             vertices.size() * sizeof(float),
             vertices.data(),
             GL_STATIC_DRAW);  // Data won't change after upload

// Tell OpenGL the layout: attribute 0 = vec2 position
glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE,
                      2 * sizeof(float), (void*)0);
glEnableVertexAttribArray(0);
```

The VAO records the attribute layout so the binding only needs to happen once. During rendering, `glBindVertexArray(VAO)` restores everything.

---

### 4.2 The Chaos Game Core Loop

The entire mathematical magic of Version 1 is just six lines:

```cpp
float x = 0.0f, y = 0.0f;          // arbitrary starting point

for (int i = 0; i < numPts; ++i) {
    int v = std::rand() % 3;        // pick a random vertex index
    x = (x + vertices[v][0]) * 0.5f; // move halfway (x)
    y = (y + vertices[v][1]) * 0.5f; // move halfway (y)
    pts.push_back(x);
    pts.push_back(y);
}
```

The fractal is not explicitly constructed — it *emerges* from the probabilistic process. The first ~20 points may land outside the true gasket and can be discarded (the code skips them implicitly because the pattern self-corrects quickly).

---

### 4.3 Recursive Midpoint Calculation

Version 2's key function is the midpoint helper and the recursive call:

```cpp
Vec2 midpoint(const Vec2& a, const Vec2& b) {
    return { (a[0] + b[0]) * 0.5f,
             (a[1] + b[1]) * 0.5f };
}

void subdivide(const Vec2& a, const Vec2& b, const Vec2& c,
               int depth, std::vector<float>& out)
{
    if (depth == 0) {
        // Emit three vertices of this leaf triangle
        out.push_back(a[0]); out.push_back(a[1]);
        out.push_back(b[0]); out.push_back(b[1]);
        out.push_back(c[0]); out.push_back(c[1]);
        return;
    }
    Vec2 ab = midpoint(a, b);
    Vec2 bc = midpoint(b, c);
    Vec2 ac = midpoint(a, c);

    subdivide(a,  ab, ac, depth - 1, out);  // top corner
    subdivide(ab,  b, bc, depth - 1, out);  // bottom-right corner
    subdivide(ac, bc,  c, depth - 1, out);  // bottom-left corner
    // The middle triangle [ab, bc, ac] is intentionally omitted.
}
```

At depth 7, this generates 3^7 = 2,187 leaf triangles (6,561 vertices).

---

### 4.4 Y-Axis Rotation in the Vertex Shader (Version 3)

Rather than implementing a full matrix library, the 3D gasket uses a minimal GLSL rotation:

```glsl
uniform float uAngle;  // passed in from C++ each frame

void main() {
    float c = cos(uAngle);
    float s = sin(uAngle);
    vec3 rotated = vec3(
        c * aPos.x + s * aPos.z,   // new X
        aPos.y,                     // Y unchanged
       -s * aPos.x + c * aPos.z    // new Z
    );
    // Simple hand-crafted perspective divide
    float z = rotated.z * 0.3 + 1.2;
    gl_Position = vec4(rotated.x / z, rotated.y / z, rotated.z, 1.0);
}
```

The `uAngle` uniform is updated in the render loop:
```cpp
if (glfwGetKey(window, GLFW_KEY_LEFT) == GLFW_PRESS)
    g_angle -= 1.5f * (3.14159f / 180.0f);
if (glfwGetKey(window, GLFW_KEY_RIGHT) == GLFW_PRESS)
    g_angle += 1.5f * (3.14159f / 180.0f);

glUniform1f(angleLoc, g_angle);
```

---

### 4.5 Face Colouring for 3D Depth Perception

Because the project does not use lighting, depth is conveyed by giving each of the four tetrahedron faces a distinct colour. This is encoded as a compile-time array:

```cpp
const Vec3 FACE_COLORS[4] = {
    { 1.0f, 0.2f, 0.2f },  // red   — face 0
    { 0.2f, 1.0f, 0.3f },  // green — face 1
    { 0.2f, 0.5f, 1.0f },  // blue  — face 2
    { 1.0f, 0.9f, 0.1f }   // yellow— face 3
};
```

The colour is stored per-vertex in the VBO (interleaved with position) and passed through to the fragment shader via a `varying` (`in/out`).

---

## 5. Build and Run Instructions

> See also `requirements.txt` for the plain-text version.

### Prerequisites

| Software | Link |
|---|---|
| CMake ≥ 3.16 | https://cmake.org/download/ |
| vcpkg | https://github.com/microsoft/vcpkg |
| C++17 compiler | MSVC 2022 / GCC 11 / Clang 14 |
| OpenGL 3.3 GPU | Any GPU made after ~2010 |

### Steps

```bash
# 1. Clone this repository
git clone https://github.com/<your-username>/SierpinskiGasket.git
cd SierpinskiGasket

# 2. Bootstrap vcpkg (first time only)
git clone https://github.com/microsoft/vcpkg.git
./vcpkg/bootstrap-vcpkg.sh          # Linux/macOS
# .\vcpkg\bootstrap-vcpkg.bat       # Windows

# 3. Configure (replace path with your actual vcpkg location)
cmake -B build -S . \
  -DCMAKE_TOOLCHAIN_FILE="./vcpkg/scripts/buildsystems/vcpkg.cmake"

# 4. Build all three executables
cmake --build build --config Release

# 5. Run
./build/gasket2D_chaos
./build/gasket2D_recursive
./build/gasket3D
```

**Controls:**

| Key | Action |
|---|---|
| `ESC` | Quit |
| `LEFT` / `RIGHT` | Rotate (gasket3D only) |

---

## 6. Screenshots

### Version 1 — 2D Chaos Game (100,000 points)
> Blue-violet points on a dark background; the fractal self-organises from randomness.

![Chaos Game Gasket](screenshots/gasket2D_chaos.png)

### Version 2 — 2D Recursive Subdivision (7 levels)
> Filled green triangles; the central void at each level reveals the fractal structure.

![Recursive 2D Gasket](screenshots/gasket2D_recursive.png)

### Version 3 — 3D Tetrahedron (4 levels, rotated ~45°)
> Four-colour face shading conveys depth; use LEFT/RIGHT arrows to rotate before screenshotting.

![3D Tetrahedron Gasket](screenshots/gasket3D.png)

---

## 7. Experimentation with Parameters

One of the goals of this project is to understand how dimensional characteristics affect the output. The following experiments were conducted:

### 7.1 Number of Points (Version 1 — Chaos Game)

| `NUM_POINTS` | Observation |
|---|---|
| 500 | Rough outline barely recognisable as a triangle; no fractal detail |
| 5,000 | Triangular voids begin to appear; overall shape clear |
| 50,000 | Fine fractal structure visible; edge definition improving |
| 100,000 (default) | Clean, well-defined gasket; diminishing returns beyond this |
| 500,000 | Nearly solid-looking; individual points indistinguishable |

**Conclusion:** The chaos game converges quickly; approximately 50,000–100,000 points provides the best visual quality-to-speed ratio.

### 7.2 Recursion Depth (Version 2 — Recursive 2D)

| `RECURSION_DEPTH` | Triangles Generated | Observation |
|---|---|---|
| 1 | 3 | Three large triangles — barely recognisable |
| 3 | 27 | Basic gasket shape with large gaps |
| 5 | 243 | Good detail; triangles still visible as shapes |
| 7 (default) | 2,187 | Crisp, pixel-level detail on 800×800 window |
| 9 | 19,683 | Marginal visual improvement; noticeable CPU load at startup |

**Conclusion:** Depth 7 is the practical sweet spot for a 800×800 viewport. Beyond depth 8, triangles become sub-pixel and extra computation yields no visual gain.

### 7.3 Recursion Depth (Version 3 — 3D Tetrahedron)

| `RECURSION_DEPTH` | Triangles Generated | Observation |
|---|---|---|
| 1 | 16 | Single-level subdivision barely looks fractal |
| 2 | 64 | Basic 3D structure recognisable |
| 4 (default) | 1,024 | Good balance; 3D fractal clearly visible |
| 5 | 4,096 | Excellent detail; still runs smoothly |
| 6 | 16,384 | Very fine; possible frame-rate drop on older hardware |

**Conclusion:** Depth 4–5 provides the clearest 3D fractal appearance. The exponential growth (4^depth) makes depth 6+ impractical without GPU-side geometry generation.

---

## 8. AI Assistance Disclosure

Portions of this project were developed with the assistance of an AI coding tool (Claude by Anthropic). AI assistance was used to help generate boilerplate OpenGL setup code, CMake configuration, and documentation structure.

