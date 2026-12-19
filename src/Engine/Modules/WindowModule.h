#pragma once

#include <Modules/Module.h>
#include <SDL3/SDL.h>

namespace Engine
{
    // Loads SDL, creates the window & loads opengl
    class WindowModule : public Module
    {
    public:
        WindowModule(int width, int height, bool editorMode);

        bool Init() override;
        void PreUpdate(float dt) override;
        void EndFrame() override;
        void Destroy() override;

        SDL_Window* GetWindow() const { return window; }
        SDL_GLContext GetContext() const { return glContext; }

        void SetSize(int w, int h);
        void ResizeWindow();

        int GetWidth() const { return width; }
        int GetHeight() const { return height; }

    private:
        void LoadIcon();

    private:
        SDL_Window* window = nullptr;
        SDL_GLContext glContext = nullptr;

        int width;
        int height;
        bool editorMode;
    };
}