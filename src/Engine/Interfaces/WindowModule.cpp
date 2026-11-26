#include "WindowModule.h"
#include <Utility/Timer.h>
#include <PrintLog/Log.h>
#include <glad/glad.h>

WindowModule::WindowModule(int width, int height, bool editorMode)
{
	this->width = width;
	this->height = height;
	this->editorMode = editorMode;
}

bool WindowModule::Init()
{
    Timer timer = Timer();
    
    if (!SDL_Init(SDL_INIT_VIDEO))
    {
        LOG_ERROR("SDL_Init failed: ", SDL_GetError());
        return false;
    }
    LOG("SDL3 initalized successfully.");

    // Setup Min/Major version for using OpenGL 4.6
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 4);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 6);

    // Set Core Profile Mode
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);

    // Create OpenGL window using SDL
    SDL_WindowFlags flags = SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE | SDL_WINDOW_MAXIMIZED;
    std::string title = "Split Engine";

    if (editorMode) title.append(" - EDITOR MODE");
    window = SDL_CreateWindow(title.c_str(), width, height, flags);

    // Early out if window not valid
    if (window == nullptr) return false;

    LoadIcon();

    // OpenGL is context based and thread local
    // Link OpenGL context to SDL, after this you can load OpenGL functions and start rendering
    // Multi-threading -> Define multiple context and make them current
    glContext = SDL_GL_CreateContext(window);
    LOG("OpenGL library loaded successfully.");

    if (!glContext) return false;
    LOG("OpenGL context created successfully.");

    // Init all OpenGL function pointers at runtime (not linked at compile time)
    gladLoadGL();
    LOG("OpenGL initialized successfully.");

    // Set light properties
    const GLfloat lightColor[] = { 1.0f, 1.0f, 1.0f, 1.0f };
    GLfloat lightPos[] = { 1.0, 1.0, 1.0, 1.0 };
    glLightfv(GL_LIGHT0, GL_POSITION, lightPos);
    glLightfv(GL_LIGHT0, GL_DIFFUSE, lightColor);
    glLightfv(GL_LIGHT0, GL_SPECULAR, lightColor);

    // Used for mapping NDC coordinates (-1.0f to 1.0f) to pixel coordinates (e.g. 1920x1080)
    glViewport(0, 0, width, height);

    LOG("Window Module Init Timer: ", timer.ReadMSec());

	return true;
}

void WindowModule::PreUpdate(float dt)
{
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
}

void WindowModule::EndFrame()
{
    SDL_GL_SwapWindow(window);
}

void WindowModule::Destroy()
{
    if (glContext)
    {
        SDL_GL_DestroyContext(glContext);
        glContext = nullptr;
        LOG("SDL context destroyed successfully.");
    }

    if (window)
    {
        SDL_DestroyWindow(window);
        window = nullptr;
    }

    SDL_Quit();
}

void WindowModule::SetSize(int w, int h)
{
    if (SDL_GetWindowFlags(window) && (SDL_WINDOW_MAXIMIZED || SDL_WINDOW_FULLSCREEN))
    {
        SDL_SetWindowFullscreen(window, false);
        SDL_RestoreWindow(window);
    }

    SDL_SetWindowSize(window, w, h);
    SDL_SyncWindow(window);
    ResizeWindow();
}

void WindowModule::ResizeWindow()
{
    SDL_GetWindowSizeInPixels(window, &width, &height);
    glViewport(0, 0, width, height);
}

void WindowModule::LoadIcon()
{
    const char* iconPath = "Assets/Sprites/EngineIcon.bmp";
    SDL_Surface* iconSurface = SDL_LoadBMP(iconPath);

    if (iconSurface == nullptr) LOG_WARNING("Engine Icon not found in ", iconPath);
    else
    {
        SDL_SetWindowIcon(window, iconSurface);
        SDL_DestroySurface(iconSurface);
    }
}
