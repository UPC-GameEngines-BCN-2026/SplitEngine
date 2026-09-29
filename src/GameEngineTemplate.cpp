#include <iostream>
#include <sstream>
#include <iomanip>

// OpenGL
#include <glad/glad.h>
#include <SDL3/SDL.h>

// GLM
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

// ImGui
#include "imgui.h"
#include "imgui_impl_sdl3.h"
#include "imgui_impl_opengl3.h"
#include "imgui_internal.h"

#include "ImGuizmo.h"

#include "Utility/Log.h"
#include "Windows/ConfigurationWindow.h"
#include "Windows/Console.h"
#include <Windows/AboutWindow.h>
#include <Windows/WindowsManagerSystem.h>
#include "Windows/Config.h"

#include "Utility/Timer.h"
#include "Utility/PerfTimer.h"

#include "Camera/SceneCameraContoller.h"
#include "Utility/Json.h"

#include "GameObjects/Cube.h" //testing
#include "GameObjects/GameObjectManager.h"

// Setup VS and PS in GLSL
const char* vertexShaderSource = "\n"
"#version 460 core\n"
"layout (location = 0) in vec3 inPos;\n"
"layout (location = 1) in vec3 inColor;\n"
"out vec3 vertexColor;\n"
"uniform mat4 modelViewProj;\n"
"void main()\n"
"{\n"
"gl_Position = modelViewProj * vec4(inPos, 1.0);\n"
"vertexColor = inColor;\n"
"}\0";

const char* fragmentShaderSource = "\n"
"#version 460 core\n"
"in vec3 vertexColor;\n"
"uniform float isOutline;\n"
"uniform float brightness;\n"
"out vec4 FragColor;\n"
"void main()\n"
"{\n"
"   FragColor = vec4(vertexColor * brightness, 1.0f) + vec4(isOutline, isOutline, isOutline, isOutline);\n"
"}\0";

#define PI 3.1415926535

std::shared_ptr<GameObjectManager> gameObjectManager = std::make_shared<GameObjectManager>();

//public variables for game objects

struct FrameBufferObject
{
    GLuint FBO_ID = 0;
    GLuint RENDER_TO_TEXTURE_ID = 0;
    GLuint RBO_DEPTH_STENCIL_ID = 0;

};

void CreateFBO(int width, int height, FrameBufferObject& frameBufferObject, bool recreate)
{
    // Create frame buffer object if it didnt exist
    if (frameBufferObject.FBO_ID == 0)
    {
        // Create FrameBuffer objects
        glGenFramebuffers(1, &frameBufferObject.FBO_ID);
        glBindFramebuffer(GL_FRAMEBUFFER, frameBufferObject.FBO_ID);

        glGenTextures(1, &frameBufferObject.RENDER_TO_TEXTURE_ID);
        glBindTexture(GL_TEXTURE_2D, frameBufferObject.RENDER_TO_TEXTURE_ID);

        glGenRenderbuffers(1, &frameBufferObject.RBO_DEPTH_STENCIL_ID);
        glBindRenderbuffer(GL_RENDERBUFFER, frameBufferObject.RBO_DEPTH_STENCIL_ID);

        // Setup texture filtering params
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

        // Attach color + depth&stencil buffers
        // We can attach more than one color fragment shader output simultanously. For our purpose, we only attach one. 
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, frameBufferObject.RENDER_TO_TEXTURE_ID, 0);
        glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_STENCIL_ATTACHMENT, GL_RENDERBUFFER, frameBufferObject.RBO_DEPTH_STENCIL_ID);
    }

    // Bind Render to Texture for resizing
    glBindTexture(GL_TEXTURE_2D, frameBufferObject.RENDER_TO_TEXTURE_ID);
    // glTexImage2D only reallocates color data within GPU memory inside existing ID
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);

    // Bind Depth&Stencil for resizing
    glBindRenderbuffer(GL_RENDERBUFFER, frameBufferObject.RBO_DEPTH_STENCIL_ID);
    // glRenderbufferStorage only reallocates depth&stencil data within GPU memory inside existing ID
    glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH24_STENCIL8, width, height);

    // Validation for creation/reuse of frame buffer
    glBindFramebuffer(GL_FRAMEBUFFER, frameBufferObject.FBO_ID);
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
    {
        LOG_ERROR("Frame buffer incomplete");
    }
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}
    
int main()
 { 
    // Window Resolution
    const int SCREEN_WIDTH = 1920;
    const int SCREEN_HEIGHT = 1080;

    // Init SDL
    if (!SDL_Init(SDL_INIT_VIDEO))
    {
        return -1;
    }

    // Setup Min/Major version for using OpenGL 4.6
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 4);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 6);

    // Set Core Profile Mode
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);

    // Create OpenGL window using SDL
    SDL_WindowFlags flags = SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE | SDL_WINDOW_MAXIMIZED;
    SDL_Window* window = SDL_CreateWindow("Split Engine", SCREEN_WIDTH, SCREEN_HEIGHT, flags);

    WindowsManagerSystem* windowsManager = new WindowsManagerSystem();
    windowsManager->GetWindow("Configuration")->SetWindow(window);
    SetConsole(windowsManager->GetConsole()); // Set Console to WindowsManagerSystem so that we can use LOG

    const char* iconPath = "Assets/EngineIcon.bmp";
    SDL_Surface* iconSurface = SDL_LoadBMP(iconPath);
    if (iconSurface == nullptr) LOG_WARNING("Engine Icon not found in %s", iconPath);
    else
    {
        SDL_SetWindowIcon(window, iconSurface);
        SDL_DestroySurface(iconSurface);
    }

    // Early out if window not valid
    if (window == nullptr)
    {
        SDL_Quit();
        return -1;
    }

    // OpenGL is context based and thread local
    // Link OpenGL context to SDL, after this you can load OpenGL functions and start rendering
    // Multi-threading -> Define multiple context and make them current
    SDL_GLContext glContext = SDL_GL_CreateContext(window);
    if (!glContext)
    {
        SDL_DestroyWindow(window);
        SDL_Quit();
        return -1;
    }

    // Init all OpenGL function pointers at runtime (not linked at compile time)
    gladLoadGL();

    // Used for mapping NDC coordinates (-1.0f to 1.0f) to pixel coordinates (e.g. 1920x1080)
    glViewport(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT);

    // IMGUI
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImPlot::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;     // Enable Keyboard Controls
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableGamepad;      // Enable Gamepad Controls
    io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;         // Enable Docking

    // Setup Platform/Renderer backends
    ImGui_ImplSDL3_InitForOpenGL(window, glContext);
    ImGui_ImplOpenGL3_Init();

    // Create & compile vertex and fragment shaders
    GLuint vertexShader = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vertexShader, 1, &vertexShaderSource, NULL);
    glCompileShader(vertexShader);

    GLuint fragmentShader = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fragmentShader, 1, &fragmentShaderSource, NULL);
    glCompileShader(fragmentShader);

    // Create Program and bind shaders
    GLuint shaderProgram = glCreateProgram();
    glAttachShader(shaderProgram, vertexShader);
    glAttachShader(shaderProgram, fragmentShader);
    glLinkProgram(shaderProgram);

    // Delete shaders since we've created a program already and they are contained there
    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);

    //Loading entities test
    gameObjectManager->Start();
    std::shared_ptr<Cube> cube = std::make_shared<Cube>();
    cube->CreateCube(shaderProgram,4.0f,1.0f,2.0f,{0.0f,0.0f,0.7f});
    gameObjectManager->AddGameObject(cube);


    // Local Space

    ////CUBE
    //float h = 1.0f; //height
    //float w = 1.0f; //width
    //float d = 1.0f; //depth
    //std::vector<GLfloat> cuberVertices =
    //{
    ////  Position                      Color
    //    -0.5f*w, -0.5f*h, -0.5f*d,    1.0f, 0.0f, 0.0f,
    //    0.5f*w, -0.5f*h, -0.5f*d,     0.0f, 1.0f, 0.0f,
    //    0.5f*w, 0.5f*h, -0.5f*d,      0.0f, 0.0f, 1.0f,
    //    -0.5f*w, 0.5f*h, -0.5f*d,     1.0f, 0.0f, 0.0f,
    //    -0.5f*w, -0.5f*h, 0.5f*d,     0.0f, 1.0f, 1.0f,
    //    0.5f*w, -0.5f*h, 0.5f*d,      1.0f, 1.0f, 0.0f,
    //    0.5f*w, 0.5f*h, 0.5f*d,       1.0f, 0.0f, 1.0f,
    //    -0.5f*w, 0.5f*h, 0.5f*d,      1.0f, 1.0f, 1.0f,
    //};

    //const unsigned int NUM_INDICES = 36;
    //std::vector<GLint> cubeIndices =
    //{
    //    // Top face
    //    3, 2, 6,
    //    6, 7, 3,
    //    // Bottom face
    //    0, 1, 5,
    //    5, 4, 0,
    //    // Left face
    //    0, 4, 7,
    //    7, 3, 0,
    //    // Right face
    //    1, 5, 6,
    //    6, 2, 1,
    //    // Back face
    //    0, 1, 2,
    //    2, 3, 0,
    //    // Front face
    //    4, 5, 6,
    //    6, 7, 4,
    //};


    ////PLANE
    //float w = 1.0f; //width
    //float d = 1.0f; //depth
    //float h = 0.5f; //for testing
    //std::vector<GLfloat> planeVertices =
    //{
    ////  Position                      Color
    //    -0.5f*w, h, -0.5f*d,    1.0f, 0.0f, 0.0f,
    //    0.5f*w, h, -0.5f*d,     0.0f, 1.0f, 0.0f,
    //    -0.5f*w, 0.0f, 0.5f*d,     0.0f, 0.0f, 1.0f,
    //    0.5f*w, 0.0f, 0.5f*d,      1.0f, 0.0f, 0.0f,
    //};

    //const unsigned int NUM_INDICES = 36;
    //std::vector<GLint> planceIndices =
    //{
    //    // Face
    //    0, 1, 2,
    //    2, 1, 3,
    //};

    
   // //CYLINDER
   //     int sectorCount = 32; //sectors
   // float rT = 1.0f; //radius top
   // float rB = 1.0f; //radius base
   // float h = 2.0f; //height
   // std::vector<float> c = {1.0f,0.0f,0.0f}; //color (Red)

   // std::vector<GLfloat> cilynderVertices;
   // std::vector<GLuint> cilynderIndices;

   //GLfloat x, y, z;                              // vertex position

   //GLfloat sectorStep = 2 * PI / sectorCount;
   //GLfloat sectorAngle;

   //z = 0.5f * h;

   ////first vertex
   //cilynderVertices.push_back(0.0f);
   //cilynderVertices.push_back(z);
   //cilynderVertices.push_back(0.0f);
   //cilynderVertices.push_back(c[0]);
   //cilynderVertices.push_back(c[1]);
   //cilynderVertices.push_back(c[2]);

   //for (int j = 0; j < sectorCount; ++j)
   //{
   //    sectorAngle = j * sectorStep;           // starting from 0 to 2pi

   //    // vertex position (x, y, z)
   //    x = rT*cosf(sectorAngle);             // r * cos(u) * cos(v)
   //    y = rT*sinf(sectorAngle);             // r * cos(u) * sin(v)
   //    cilynderVertices.push_back(y);
   //    cilynderVertices.push_back(z);
   //    cilynderVertices.push_back(x);
   //    cilynderVertices.push_back(c[0]);
   //    cilynderVertices.push_back(c[1]);
   //    cilynderVertices.push_back(c[2]);
   //}

   //z = 0.5f * -h;

   //for (int j = 0; j < sectorCount; ++j)
   //{
   //    sectorAngle = j * sectorStep;           // starting from 0 to 2pi

   //    // vertex position (x, y, z)
   //    x = rB*cosf(sectorAngle);             // r * cos(u) * cos(v)
   //    y = rB*sinf(sectorAngle);             // r * cos(u) * sin(v)
   //    cilynderVertices.push_back(y);
   //    cilynderVertices.push_back(z);
   //    cilynderVertices.push_back(x);
   //    cilynderVertices.push_back(c[0]);
   //    cilynderVertices.push_back(c[1]);
   //    cilynderVertices.push_back(c[2]);
   //}

   //cilynderVertices.push_back(0.0f);
   //cilynderVertices.push_back(z);
   //cilynderVertices.push_back(0.0f);
   //cilynderVertices.push_back(c[0]);
   //cilynderVertices.push_back(c[1]);
   //cilynderVertices.push_back(c[2]);
   //  
   //int k1 = 0;
   //int k2 = 1;
   //int k1Initial, k2Initial;
   //bool last = false;

   //for (int i = 0; i < sectorCount; ++i) {
   //    cilynderIndices.push_back(k1);
   //    cilynderIndices.push_back(k2);
   //    cilynderIndices.push_back((k2%sectorCount) + 1);
   //    ++k2;
   //}

   //for (int i = 1; i < 3; ++i)
   //{
   //    k1 = 1 + (sectorCount*(i-1));     // beginning of current stack
   //    k2 = k1 + sectorCount;            // beginning of next stack
   //    k1Initial = k1;
   //    k2Initial = k2;

   //    for (int j = 0; j < sectorCount; ++j)
   //    {
   //        cilynderIndices.push_back(k1);
   //        if (k1 == (k2Initial - 1)) last = true;
   //        if (last) {
   //            cilynderIndices.push_back(k2Initial);
   //            cilynderIndices.push_back(k1Initial);
   //        }
   //        else {
   //            cilynderIndices.push_back(k2 + 1);
   //            cilynderIndices.push_back(k1 + 1);
   //        }

   //        cilynderIndices.push_back(k1);
   //        cilynderIndices.push_back(k2);
   //        if (last) {
   //            cilynderIndices.push_back(k2Initial);
   //            last = false;
   //        }
   //        else cilynderIndices.push_back(k2 + 1);

   //        ++k1;
   //        ++k2;
   //    } 
   //}
   //for (int i = 0; i < sectorCount; ++i) {
   //    cilynderIndices.push_back(k2);
   //    cilynderIndices.push_back(k1 + i);
   //    cilynderIndices.push_back(k1 + ((i + 1) % sectorCount));
   //}
   //const unsigned int NUM_INDICES = cilynderIndices.size();


    //SPHERE
    int sectorCount = 32; //sectors
    int stackCount = 16; //stack
    float r = 1.0f; //radius
    std::vector<float> c = {1.0f,0.0f,0.0f}; //color (Red)

    std::vector<GLfloat> sphereVertices;
    std::vector<GLuint> sphereIndices;


    GLfloat x, y, z, xy;                              // vertex position

    GLfloat sectorStep = 2 * PI / sectorCount;
    GLfloat stackStep = PI / stackCount;
    GLfloat sectorAngle, stackAngle;

    //first vertex
    sphereVertices.push_back(0.0f);
    sphereVertices.push_back(r);
    sphereVertices.push_back(0.0f);
    sphereVertices.push_back(c[0]);
    sphereVertices.push_back(c[1]);
    sphereVertices.push_back(c[2]);

    for (int i = 1; i < stackCount; ++i)
    {
        stackAngle = PI / 2 - i * stackStep;        // starting from pi/2 to -pi/2
        xy = r * cosf(stackAngle);             // r * cos(u)
        z = r *  sinf(stackAngle);              // r * sin(u)

        // add (sectorCount+1) vertices per stack
        // first and last vertices have same position and normal, but different tex coords
        for (int j = 0; j < sectorCount; ++j)
        {
            sectorAngle = j * sectorStep;           // starting from 0 to 2pi

            // vertex position (x, y, z)
            x = xy * cosf(sectorAngle);             // r * cos(u) * cos(v)
            y = xy * sinf(sectorAngle);             // r * cos(u) * sin(v)
            sphereVertices.push_back(y);
            sphereVertices.push_back(z);
            sphereVertices.push_back(x);
            sphereVertices.push_back(c[0]);
            sphereVertices.push_back(c[1]);
            sphereVertices.push_back(c[2]);
        }
    }
    sphereVertices.push_back(0.0f);
    sphereVertices.push_back(-r);
    sphereVertices.push_back(0.0f);
    sphereVertices.push_back(c[0]);
    sphereVertices.push_back(c[1]);
    sphereVertices.push_back(c[2]);
      
    int k1 = 0;
    int k2 = 1;
    int k1Initial, k2Initial;
    bool last = false;

    for (int i = 0; i < sectorCount; ++i) {
        sphereIndices.push_back(k1);
        sphereIndices.push_back(k2);
        sphereIndices.push_back((k2%sectorCount) + 1);
        ++k2;
    }

    for (int i = 1; i < stackCount-1; ++i)
    {
        k1 = 1 + (sectorCount*(i-1));     // beginning of current stack
        k2 = k1 + sectorCount;            // beginning of next stack
        k1Initial = k1;
        k2Initial = k2;

        for (int j = 0; j < sectorCount; ++j)
        {
            sphereIndices.push_back(k1);
            if (k1 == (k2Initial - 1)) last = true;
            if (last) {
                sphereIndices.push_back(k2Initial);
                sphereIndices.push_back(k1Initial);
            }
            else {
                sphereIndices.push_back(k2 + 1);
                sphereIndices.push_back(k1 + 1);
            }

            sphereIndices.push_back(k1);
            sphereIndices.push_back(k2);
            if (last) {
                sphereIndices.push_back(k2Initial);
                last = false;
            }
            else sphereIndices.push_back(k2 + 1);

            ++k1;
            ++k2;
        }
    }
    for (int i = 0; i < sectorCount; ++i) {
        sphereIndices.push_back(k2);
        sphereIndices.push_back(k1 + i);
        sphereIndices.push_back(k1 + ((i + 1) % sectorCount));
    }
    const unsigned int NUM_INDICES = sphereIndices.size();

 

    SceneCameraController sceneCamera;

    glm::mat4 viewMatrix = sceneCamera.GetViewMatrix();
    glm::mat4 projectionMatrix = sceneCamera.GetProjectionMatrix();

    // Create ModelViewProjection matrix
    GLuint modelViewProjLocation = glGetUniformLocation(shaderProgram, "modelViewProj");
    GLint isOutlineLocation = glGetUniformLocation(shaderProgram, "isOutline");
    GLint brightnessLocation = glGetUniformLocation(shaderProgram, "brightness");

    // Create VAO & VBO & EBO
    GLuint VAO;
    glGenVertexArrays(1, &VAO);

    GLuint VBO;
    glGenBuffers(1, &VBO);

    GLuint EBO;
    glGenBuffers(1, &EBO);

    // Bind VAO and VBO
    glBindVertexArray(VAO);

    // Link GL_ARRAY_BUFFER to vertices data
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(GLfloat) * sphereVertices.size(), sphereVertices.data(), GL_STATIC_DRAW);

    // Link GL_ELEMENT_ARRAY_BUFFER to indices data
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(GLint) * sphereIndices.size(), sphereIndices.data(), GL_STATIC_DRAW);

    // Define Vertex layout and set attribute index
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)0);

    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)(3 * sizeof(float)));

    // Unlink VAO
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);

    // Enable depth test
    glEnable(GL_DEPTH_TEST);

    // Rotate the cube over time
    /*SDL_Time prevTime;
    SDL_GetCurrentTime(&prevTime);*/
    float rotation = 0.0f;
    const float SPEED = 100.0f;

    FrameBufferObject frameBufferObject;
    CreateFBO(SCREEN_WIDTH, SCREEN_HEIGHT, frameBufferObject, false);
    ImVec2 sceneWindowSize(SCREEN_WIDTH, SCREEN_HEIGHT);

    const ImVec2 menuBarButtonsSize = { 50,20 };

    bool shouldRefreshSceneWindow = false;
    bool isRunning = true;

	bool showDemoWindow = false;

    //Initialize time and counter for framerate operations
    PerfTimer initialTime = PerfTimer();
    int lastSecFrameCount = 0;

    while (isRunning)
    {
        PerfTimer frameTime = PerfTimer();
        // INPUT
        // SDL EVENTS
        SDL_Event event;
        while (SDL_PollEvent(&event))
        {
            ImGui_ImplSDL3_ProcessEvent(&event);
            if (event.type == SDL_EVENT_QUIT)
            { isRunning = false; }

            if (event.type == SDL_EVENT_MOUSE_BUTTON_UP && event.button.button == SDL_BUTTON_RIGHT)
            {}

            if ((event.type == SDL_EVENT_MOUSE_BUTTON_DOWN && event.button.button == SDL_BUTTON_RIGHT))
            {}
        }

        // SDL KEYS
        int numKeys;
        const bool* keys = SDL_GetKeyboardState(&numKeys);
        /*if (keys[SDL_SCANCODE_LSHIFT])
        {
            if (keys[SDL_SCANCODE_Q]) LOG("This is an info log example");
            if (keys[SDL_SCANCODE_W]) LOG_WARNING("This is a warning log example");
            if (keys[SDL_SCANCODE_E]) LOG_ERROR("This is an error log example");
        }*/

        //update all entites
        gameObjectManager->Update(Config::dt, projectionMatrix, viewMatrix);

        // UPDATE
        // Model Matrix
        glm::mat4 modelMatrix(1.0f);
        modelMatrix = glm::rotate(modelMatrix, glm::radians(rotation), glm::vec3(0.0f, 1.0f, 0.0f));
        modelMatrix = glm::translate(modelMatrix, glm::vec3(0.1f, 0.1f, 0.0f));
        glm::mat4 modelViewProj = projectionMatrix * viewMatrix * modelMatrix;

;
        rotation += SPEED * Config::dt/1000;
        /*prevTime = currentTime;*/

        // Clear screen color
        glClearColor(0.2f, 0.2f, 0.2f, 1.0f);

        // Clear Color Buffer and Depth Buffer
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        // RENDER TO TEXTURE
        if (shouldRefreshSceneWindow)
        {
            CreateFBO(sceneWindowSize.x, sceneWindowSize.y, frameBufferObject, true);
            shouldRefreshSceneWindow = false;
        }

        glBindFramebuffer(GL_FRAMEBUFFER, frameBufferObject.FBO_ID);
        GLenum drawBuffers[] = { GL_COLOR_ATTACHMENT0 };
        glDrawBuffers(1, drawBuffers);

        glViewport(0, 0, sceneWindowSize.x, sceneWindowSize.y);
        
        // Enable depth test
        glEnable(GL_DEPTH_TEST);

        // Enable Stencil test
        glEnable(GL_STENCIL_TEST);

        // Clear screen color from render to texture
        glClearColor(0.0f, 0.1f, 0.1f, 1.0f);

        // Clear Color Buffer and Depth Buffer from render to texture
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);

        // RENDER
        // 1. We write value 1 to stencil buffer for all fragments that pass
        // It will only write if depth test passes, this is why we use stencil 
        // for outlining to avoid wrong visuals when other objects are in front
        glStencilFunc(GL_ALWAYS, 1, 0xFF);
        glStencilOp(GL_KEEP, GL_KEEP, GL_REPLACE);
        // Enable write to stencil
        glStencilMask(0xFF);

        // Use shader program & bind VAO
        
        //draw all entites
        gameObjectManager->Draw(Config::dt);

        glUseProgram(shaderProgram);
        glUniformMatrix4fv (modelViewProjLocation, 1, GL_FALSE, glm::value_ptr(modelViewProj));
        glUniform1f(isOutlineLocation, 0.0f);  // set the value
		glUniform1f(brightnessLocation, windowsManager->GetWindow("Configuration")->GetBrightness()); // Set the brightness value

        glBindVertexArray(VAO);

        // 2. Render the first cube
        glDrawElements(GL_TRIANGLES, NUM_INDICES, GL_UNSIGNED_INT, 0);

        // 3. We will compare when rendering 2nd cube if there's value 1 to stencil buffer for all fragments that pass
        // Only write outline to value != 1
        glStencilFunc(GL_NOTEQUAL, 1, 0xFF);

        // Disable write to stencil, we don't need to do that for 2nd cube
        glStencilMask(0x00);

        // 4. Draw Second Cube with higher scale, and update uniform so that its color is white
        modelMatrix = glm::mat4(1.0f);
        modelMatrix = glm::rotate(modelMatrix, glm::radians(rotation), glm::vec3(0.0f, 1.0f, 0.0f));
        modelMatrix = glm::scale(modelMatrix, glm::vec3(1.1f, 1.1f, 1.1f));

        modelViewProj = projectionMatrix * viewMatrix * modelMatrix;

        glUniformMatrix4fv(modelViewProjLocation, 1, GL_FALSE, glm::value_ptr(modelViewProj));
        glUniform1f(isOutlineLocation, 1.0f);  // set the value
        glDrawElements(GL_TRIANGLES, NUM_INDICES, GL_UNSIGNED_INT, 0);

        // 5. Restore previous state
        glStencilMask(0xFF);
        glEnable(GL_DEPTH_TEST);
        glDisable(GL_STENCIL_TEST);

        // Unbind frame buffer, back to default
        glBindFramebuffer(GL_FRAMEBUFFER, 0);

        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplSDL3_NewFrame();
        ImGui::NewFrame();
        ImGuizmo::BeginFrame();

        const bool gizmoActive = ImGuizmo::IsOver() || ImGuizmo::IsUsing();
        ImGuiWindowFlags flags = ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse | ImGuiWindowFlags_MenuBar;
        if (gizmoActive)
        {
            flags |= ImGuiWindowFlags_NoMove;
        }

        ImGuiID dockspace_id = ImGui::GetID("Default Dockspace");
        ImGuiViewport* viewport = ImGui::GetMainViewport();

        // Create settings
        if (ImGui::DockBuilderGetNode(dockspace_id) == nullptr)
        {
            ImGui::DockBuilderAddNode(dockspace_id, ImGuiDockNodeFlags_DockSpace);
            ImGui::DockBuilderSetNodeSize(dockspace_id, viewport->Size);

            ImGuiID dock_id_left = 0;
            ImGuiID dock_id_main = dockspace_id;

            ImGui::DockBuilderSplitNode(dock_id_main, ImGuiDir_Left, 0.20f, &dock_id_left, &dock_id_main);

            ImGuiID dock_id_left_top = 0;
            ImGuiID dock_id_left_bottom = 0;

            ImGui::DockBuilderSplitNode(dock_id_left, ImGuiDir_Up, 0.50f, &dock_id_left_top, &dock_id_left_bottom);
            ImGui::DockBuilderDockWindow("Game", dock_id_main);
            ImGui::DockBuilderDockWindow("Properties", dock_id_left_top);
            ImGui::DockBuilderDockWindow("Scene", dock_id_left_bottom);
            ImGui::DockBuilderFinish(dockspace_id);
        }

        // Submit dockspace
        ImGui::DockSpaceOverViewport(dockspace_id, viewport, ImGuiDockNodeFlags_PassthruCentralNode);

        // Creates the scene window
        if (ImGui::Begin("Scene", nullptr, flags)) 
        {
            // Get the current scene size
            ImVec2 newSceneWindowSize = ImGui::GetContentRegionAvail();

            if (newSceneWindowSize.x > 0 && newSceneWindowSize.y > 0 && 
                (newSceneWindowSize.x != sceneWindowSize.x || newSceneWindowSize.y != sceneWindowSize.y))
            {
                sceneWindowSize = newSceneWindowSize;
                shouldRefreshSceneWindow = true;
                sceneCamera.SetViewportSize(sceneWindowSize.x, sceneWindowSize.y);
            }

            // Update camera only when interacting with Scene
            if (ImGui::IsWindowHovered())
            {
				ImGuiIO& io = ImGui::GetIO();

                CameraInput input;
				input.mouseDelta = glm::vec2(io.MouseDelta.x, io.MouseDelta.y);
				input.wheel = io.MouseWheel;
				input.orbit = io.KeyAlt && ImGui::IsMouseDown(ImGuiMouseButton_Left);
                input.pan = ImGui::IsMouseDown(ImGuiMouseButton_Middle);

				sceneCamera.Update(input, Config::dt / 1000.0f); // Convert dt from milliseconds to seconds
            }

            // Update camera matrices
            viewMatrix = sceneCamera.GetViewMatrix();
            projectionMatrix = sceneCamera.GetProjectionMatrix();

            if (ImGui::BeginMainMenuBar())
            {
                // Creation of the header menu buttons
                if (ImGui::BeginMenu("File"))
                {
                    if (ImGui::MenuItem("Exit")) isRunning = false;

                    ImGui::EndMenu();
                }

                if (ImGui::BeginMenu("View"))
                {
					ImGui::Checkbox("Show/Hide Demo Window", &showDemoWindow); // Demo window is not a managed window, so we handle it here
                    windowsManager->DrawMenuCheckboxes();
                    ImGui::EndMenu();
                }

                if (ImGui::BeginMenu("Help"))
                {
                    if (ImGui::MenuItem("Github Documentation"))
                    {
                        SDL_OpenURL("https://github.com/UPC-GameEngines-BCN-2026/SplitEngine/tree/main/docs");
                    }
                    if (ImGui::MenuItem("Report a Bug"))
                    {
                        SDL_OpenURL("https://github.com/UPC-GameEngines-BCN-2026/SplitEngine/issues");
                    }
                    if (ImGui::MenuItem("Download Latest"))
                    {
                        SDL_OpenURL("https://github.com/UPC-GameEngines-BCN-2026/SplitEngine/releases");
                    }
                    if (ImGui::MenuItem("About"))
                    {
                        windowsManager->GetWindow("About")->showWindow = !windowsManager->GetWindow("About")->showWindow;
                    }

                    ImGui::EndMenu();
                }

                ImGui::EndMainMenuBar();
            }
            else LOG("Failed to create menu bar");

			// Get the current cursor position and the available content region size for the scene window
            ImVec2 cursorScreenPos = ImGui::GetCursorScreenPos();

            ImGui::Image(frameBufferObject.RENDER_TO_TEXTURE_ID, newSceneWindowSize, ImVec2(0, 1), ImVec2(1, 0));

            glDisable(GL_DEPTH_TEST);

            ImGuizmo::SetRect(cursorScreenPos.x, cursorScreenPos.y, newSceneWindowSize.x, newSceneWindowSize.y);
            ImGuizmo::SetDrawlist();
            ImGuizmo::Manipulate(glm::value_ptr(viewMatrix), glm::value_ptr(projectionMatrix), ImGuizmo::TRANSLATE, ImGuizmo::WORLD, glm::value_ptr(modelMatrix));
            
            glEnable(GL_DEPTH_TEST);
        }

        ImGui::End();

        if (showDemoWindow) ImGui::ShowDemoWindow();

		// Draw all the windows managed by the WindowsManagerSystem
        windowsManager->DrawWindows();

        // Render ImGui
        ImGui::Render();
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

        // Swap window
        SDL_GL_SwapWindow(window);

        // FRAME CONTROL
        //Cap the framerate
        double currentDt = frameTime.ReadMs(); //Get Delta Time
        float maxFrameDuration = 1000.0f / Config::targetFrameRate;

        lastSecFrameCount++;


        if (Config::targetFrameRate > 0 && currentDt < maxFrameDuration) {
            Uint32 delay = (Uint32)(maxFrameDuration - currentDt);
            SDL_Delay(delay);  
        }

        Config::dt = frameTime.ReadMs(); //Delta Time of current frame
        if (Config::ms_log.size() == 30) {
            Config::ms_log.erase(Config::ms_log.begin());
        }
        Config::ms_log.push_back(Config::dt);

        //Updates current FPS every second
        if ((initialTime.ReadMs()) > 1000) {
            initialTime.Start();
            if (Config::fps_log.size() == 30) {
                Config::fps_log.erase(Config::fps_log.begin());
            }
            Config::fps_log.push_back(lastSecFrameCount);
            Config::currentFPS = lastSecFrameCount;
            lastSecFrameCount = 0;
        }
        
    }

    // Delete VAO, VBO and shader program
    glDeleteVertexArrays(1, &VAO);
    glDeleteBuffers(1, &VBO);
    glDeleteBuffers(1, &EBO);
    glDeleteProgram(shaderProgram);

    // Deinit ImGui
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplSDL3_Shutdown();
    ImPlot::DestroyContext();
    ImGui::DestroyContext();

    // DeInit SDL
    SDL_GL_DestroyContext(glContext);
    SDL_DestroyWindow(window);
    SDL_Quit();

    return 0;
}