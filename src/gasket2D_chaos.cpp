// =============================================================================
// gasket2D_chaos.cpp
// Sierpinski Gasket - Version 1: 2D Chaos Game (Random Midpoint Method)
//
// Algorithm: Start with 3 vertices of a triangle. Pick a random starting point.
// Repeatedly pick a random vertex and move halfway toward it, plotting each point.
// After enough iterations, the Sierpinski Gasket emerges.
//
// Reference: Angel & Shreiner, "Interactive Computer Graphics", 7th Ed., Ch. 2
// =============================================================================

#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <iostream>
#include <cstdlib>
#include <ctime>
#include <vector>
#include <array>

// ----- Configuration --------------------------------------------------------
const int   WINDOW_W   = 800;
const int   WINDOW_H   = 800;
const int   NUM_POINTS = 100000;  // More points = denser fractal
// ---------------------------------------------------------------------------

// Vertex & Fragment shader source (inline for portability)
const char* vertexShaderSrc = R"(
    #version 330 core
    layout(location = 0) in vec2 aPos;
    void main() {
        gl_Position = vec4(aPos, 0.0, 1.0);
        gl_PointSize = 1.5;
    }
)";

const char* fragmentShaderSrc = R"(
    #version 330 core
    out vec4 FragColor;
    void main() {
        // Deep blue-violet gasket on black background
        FragColor = vec4(0.4, 0.2, 1.0, 1.0);
    }
)";

// ---------------------------------------------------------------------------
// compileShader: Compiles a GLSL shader and returns its ID.
// Prints error log on failure.
// ---------------------------------------------------------------------------
GLuint compileShader(GLenum type, const char* src) {
    GLuint shader = glCreateShader(type);
    glShaderSource(shader, 1, &src, nullptr);
    glCompileShader(shader);

    int success;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
    if (!success) {
        char log[512];
        glGetShaderInfoLog(shader, 512, nullptr, log);
        std::cerr << "Shader compile error: " << log << "\n";
    }
    return shader;
}

// ---------------------------------------------------------------------------
// createProgram: Links vertex + fragment shaders into a program.
// ---------------------------------------------------------------------------
GLuint createProgram(const char* vSrc, const char* fSrc) {
    GLuint vs  = compileShader(GL_VERTEX_SHADER,   vSrc);
    GLuint fs  = compileShader(GL_FRAGMENT_SHADER, fSrc);
    GLuint prog = glCreateProgram();
    glAttachShader(prog, vs);
    glAttachShader(prog, fs);
    glLinkProgram(prog);
    glDeleteShader(vs);
    glDeleteShader(fs);
    return prog;
}

// ---------------------------------------------------------------------------
// generateChaosGasket:
//   Implements the "Chaos Game" to produce Sierpinski Gasket points.
//   vertices[3] - the three corners of the bounding triangle (NDC coords)
//   numPts      - number of iterations
//   Returns a flat vector of {x, y} pairs.
// ---------------------------------------------------------------------------
std::vector<float> generateChaosGasket(
    const std::array<std::array<float,2>, 3>& vertices,
    int numPts)
{
    std::vector<float> pts;
    pts.reserve(numPts * 2);

    // Start at an arbitrary interior point
    float x = 0.0f, y = 0.0f;

    for (int i = 0; i < numPts; ++i) {
        // Pick a random vertex (0, 1, or 2)
        int v = std::rand() % 3;

        // Move halfway between current point and chosen vertex
        x = (x + vertices[v][0]) * 0.5f;
        y = (y + vertices[v][1]) * 0.5f;

        pts.push_back(x);
        pts.push_back(y);
    }
    return pts;
}

// ---------------------------------------------------------------------------
// framebufferSizeCallback: Keeps the viewport square on window resize.
// ---------------------------------------------------------------------------
void framebufferSizeCallback(GLFWwindow* /*win*/, int w, int h) {
    glViewport(0, 0, w, h);
}

// ===========================================================================
// main
// ===========================================================================
int main() {
    std::srand(static_cast<unsigned>(std::time(nullptr)));

    // --- GLFW init ----------------------------------------------------------
    if (!glfwInit()) {
        std::cerr << "Failed to initialise GLFW\n";
        return -1;
    }
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(
        WINDOW_W, WINDOW_H,
        "Sierpinski Gasket - 2D Chaos Game",
        nullptr, nullptr);
    if (!window) {
        std::cerr << "Failed to create GLFW window\n";
        glfwTerminate();
        return -1;
    }
    glfwMakeContextCurrent(window);
    glfwSetFramebufferSizeCallback(window, framebufferSizeCallback);

    // --- GLAD init ----------------------------------------------------------
    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
        std::cerr << "Failed to initialise GLAD\n";
        return -1;
    }
    glEnable(GL_PROGRAM_POINT_SIZE);

    // --- Shader program -----------------------------------------------------
    GLuint shaderProg = createProgram(vertexShaderSrc, fragmentShaderSrc);

    // --- Define the three triangle vertices (NDC: -1 to +1) ----------------
    // Classic upright equilateral triangle
    std::array<std::array<float,2>, 3> triVerts = {{
        {  0.0f,  0.9f },   // top
        { -0.9f, -0.9f },   // bottom-left
        {  0.9f, -0.9f }    // bottom-right
    }};

    // --- Generate chaos-game points -----------------------------------------
    std::vector<float> points = generateChaosGasket(triVerts, NUM_POINTS);

    // --- Upload geometry to GPU ---------------------------------------------
    GLuint VAO, VBO;
    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);

    glBindVertexArray(VAO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER,
                 points.size() * sizeof(float),
                 points.data(),
                 GL_STATIC_DRAW);

    // Attribute 0: vec2 position
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE,
                          2 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);

    // --- Render loop --------------------------------------------------------
    glClearColor(0.05f, 0.05f, 0.05f, 1.0f);   // near-black background

    while (!glfwWindowShouldClose(window)) {
        // ESC to quit
        if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
            glfwSetWindowShouldClose(window, true);

        glClear(GL_COLOR_BUFFER_BIT);

        glUseProgram(shaderProg);
        glBindVertexArray(VAO);
        glDrawArrays(GL_POINTS, 0, NUM_POINTS);

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    // --- Cleanup ------------------------------------------------------------
    glDeleteVertexArrays(1, &VAO);
    glDeleteBuffers(1, &VBO);
    glDeleteProgram(shaderProg);
    glfwTerminate();
    return 0;
}
