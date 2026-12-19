#include "AboutWindow.h"
#include <imgui.h>
#include <glad/glad.h>
#include <SDL3/SDL_version.h>
#include <glm/glm.hpp>
#include "WindowRegistry.h"

namespace Editor
{
    AboutWindow::AboutWindow()
    {
        this->name = "About";
    }

    void AboutWindow::DrawWindow()
    {
        if (!showWindow) return;

        if (ImGui::Begin("About Split Engine"))
        {
            ImGui::Text("Split Engine");
            ImGui::Text("Version 0.0.1");

            ImGui::Separator();

            ImGui::Text("Team");
            ImGui::BulletText("Oscar Jimenez Benitez");
            ImGui::BulletText("Joel Marin Lluset");
            ImGui::BulletText("Daniel Martinez Ortega");

            ImGui::Separator();

            ImGui::Text("Libraries");
            ImGui::BulletText("OpenGL %s", reinterpret_cast<const char*>(glGetString(GL_VERSION)));
            ImGui::BulletText("GLAD %d", gladLoadGL());
            ImGui::BulletText("%s", GLM_VERSION_MESSAGE);
            ImGui::BulletText("SDL3 %d", SDL_GetVersion());
            ImGui::BulletText("ImGui %s", ImGui::GetVersion());
            ImGui::BulletText("ImGuizmo 1.89");
            ImGui::BulletText("ImPlot v0.16");

            ImGui::Separator();

            ImGui::Text("License:");
            ImGui::Text("MIT License");

            ImGui::BeginChild("LicenseText", ImVec2(0, 400), true, ImGuiWindowFlags_HorizontalScrollbar);

            ImGui::TextWrapped(
                "Copyright (c) 2026 Oscar Jimenez Benitez, Joel Marin Lluset, Daniel Martinez Ortega\n\n"
                "Permission is hereby granted, free of charge, to any person obtaining a copy "
                "of this software and associated documentation files (the \"Software\"), to deal "
                "in the Software without restriction, including without limitation the rights "
                "to use, copy, modify, merge, publish, distribute, sublicense, and/or sell "
                "copies of the Software, and to permit persons to whom the Software is "
                "furnished to do so, subject to the following conditions:\n\n"

                "The above copyright notice and this permission notice shall be included in all "
                "copies or substantial portions of the Software.\n\n"

                "THE SOFTWARE IS PROVIDED \"AS IS\", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR "
                "IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY, "
                "FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE "
                "AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER "
                "LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, "
                "OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE "
                "SOFTWARE."
            );

            ImGui::EndChild();
        }

        ImGui::End();
    }

    // Auto-registration of the ConfigurationWindow in the WindowRegistry
    namespace
    {
        bool registered = WindowRegistry::Register([]() -> std::unique_ptr<WindowsManager> { return std::make_unique<AboutWindow>(); });
    }
}