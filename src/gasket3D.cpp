// =============================================================================
// gasket3D.cpp
// Sierpinski Gasket - Version 3: 3D Recursive Tetrahedron Subdivision
//
// Algorithm: Start with one tetrahedron (4 triangular faces). Compute the
// midpoint of each edge to split it into 4 smaller tetrahedra. Discard the
// central one and recurse into the 4 corner tetrahedra. Each leaf tetrahedron
// is rendered as 4 triangles with face-based shading for depth perception.
//
// Controls: LEFT/RIGHT arrow keys rotate the model.
//
// Reference: Angel & Shreiner, "Interactive Computer Graphics", 7th Ed., Ch. 2
// =============================================================================

#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <iostream>
#include <vector>
#include <array>
#include <cmath>

// ----- Configuration --------------------------------------------------------
const int   WINDOW_W       = 900;
const int   WINDOW_H       = 900;
const int   RECURSION_DEPTH = 4;    // 3–5 is a good visual range
const float ROTATION_SPEED  = 1.5f; // degrees per frame on key-hold
// ---------------------------------------------------------------------------

using Vec3 = std::array<float, 3>;

// ---------------------------------------------------------------------------
// Inline shaders
// The vertex shader accepts a 2D rotation matrix via uniform so we can spin
// the gasket around the Y-axis interactively.
// ---------------------------------------------------------------------------
const char* vertexShaderSrc = R"(
    #version 330 core
    layout(location = 0) in vec3 aPos;
    layout(location = 1) in vec3 aColor;

    uniform float uAngle;   // rotation angle in radians (Y-axis)

    out vec3 vColor;

    void main() {
        // Manual Y-axis rotation
        float c = cos(uAngle);
        float s = sin(uAngle);
        vec3 rotated = vec3(
            c * aPos.x + s * aPos.z,
            aPos.y,
           -s * aPos.x + c * aPos.z
        );

        // Simple perspective-like divide
        float z = rotated.z * 0.3 + 1.2;
        gl_Position = vec4(rotated.x / z, rotated.y / z, rotated.z, 1.0);
        vColor = aColor;
    }
)";

const char* fragmentShaderSrc = R"(
    #version 330 core
    in  vec3 vColor;
    out vec4 FragColor;
    void main() {
        FragColor = vec4(vColor, 1.0);
    }
)";

// ---------------------------------------------------------------------------
// Per-face colours for the four tetrahedron faces (gives a 3D look)
// ---------------------------------------------------------------------------
const Vec3 FACE_COLORS[4] = {
    { 1.0f, 0.2f, 0.2f },   // red
    { 0.2f, 1.0f, 0.3f },   // green
    { 0.2f, 0.5f, 1.0f },   // blue
    { 1.0f, 0.9f, 0.1f }    // yellow
};

// Storage for interleaved {pos(3), color(3)} vertex data
std::vector<float> g_vertices;

// ---------------------------------------------------------------------------
// midpoint3: Average of two 3D points.
// ---------------------------------------------------------------------------
Vec3 midpoint3(const Vec3& a, const Vec3& b) {
    return { (a[0]+b[0])*0.5f, (a[1]+b[1])*0.5f, (a[2]+b[2])*0.5f };
}

// ---------------------------------------------------------------------------
// emitTriangle: Pushes a coloured triangle into g_vertices.
// ---------------------------------------------------------------------------
void emitTriangle(const Vec3& a, const Vec3& b, const Vec3& c,
                  const Vec3& col)
{
    for (auto& v : {a, b, c}) {
        g_vertices.push_back(v[0]);
        g_vertices.push_back(v[1]);
        g_vertices.push_back(v[2]);
        g_vertices.push_back(col[0]);
        g_vertices.push_back(col[1]);
        g_vertices.push_back(col[2]);
    }
}

// ---------------------------------------------------------------------------
// divideTetra: Recursively subdivides a tetrahedron.
//   a,b,c,d - the four vertices
//   depth   - remaining recursion depth
// ---------------------------------------------------------------------------
void divideTetra(const Vec3& a, const Vec3& b,
                 const Vec3& c, const Vec3& d, int depth)
{
    if (depth == 0) {
        // Leaf: draw all 4 triangular faces with distinct colours
        emitTriangle(a, b, c, FACE_COLORS[0]);
        emitTriangle(a, c, d, FACE_COLORS[1]);
        emitTriangle(a, b, d, FACE_COLORS[2]);
        emitTriangle(b, c, d, FACE_COLORS[3]);
        return;
    }

    // Compute the 6 edge midpoints
    Vec3 ab = midpoint3(a, b);
    Vec3 ac = midpoint3(a, c);
    Vec3 ad = midpoint3(a, d);
    Vec3 bc = midpoint3(b, c);
    Vec3 bd = midpoint3(b, d);
    Vec3 cd = midpoint3(c, d);

    // Recurse into the 4 corner tetrahedra (skip the central octahedron)
    divideTetra( a, ab, ac, ad, depth - 1);
    divideTetra(ab,  b, bc, bd, depth - 1);
    divideTetra(ac, bc,  c, cd, depth - 1);
    divideTetra(ad, bd, cd,  d, depth - 1);
}

// ---------------------------------------------------------------------------
// Shader helpers (same pattern as other files)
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
    GLuint v = compileShader(GL_VERTEX_SHADER,   vs);
    GLuint f = compileShader(GL_FRAGMENT_SHADER, fs);
    GLuint p = glCreateProgram();
    glAttachShader(p,v); glAttachShader(p,f); glLinkProgram(p);
    glDeleteShader(v); glDeleteShader(f);
    return p;
}
void framebufferSizeCallback(GLFWwindow*, int w, int h) {
    glViewport(0, 0, w, h);
}

// Global rotation angle (modified by key input)
float g_angle = 0.0f;

// ===========================================================================
// main
// ===========================================================================
int main() {
    // GLFW / context setup
    if (!glfwInit()) { std::cerr << "GLFW init failed\n"; return -1; }
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_SAMPLES, 4);   // 4× MSAA for smoother edges

    GLFWwindow* window = glfwCreateWindow(
        WINDOW_W, WINDOW_H,
        "Sierpinski Gasket - 3D Tetrahedron  [LEFT/RIGHT to rotate]",
        nullptr, nullptr);
    if (!window) { glfwTerminate(); return -1; }
    glfwMakeContextCurrent(window);
    glfwSetFramebufferSizeCallback(window, framebufferSizeCallback);

    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
        std::cerr << "GLAD init failed\n"; return -1;
    }

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_MULTISAMPLE);

    GLuint prog = createProgram(vertexShaderSrc, fragmentShaderSrc);

    // --- Define the initial tetrahedron in 3D space -------------------------
    // Vertices chosen so the tetrahedron is roughly centred at the origin
    Vec3 v0 = {  0.0f,  0.9f,  0.0f };
    Vec3 v1 = {  0.0f, -0.5f,  0.9f };
    Vec3 v2 = { -0.9f, -0.5f, -0.45f};
    Vec3 v3 = {  0.9f, -0.5f, -0.45f};

    divideTetra(v0, v1, v2, v3, RECURSION_DEPTH);

    int numVerts = static_cast<int>(g_vertices.size()) / 6;  // 6 floats/vertex

    // --- Upload to GPU ------------------------------------------------------
    GLuint VAO, VBO;
    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);

    glBindVertexArray(VAO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER,
                 g_vertices.size() * sizeof(float),
                 g_vertices.data(), GL_STATIC_DRAW);

    // Attribute 0: position (xyz)
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE,
                          6 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    // Attribute 1: colour (rgb)
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE,
                          6 * sizeof(float), (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);

    glBindVertexArray(0);

    GLint angleLoc = glGetUniformLocation(prog, "uAngle");

    // --- Render loop --------------------------------------------------------
    glClearColor(0.08f, 0.08f, 0.12f, 1.0f);

    while (!glfwWindowShouldClose(window)) {
        glfwPollEvents();

        // Keyboard controls
        if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
            glfwSetWindowShouldClose(window, true);
        if (glfwGetKey(window, GLFW_KEY_LEFT) == GLFW_PRESS)
            g_angle -= ROTATION_SPEED * (3.14159f / 180.0f);
        if (glfwGetKey(window, GLFW_KEY_RIGHT) == GLFW_PRESS)
            g_angle += ROTATION_SPEED * (3.14159f / 180.0f);

        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        glUseProgram(prog);
        glUniform1f(angleLoc, g_angle);
        glBindVertexArray(VAO);
        glDrawArrays(GL_TRIANGLES, 0, numVerts);

        glfwSwapBuffers(window);
    }

    glDeleteVertexArrays(1, &VAO);
    glDeleteBuffers(1, &VBO);
    glDeleteProgram(prog);
    glfwTerminate();
    return 0;
}
