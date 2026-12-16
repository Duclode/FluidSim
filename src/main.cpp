//==============================================================================
// Fluid Simulation Project
// using OpenGL, GLFW, GLAD, ImGui, and GLM
//==============================================================================

// @global.includes
#include <Shader.h>
#include <camera.h>
#include <model.h>
#include <collision.h>

#include "imgui.h"
#include "imgui_impl_glfw.h"
#include "imgui_impl_opengl3.h"
#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>

#include <iostream>
#include <cmath>
#include <string>

//==============================================================================
// @global.callbacks
//==============================================================================
void framebuffer_size_callback(GLFWwindow* window, int width, int height);
void mouse_callback(GLFWwindow* window, double xpos, double ypos);
void scroll_callback(GLFWwindow* window, double xoffset, double yoffset);
void processInput(GLFWwindow* window);
void keyCallback(GLFWwindow* window, int key, int scancode, int action,
                 int mods);
unsigned int loadTexture(char const* path);
// toggle between camera and UI windows
void setInputMode(GLFWwindow* window, bool enableImgui);

//==============================================================================
// @global.functions
//==============================================================================
void drawBoundary(const Shader& shader, unsigned int boundaryVAO);
void detectCollisions(glm::vec2* positions, glm::vec2* velocities,
                      unsigned int numParticles, float damping);
void initParticles();

//==============================================================================
// @global.functions
//==============================================================================
void renderGUI();
void showFrameRateUI();
void UI2();

//==============================================================================
// @global.state_settings
//==============================================================================

// @window.globals
const unsigned int SCR_WIDTH{800};
const unsigned int SCR_HEIGHT{600};
ImVec4 clear_color{ImVec4(0.1f, 0.1f, 0.1f, 1.0f)};

// @cameras.globals
Camera freeCamera(glm::vec3(-4.2f, 5.8f, 7.5f), glm::vec3(0.0f, 1.0f, 0.0f),
                  -90.0f, -25.0f, STATIONARY);
// Camera pendulumCamera(glm::vec3(-3.8f, 1.9f, 0.25f), glm::vec3(0.0f, 1.0f,
// 0.0f), -90.0f, -25.0f, STATIONARY);
Camera* currentCamera = &freeCamera;
// float positionss[3] = {-5.00f, -3.41f, -3.25f};
int cameraID{0};

// mouse
bool firstMouse{true};
float lastX{SCR_WIDTH / 2.0f};
float lastY{SCR_HEIGHT / 2.0f};

// timing
float deltaTime{0.0f};  // Time between current frame and last frame
float lastFrame{0.0f};  // Time of last frame

// @lighting.globals

// @imgui.globals
bool window_2{false};
bool imguiMode{true};  // input mode

// @simulation.globals
bool runSimulation{false};
const float PI{3.14159265359f};
float GRAVITY{9.81f};
glm::vec2 boundarySize{15.0f, 10.0f}; // Size of the simulation boundary (width, height)
float collisionDamping{0.8f};
float particleRadius{1.0f};
float particleSpacing{0.1f};  // Spacing between particles in the grid layout
int numParticles{10};
glm::vec2 particlePositions[200] = {};
glm::vec2 particleVelocities[200] = {};

int main() {
    //==========================================================================
    // @app.init
    //==========================================================================

    // GLFW: initialize and configure
    // ------------------------------
    // glewExperimental = true;
    if (!glfwInit()) {
        fprintf(stderr, "Failed to initialise GLFW\n");
        return -1;
    }
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    // glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);

    //==========================================================================
    // @window.create
    //==========================================================================

    // glfw window creation
    // --------------------
    GLFWwindow* window = glfwCreateWindow(SCR_WIDTH, SCR_HEIGHT, "LearnOpenGL",
                                          nullptr, nullptr);
    if (window == nullptr) {
        std::cout << "Failed to create GLFW window" << std::endl;
        glfwTerminate();
        return -1;
    }
/* Create a windowed mode window and its OpenGL context */
#if defined(GLFW_WAYLAND_APP_ID)
    glfwWindowHintString(GLFW_WAYLAND_APP_ID, "themepark-app");
#endif
    glfwMakeContextCurrent(window);
    // glfwSwapInterval(1); // Enable vsync
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
    glfwSetCursorPosCallback(window, mouse_callback);
    glfwSetScrollCallback(window, scroll_callback);
    glfwSetKeyCallback(window, keyCallback);

    // tell GLFW to capture mouse
    setInputMode(window, true);

    //==========================================================================
    // @imgui.init
    //==========================================================================

    // Setup Dear ImGui context
    // ------------------------
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |=
        ImGuiConfigFlags_NavEnableKeyboard;  // Enable Keyboard Controls
    io.ConfigFlags |=
        ImGuiConfigFlags_NavEnableGamepad;  // Enable Gamepad Controls
    io.ConfigFlags |= ImGuiConfigFlags_NoMouseCursorChange;

    // Setup Platform/Renderer backends
    // Second param install_callback=true will install GLFW callbacks and chain
    // to existing ones.
    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplOpenGL3_Init();

    //==========================================================================
    // @gl.init
    //==========================================================================

    // glad: load all OpenGL function pointers
    // ---------------------------------------
    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
        std::cout << "Failed to initialize GLAD" << std::endl;
        return -1;
    }

    // configure global opengl state
    // -----------------------------
    // uncomment this call to draw in wireframe polygons.
    // glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
    glEnable(GL_DEPTH_TEST);
    // glEnable(GL_BLEND);
    // glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    // Cull triangles which normal is not towards the camera
    // glEnable(GL_CULL_FACE);
    //
    // tell stb_image.h to flip loaded texture's on the y-axis.
    stbi_set_flip_vertically_on_load(true);

    //==========================================================================
    // @shader.load
    // -------------------------------------------------------------------------
    // build and compile shader programs
    //==========================================================================

    Shader basicShader("shaders/glslfiles/shader.vert",
                       "shaders/glslfiles/shader.frag");

    //==========================================================================
    // @model.load
    //==========================================================================

    stbi_set_flip_vertically_on_load(false);
    // Model skyBoxNModel("assets/skyBox/skyN.obj");
    stbi_set_flip_vertically_on_load(true);

    // set up vertex data (and buffer(s)) and configure vertex attributes
    // ------------------------------------------------------------------
    // boundary box vertices
    // clang-format off
    float boundaryVertices[] = {
    // positions          // colors  
     0.5f,  0.5f, 0.0f,   1.0f, 0.0f, 0.0f,    // top right
     0.5f, -0.5f, 0.0f,   0.0f, 1.0f, 0.0f,    // bottom right
    -0.5f, -0.5f, 0.0f,   0.0f, 0.0f, 1.0f,    // bottom left
    -0.5f,  0.5f, 0.0f,   1.0f, 1.0f, 0.0f,    // top left 
    };

    // float cx = 0.0f;
    // float cy = 0.0f;
    constexpr unsigned int circleSegments {32};
    constexpr unsigned int circleVertexCount {circleSegments + 2};
    float vertices[circleVertexCount * 6] {};

    // Triangle-fan centre vertex.
    vertices[0] = 0.0f; // x
    vertices[1] = 0.0f; // y
    vertices[2] = 0.0f; // z
    vertices[3] = 0.0f; // red
    vertices[4] = 0.0f; // green
    vertices[5] = 1.0f; // blue

    for (unsigned int i {0}; i <= circleSegments; i++) {
        const float angle =
            (2.0f * PI * static_cast<float>(i)) / static_cast<float>(circleSegments);
        const unsigned int offset = (i + 1) * 6;

        vertices[offset] = std::cos(angle) * 0.5f;
        vertices[offset + 1] = std::sin(angle) * 0.5f;
        vertices[offset + 2] = 0.0f;
        vertices[offset + 3] = 0.0f;
        vertices[offset + 4] = 0.0f;
        vertices[offset + 5] = 1.0f;
    }

    // clang-format on
    //==========================================================================
    // @buffer.particle
    //==========================================================================

    unsigned int VBO{};
    unsigned int particleVAO{};
    glGenVertexArrays(1, &particleVAO);
    glGenBuffers(1, &VBO);

    glBindVertexArray(particleVAO);

    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);

    // position attribute
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float),
                          (void*)0);
    glEnableVertexAttribArray(0);
    // colour attribute
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float),
                          (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);

    //==========================================================================
    // @buffer.boundaryBox
    //==========================================================================
    unsigned int boundaryVAO{};
    unsigned int boundaryVBO{};
    glGenVertexArrays(1, &boundaryVAO);
    glGenBuffers(1, &boundaryVBO);

    glBindVertexArray(boundaryVAO);

    glBindBuffer(GL_ARRAY_BUFFER, boundaryVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(boundaryVertices), boundaryVertices,
                 GL_STATIC_DRAW);

    // position attribute
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float),
                          (void*)0);
    glEnableVertexAttribArray(0);
    // colour attribute
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float),
                          (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);

    // set to default
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);

    // shader configuration
    // --------------------

    int prevNumParticles = numParticles;
    float prevParticleRadius = particleRadius;
    float prevParticleSpacing = particleSpacing;
    initParticles();  // Initialize particle positions and velocities
    // render loop
    // -----------
    while (!glfwWindowShouldClose(window)) {
        // per-frame time logic
        // --------------------
        float currentFrame = static_cast<float>(glfwGetTime());
        deltaTime = currentFrame - lastFrame;
        lastFrame = currentFrame;

        glfwPollEvents();

        // input
        // -----
        processInput(window);

        // (Your code calls glfwPollEvents())
        // ...
        // Start the Dear ImGui frame
        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();

        // draw gui
        renderGUI();
        showFrameRateUI();

        //reinit particles if the number of particles has changed
        if (
            prevNumParticles != numParticles
            || prevParticleRadius != particleRadius
            || prevParticleSpacing != particleSpacing
        ) {
            initParticles();
            prevNumParticles = numParticles;
            prevParticleRadius = particleRadius;
            prevParticleSpacing = particleSpacing;
        }

        // render
        // ------
        glClearColor(clear_color.x * clear_color.w,
                     clear_color.y * clear_color.w,
                     clear_color.z * clear_color.w, clear_color.w);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        //======================================================================
        // @camera.matrices
        // ---------------------------------------------------------------------
        // camera/view transformations
        //======================================================================

        // glm::mat4 projection = glm::perspective(
        //     glm::radians(currentCamera->Zoom), (float)SCR_WIDTH /
        //     (float)SCR_HEIGHT, 0.1f, 300.0f
        // );
        // glm::mat4 view = currentCamera->GetViewMatrix();

        glm::mat4 projection = glm::perspective(
            glm::radians(45.0f), (float)SCR_WIDTH / (float)SCR_HEIGHT, 0.1f,
            300.0f);
        glm::mat4 view = glm::mat4(1.0f);
        view = glm::translate(view, glm::vec3(0.0f, 0.0f, -20.0f));

        //======================================================================
        // @renderer.particles
        //======================================================================

        // activate shader
        basicShader.use();
        basicShader.setMat4("projection", projection);
        basicShader.setMat4("view", view);

        // @renderer.particles
        glBindVertexArray(particleVAO);
        for (unsigned int i{0}; i < static_cast<unsigned int>(numParticles);
             i++) {
            glm::mat4 model{1.0f};
            if (runSimulation) {
                // Update particle positions based on velocity and gravity
                particleVelocities[i] +=
                    glm::vec2(0.0f, -1.0f) * GRAVITY * deltaTime;
                particlePositions[i] += particleVelocities[i] * deltaTime;
            }
            model =
                glm::translate(model, glm::vec3(particlePositions[i], 0.0f));

            model = glm::scale(model, glm::vec3(particleRadius));
            basicShader.setMat4("model", model);

            glDrawArrays(GL_TRIANGLE_FAN, 0, circleVertexCount);
        }

        detectCollisions(particlePositions, particleVelocities,
                         static_cast<unsigned int>(numParticles),
                         collisionDamping);

        //======================================================================
        // @renderer.boundary
        //======================================================================
        drawBoundary(basicShader, boundaryVAO);

        glBindVertexArray(0);  // no need to unbind it every time

        //======================================================================
        // @imgui.render
        // ---------------------------------------------------------------------
        // gui rendering
        //======================================================================
        ImGui::Render();
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

        // glfw: swap buffers and poll IO events (keys pressed/released, mouse
        // moved etc.)
        // -------------------------------------------------------------------
        glfwSwapBuffers(window);
    }

    //==========================================================================
    // @app.shutdown
    // -------------------------------------------------------------------------
    // optional: de-allocate all resources once they've outlived their purpose:
    //==========================================================================
    glDeleteVertexArrays(1, &particleVAO);
    glDeleteBuffers(1, &VBO);
    glDeleteProgram(basicShader.ID);
    glDeleteVertexArrays(1, &boundaryVAO);
    glDeleteBuffers(1, &boundaryVBO);

    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();

    // glfw: terminate, clearing all previously allocated GLFW resources.
    // ------------------------------------------------------------------
    glfwDestroyWindow(window);
    // free particle memory
    glfwTerminate();
    return 0;
}
//==============================================================================
// @particles.init
// -----------------------------------------------------------------------------
// Initializes the particle system with the specified parameters.
//==============================================================================
void initParticles() {
    // place particles in a grid layout
    // particlesPerRow: number of particles in each row (closest integer <=
    // sqrt(numParticles))
    int particlesPerRow = static_cast<int>(std::sqrt(numParticles));
    if (particlesPerRow < 1) particlesPerRow = 1;
    // particlesPerCol: number of rows needed to fit all particles
    int particlesPerCol = (numParticles - 1) / particlesPerRow + 1;
    // spacing is the center-to-center distance between particles (diameter +
    // extra spacing)
    float spacing = particleRadius + particleSpacing;
    particlePositions[200] = {};
    particleVelocities[200] = {};

    for (int i{0}; i < numParticles; ++i) {
        float x =
            (i % particlesPerRow - particlesPerRow / 2.0f + 0.5f) * spacing;
        float y =
            (i / particlesPerRow - particlesPerCol / 2.0f + 0.5f) * spacing;
        particlePositions[i] = glm::vec2(x, y);
        particleVelocities[i] = glm::vec2(0.0f, 0.0f);
    }
}

//==============================================================================
// @particles.collisions
// -----------------------------------------------------------------------------
// Detects collisions between particles and the ground plane (y=0) and updates
// their positions and velocities accordingly.
//==============================================================================
void detectCollisions(glm::vec2* positions, glm::vec2* velocities,
                      unsigned int numParticles, float damping) {
    // Adjust for particle radius
    glm::vec2 halfBoundary = (boundarySize - glm::vec2(particleRadius)) / 2.0f;
    for (unsigned int i{0}; i < numParticles; ++i) {
        if (std::abs(positions[i].x) >= halfBoundary.x) {
            positions[i].x = std::copysign(halfBoundary.x, positions[i].x);
            velocities[i].x *= -damping;
        }
        if (std::abs(positions[i].y) >= halfBoundary.y) {
            positions[i].y = std::copysign(halfBoundary.y, positions[i].y);
            velocities[i].y *= -damping;
        }
    }
}

//==============================================================================
// @renderer.boundary
// -----------------------------------------------------------------------------
// Draws the simulation boundary as a rectangle using the provided shader.
//==============================================================================
void drawBoundary(const Shader& shader, unsigned int boundaryVAO) {
    // Draw the boundary as a rectangle
    glm::mat4 model{1.0f};
    model = glm::scale(model, glm::vec3(boundarySize.x, boundarySize.y, 1.0f));
    shader.setMat4("model", model);

    // Assuming you have a VAO for a unit square centered at the origin
    glBindVertexArray(boundaryVAO);
    glDrawArrays(GL_LINE_LOOP, 0, 4);  // Draw the rectangle as a line loop
    glBindVertexArray(0);
}

//==============================================================================
// @input.keyboard
// -----------------------------------------------------------------------------
// glfw: whenever the window size changed (by OS or user resize) this callback
// function executes
//==============================================================================
void processInput(GLFWwindow* window) {
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        glfwSetWindowShouldClose(window, true);
}

//==============================================================================
// @input.hotkeys
// -----------------------------------------------------------------------------
// Triggers exactly once per key press
//==============================================================================
void keyCallback(GLFWwindow* window, int key, int scancode, int action,
                 int mods) {
    // suppress -Wunused-parameter
    (void)window;
    (void)scancode;
    (void)mods;

    // toggles input mode between the camera and the UI windows
    if (key == GLFW_KEY_M && action == GLFW_PRESS) {
        setInputMode(window, !imguiMode);
    }
}

//==============================================================================
// @window.resize
// -----------------------------------------------------------------------------
// process all input: query GLFW whether relevant keys are pressed/released this
// frame and react accordingly
//==============================================================================
void framebuffer_size_callback(GLFWwindow* window, int width, int height) {
    (void)window;  // suppress -Wunused-parameter
    // make sure the viewport matches the new window dimensions; note that width
    // and height will be significantly larger than specified on retina
    // displays.
    glViewport(0, 0, width, height);
}

//==============================================================================
// @input.mouse
// -----------------------------------------------------------------------------
// process mouse input
//==============================================================================
void mouse_callback(GLFWwindow* window, double xposIn, double yposIn) {
    (void)window;  // suppress -Wunused-parameter

    if (imguiMode) return;

    float xpos{static_cast<float>(xposIn)};
    float ypos{static_cast<float>(yposIn)};

    if (firstMouse) {
        lastX = xpos;
        lastY = ypos;
        firstMouse = false;
    }

    float xoffset{xpos - lastX};
    float yoffset{lastY -
                  ypos};  // reversed since y-coordinates go from bottom to top
    lastX = xpos;
    lastY = ypos;

    freeCamera.ProcessMouseMovement(xoffset, yoffset);
}

//==============================================================================
// @input.mode
//==============================================================================
void setInputMode(GLFWwindow* window, bool enableImgui) {
    imguiMode = enableImgui;

    if (imguiMode) {
        // Give mouse control to ImGui
        glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_NORMAL);
    } else {
        // Capture mouse for FPS camera and make the transition feel smooth
        glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
        glfwFocusWindow(window);
        glfwSetCursorPos(window, static_cast<float>(SCR_WIDTH) / 2.0,
                         static_cast<float>(SCR_HEIGHT) / 2.0);

        lastX = static_cast<float>(SCR_WIDTH) / 2.0f;
        lastY = static_cast<float>(SCR_HEIGHT) / 2.0f;
        firstMouse = true;
    }
}

//==============================================================================
// @input.scroll
// -----------------------------------------------------------------------------
// glfw: whenever the mouse scroll wheel scrolls, this callback is called
//==============================================================================
void scroll_callback(GLFWwindow* window, double xoffset, double yoffset) {
    (void)window;   // suppress -Wunused-parameter
    (void)xoffset;  // suppress -Wunused-parameter
    freeCamera.ProcessMouseScroll(static_cast<float>(yoffset));
}

//==============================================================================
// @texture.load
// -----------------------------------------------------------------------------
// utility function for loading a 2D texture from file
//==============================================================================
unsigned int loadTexture(const char* path) {
    unsigned int textureID{};
    glGenTextures(1, &textureID);

    int width{};
    int height{};
    int nrComponents{};
    unsigned char* data{stbi_load(path, &width, &height, &nrComponents, 0)};
    if (data) {
        GLenum format{};
        if (nrComponents == 1)
            format = GL_RED;
        else if (nrComponents == 3)
            format = GL_RGB;
        else if (nrComponents == 4)
            format = GL_RGBA;

        glBindTexture(GL_TEXTURE_2D, textureID);
        glTexImage2D(GL_TEXTURE_2D, 0, format, width, height, 0, format,
                     GL_UNSIGNED_BYTE, data);
        glGenerateMipmap(GL_TEXTURE_2D);

        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER,
                        GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

        stbi_image_free(data);
    } else {
        std::cout << "Texture failed to load at path: " << path << std::endl;
        stbi_image_free(data);
    }

    return textureID;
}

//==============================================================================
// @imgui.main_window
//==============================================================================
void renderGUI() {
    // 2. Show a simple window that we create ourselves. We use a Begin/End pair
    // to create a named window.
    {
        ImGui::Begin("Fluid Simulation", NULL,
                     ImGuiWindowFlags_AlwaysAutoResize);
        ImGui::Text("Input mode: %s", imguiMode ? "GUI" : "Camera");
        ImGui::Text("Press M to switch modes");
        ImGui::Checkbox("Edit Lights Window", &window_2);
        ImGui::ColorEdit3(
            "clear color",
            (float*)&clear_color);  // Edit 3 floats representing a color
        ImGui::SliderFloat("Gravity", &GRAVITY, 0.0f, 20.0f);
        ImGui::SliderFloat("Particle Radius", &particleRadius, 0.1f, 1.0f);
        ImGui::SliderInt("Number of Particles", &numParticles, 1, 100);
        ImGui::SliderFloat("Particle Spacing", &particleSpacing, 0.0f, 1.0f);
        ImGui::SliderFloat("Collision Damping", &collisionDamping, 0.0f, 1.0f);
        // boundary size sliders
        ImGui::SliderFloat2("Boundary Size", glm::value_ptr(boundarySize), 1.0f,
                            50.0f);
        ImGui::Text("Boundary Size: %.2f x %.2f", boundarySize.x,
                    boundarySize.y);
        if (ImGui::Button("Run Simulation")) {
            runSimulation = true;
        }
        ImGui::SameLine();
        if (ImGui::Button("Pause")) {
            runSimulation = false;
        }
        if (ImGui::Button("Reset")) {
            initParticles();
        }
        // ImGui::Text("Position, R: %f, G: %f, B: %f", positionss[0],
        // positionss[1], positionss[2]); // TODO
        // ImGui::DragFloat3("Positionss", positionss, 0.01f, -10.0f, 10.0f,
        // "%.3f", ImGuiSliderFlags_None);

        ImGui::End();
    }

    // 3. Show another simple window.
    if (window_2) {
        UI2();
    }
}

//==============================================================================
// @imgui.fps
//==============================================================================
void showFrameRateUI() {
    static int location{3};
    ImGuiIO& io = ImGui::GetIO();
    ImGuiWindowFlags window_flags =
        ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_AlwaysAutoResize |
        ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoFocusOnAppearing |
        ImGuiWindowFlags_NoNav;
    const float PAD{10.0f};
    const ImGuiViewport* viewport = ImGui::GetMainViewport();
    ImVec2 work_pos =
        viewport->WorkPos;  // Use work area to avoid menu-bar/task-bar, if any!
    ImVec2 work_size = viewport->WorkSize;
    ImVec2 window_pos, window_pos_pivot;
    window_pos.x =
        (location & 1) ? (work_pos.x + work_size.x - PAD) : (work_pos.x + PAD);
    window_pos.y =
        (location & 2) ? (work_pos.y + work_size.y - PAD) : (work_pos.y + PAD);
    window_pos_pivot.x = (location & 1) ? 1.0f : 0.0f;
    window_pos_pivot.y = (location & 2) ? 1.0f : 0.0f;
    ImGui::SetNextWindowPos(window_pos, ImGuiCond_Always, window_pos_pivot);
    window_flags |= ImGuiWindowFlags_NoMove;
    ImGui::SetNextWindowBgAlpha(0.35f);  // Transparent background
    if (ImGui::Begin("FPS Gui", NULL, window_flags)) {
        ImGui::Text("FPS\n");
        ImGui::Separator();
        ImGui::Text("%.3f ms/frame (%.1f FPS)", 1000.0f / io.Framerate,
                    io.Framerate);
    }
    ImGui::End();
}

//==============================================================================
// @imgui.UI2
//==============================================================================
void UI2() {
    // Pass a pointer to our bool variable (the window will have a closing
    // button that will clear the bool when clicked)
    ImGui::Begin("Win 2", &window_2, ImGuiWindowFlags_AlwaysAutoResize);
    ImGui::Text("Win 2");

    // static ImGuiSliderFlags sliderFlags{ImGuiSliderFlags_None};
    static ImGuiTreeNodeFlags nodeFlags{ImGuiTreeNodeFlags_SpanAvailWidth |
                                        ImGuiTreeNodeFlags_Framed};
    if (ImGui::TreeNodeEx("Node 1", nodeFlags)) {
        ImGui::Text("Placeholder");
        ImGui::TreePop();
    }
    if (ImGui::TreeNodeEx("Node 2", nodeFlags)) {
        ImGui::Text("Placeholder");
        ImGui::TreePop();
    }
    if (ImGui::TreeNodeEx("Node 3", nodeFlags)) {
        ImGui::Text("Placeholder");
        ImGui::TreePop();
    }

    if (ImGui::Button("Close Me")) window_2 = false;

    ImGui::End();
}
