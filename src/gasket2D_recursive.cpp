// =============================================================================
// gasket2D_recursive.cpp
// Sierpinski Gasket - Version 2: 2D Recursive Triangle Subdivision
//
// Algorithm: Start with one large triangle. Subdivide it into 4 smaller
// triangles by connecting the midpoints of each side. Discard the middle
// triangle and recurse into the 3 remaining corner triangles.
// Repeat for N levels of recursion.
//
// Reference: Angel & Shreiner, "Interactive Computer Graphics", 7th Ed., Ch. 2
// =============================================================================

#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <iostream>
#include <vector>
#include <array>

// ----- Configuration --------------------------------------------------------
const int WINDOW_W       = 800;
const int WINDOW_H       = 800;
const int RECURSION_DEPTH = 7;    // Try 1–8; higher = more detail, more verts
// ---------------------------------------------------------------------------

using Vec2 = std::array<float, 2>;

const char* vertexShaderSrc = R"(
    #version 330 core
    layout(location = 0) in vec2 aPos;
    void main() {
        gl_Position = vec4(aPos, 0.0, 1.0);
    }
)";

const char* fragmentShaderSrc = R"(
    #version 330 core
    out vec4 FragColor;
    void main() {
        // Bright green on dark background - classic terminal aesthetic
        FragColor = vec4(0.0, 0.85, 0.3, 1.0);
    }
)";

// ---------------------------------------------------------------------------
// midpoint: Returns the midpoint between two 2D points.
// ---------------------------------------------------------------------------
Vec2 midpoint(const Vec2& a, const Vec2& b) {
    return { (a[0] + b[0]) * 0.5f, (a[1] + b[1]) * 0.5f };
}

// ---------------------------------------------------------------------------
// subdivide: Recursively subdivides a triangle and stores leaf triangles.
//   a, b, c  - the three corners
//   depth    - remaining recursion levels
//   out      - flat list of vertex positions (3 × Vec2 per triangle)
// ---------------------------------------------------------------------------
void subdivide(const Vec2& a, const Vec2& b, const Vec2& c,
               int depth, std::vector<float>& out)
{
    if (depth == 0) {
        // Base case: emit this triangle's three vertices
        out.push_back(a[0]); out.push_back(a[1]);
        out.push_back(b[0]); out.push_back(b[1]);
        out.push_back(c[0]); out.push_back(c[1]);
        return;
    }

    // Compute edge midpoints
    Vec2 ab = midpoint(a, b);
    Vec2 bc = midpoint(b, c);
    Vec2 ac = midpoint(a, c);

    // Recurse into the three corner sub-triangles (skip the middle one)
    subdivide(a,  ab, ac, depth - 1, out);
    subdivide(ab,  b, bc, depth - 1, out);
    subdivide(ac, bc,  c, depth - 1, out);
}

// ---------------------------------------------------------------------------
// compileShader / createProgram - same helpers as gasket2D_chaos.cpp
// ---------------------------------------------------------------------------
GLuint compileShader(GLenum type, const char* src) {
    GLuint s = glCreateShader(type);
    glShaderSource(s, 1, &src, nullptr);
    glCompileShader(s);
    int ok; glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
    if (!ok) { char log[512]; glGetShaderInfoLog(s,512,nullptr,log);
                std::cerr << "Shader error: " << log << "\n"; }
    return s;
}

GLuint createProgram(const char* vs, const char* fs) {
    GLuint v = compileShader(GL_VERTEX_SHADER, vs);
    GLuint f = compileShader(GL_FRAGMENT_SHADER, fs);
    GLuint p = glCreateProgram();
    glAttachShader(p, v); glAttachShader(p, f);
    glLinkProgram(p);
    glDeleteShader(v); glDeleteShader(f);
    return p;
}

void framebufferSizeCallback(GLFWwindow*, int w, int h) {
    glViewport(0, 0, w, h);
}

// ===========================================================================
// main
// ===========================================================================
int main() {
    // GLFW setup
    if (!glfwInit()) { std::cerr << "GLFW init failed\n"; return -1; }
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(
        WINDOW_W, WINDOW_H,
        "Sierpinski Gasket - 2D Recursive Subdivision", nullptr, nullptr);
    if (!window) { glfwTerminate(); return -1; }
    glfwMakeContextCurrent(window);
    glfwSetFramebufferSizeCallback(window, framebufferSizeCallback);

    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
        std::cerr << "GLAD init failed\n"; return -1;
    }

    GLuint prog = createProgram(vertexShaderSrc, fragmentShaderSrc);

    // --- Generate recursive subdivision geometry ----------------------------
    Vec2 top   = {  0.0f,  0.9f };
    Vec2 left  = { -0.9f, -0.9f };
    Vec2 right = {  0.9f, -0.9f };

    std::vector<float> vertices;
    subdivide(top, left, right, RECURSION_DEPTH, vertices);

    int numVertices = static_cast<int>(vertices.size()) / 2;

    // --- Upload to GPU ------------------------------------------------------
    GLuint VAO, VBO;
    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);

    glBindVertexArray(VAO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER,
                 vertices.size() * sizeof(float),
                 vertices.data(), GL_STATIC_DRAW);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE,
                          2 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    glBindVertexArray(0);

    // --- Render loop --------------------------------------------------------
    glClearColor(0.05f, 0.05f, 0.05f, 1.0f);

    while (!glfwWindowShouldClose(window)) {
        if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
            glfwSetWindowShouldClose(window, true);

        glClear(GL_COLOR_BUFFER_BIT);

        glUseProgram(prog);
        glBindVertexArray(VAO);
        // Draw filled triangles - each set of 3 verts is one small triangle
        glDrawArrays(GL_TRIANGLES, 0, numVertices);

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glDeleteVertexArrays(1, &VAO);
    glDeleteBuffers(1, &VBO);
    glDeleteProgram(prog);
    glfwTerminate();
    return 0;
}
