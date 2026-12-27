#include "GameWindow.h"
#include "WindowRegistry.h"
#include <Components/CameraComponent.h>
#include <Scene/SceneManager.h>

#include <glad/glad.h>
#include <SDL3/SDL.h>

#include "Font/IconsMaterialDesign.h"

#include <Utility/Gizmos.h>
#include "GizmoWindow.h"
#include <Input/Input.h>
#include <Modules/RenderModule.h>

namespace Editor
{
    GameWindow::GameWindow()
    {
        this->name = "Game";
    }

    void GameWindow::DrawWindow()
    {
        ImGuiWindowFlags flags = ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse | ImGuiWindowFlags_MenuBar;
        if (ImGuizmo::IsOver() || ImGuizmo::IsUsing()) flags |= ImGuiWindowFlags_NoMove;

        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.f, 0.f));

        if (ImGui::Begin("Game", nullptr, flags))
        {
            DrawGameMenuBar();

            const ImVec2 avail = ImGui::GetContentRegionAvail();
            const ImVec2 start = ImGui::GetCursorPos();

            // If there is no camera, black screen with a text
            if (!HasCamera())
            {
                const char* noCameraText = "No Camera in Scene";
                ImGui::SetCursorPosX((ImGui::GetWindowSize().x - ImGui::CalcTextSize(noCameraText).x) * 0.5f);
                ImGui::TextUnformatted(noCameraText);
            }
            else if (avail.x > 0 && avail.y > 0 && gameWindowSize.x > 0 && gameWindowSize.y > 0)
            {
                const float scale = std::min(avail.x / gameWindowSize.x, avail.y / gameWindowSize.y);
                const ImVec2 size(gameWindowSize.x * scale, gameWindowSize.y * scale);

                ImGui::SetCursorPos(ImVec2(start.x + (avail.x - size.x) * 0.5f, start.y + (avail.y - size.y) * 0.5f));
                ImGui::Image(fbo.Texture(), size, ImVec2(0, 1), ImVec2(1, 0));
            }
        }
        ImGui::End();
        ImGui::PopStyleVar();
    }

    void GameWindow::BeginRender()
    {
        fbo.Resize((int)gameWindowSize.x, (int)gameWindowSize.y);

        const float w = (float)fbo.Width(), h = (float)fbo.Height();
        const float vw = mainCamera->viewportX * w, vh = mainCamera->viewportY * h;
        if (vw > 0 && vh > 0) mainCamera->SetAspectRatio(vw / vh);

        RenderContext ctx;
        ctx.view = mainCamera->GetViewMatrix();
        ctx.projection = mainCamera->GetProjectionMatrix();
        ctx.cameraPos = mainCamera->GetGameObject()->transform->GetWorldPosition();

        RenderModule::Get().BeginPass(fbo, ctx);
        glViewport((int)(mainCamera->viewportW * w), (int)(mainCamera->viewportH * h), (int)vw, (int)vh);
    }

    void GameWindow::EndRender()
    {
        if (!mainCamera) return;

        RenderModule::Get().BeginOverlay();

        if (showGizmos)
        {
            SceneManager::Get().GetActiveScene()->DrawGizmos();
            Gizmos::Flush(mainCamera->GetViewMatrix(), mainCamera->GetProjectionMatrix());
        }

        RenderModule::Get().EndPass();
    }

    void GameWindow::UpdateCamera()
    {
        if (!HasCamera() || !mainCamera->GetGameObject() || mainCamera->isMainCamera == false)
        {
            std::vector<std::shared_ptr<CameraComponent>> cameraComponentVec = GameObject::FindAnyObjectsByType<CameraComponent>();
            for (auto& cam : cameraComponentVec) {
                if (cam->isMainCamera) {
                    mainCamera = cam;
                    mainCamera->SetAspectRatio(gameWindowSize.x / gameWindowSize.y);
                }
            }
            if (!HasCamera()) {
                mainCamera = GameObject::FindAnyObjectByType<CameraComponent>();
                if (mainCamera) mainCamera->SetAspectRatio(gameWindowSize.x / gameWindowSize.y);
            }
        }
    }

    Matrix4x4 GameWindow::GetView() const
    {
        return mainCamera ? mainCamera->GetViewMatrix() : Matrix4x4::identity;
    }

    Matrix4x4 GameWindow::GetProjection() const
    {
        return mainCamera ? mainCamera->GetProjectionMatrix() : Matrix4x4::identity;
    }

    void GameWindow::DrawGameMenuBar()
    {
        if (ImGui::BeginMenuBar())
        {
            const ImGuiStyle& style = ImGui::GetStyle();
            float iconW = ImGui::CalcTextSize("GIZMOS").x;
            ImGui::SetCursorPosX(ImGui::GetWindowWidth() - iconW - style.ItemSpacing.x * 2.0f - style.WindowPadding.x);

            ImGui::MenuItem("GIZMOS", nullptr, &showGizmos);

            ImGui::EndMenuBar();
        }
    }

    // Auto-registration of the GameWindow in the WindowRegistry
    namespace
    {
        bool registered = WindowRegistry::Register([]() -> std::unique_ptr<WindowsManager> { return std::make_unique<GameWindow>(); });
    }
}