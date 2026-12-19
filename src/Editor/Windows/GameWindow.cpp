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

            // If there is no camera, black screen with a text
            if (!HasCamera())
            {
                const char* noCameraText = "No Camera in Scene";

                float windowWidth = ImGui::GetWindowSize().x;
                float textWidth = ImGui::CalcTextSize(noCameraText).x;

                ImGui::SetCursorPosX((windowWidth - textWidth) * 0.5f);
                ImGui::Text(noCameraText);

                ImGui::End();
                ImGui::PopStyleVar();
                return;
            }

            ImVec2 newGameWindowSize = ImGui::GetContentRegionAvail();

            //Tried to draw a backrground rectangle for the game window but doesn't work properly
         /*   ImVec2 pos = ImGui::GetWindowPos();
            if ((newGameWindowSize.x / gameWindowSize.x) >( newGameWindowSize.y / gameWindowSize.y)) ratioWindow = newGameWindowSize.y / gameWindowSize.y;
            else ratioWindow = newGameWindowSize.x / gameWindowSize.x;
            verticalMarginWindow = (newGameWindowSize.y - gameWindowSize.y * ratioWindow)/2;
            ImGui::GetWindowDrawList()->AddRectFilled(ImVec2(pos.x + 0, pos.y + verticalMarginWindow), ImVec2(pos.x + gameWindowSize.x * 0.5, pos.y + verticalMarginWindow + gameWindowSize.y*ratioWindow), IM_COL32_BLACK);*/

            newGameWindowSize.x *= mainCamera->viewportX; //not working as intended
            newGameWindowSize.y *= mainCamera->viewportY; //not working as intended
            if (newGameWindowSize.x > 0 && newGameWindowSize.y > 0 &&
                (newGameWindowSize.x != previousGameWindowSize.x || newGameWindowSize.y != previousGameWindowSize.y))
            {
                previousGameWindowSize = Vector2(newGameWindowSize.x, newGameWindowSize.y);
                //if (HasCamera()) mainCamera->SetAspectRatio(newGameWindowSize.x / newGameWindowSize.y); //the ratio should remain the same, instead it should resize so it mantains proportions of game window
                shouldRefresh = true;
                float ratioX = newGameWindowSize.x / gameWindowSize.x;
                float ratioY = newGameWindowSize.y / gameWindowSize.y;
                if (ratioX > ratioY) ratio = ratioY;
                else ratio = ratioX;
                if ((newGameWindowSize.x / gameWindowSize.x) > (newGameWindowSize.y / gameWindowSize.y)) {
                    ratioWindow = newGameWindowSize.y / gameWindowSize.y;
                }
                else {
                    ratioWindow = newGameWindowSize.x / gameWindowSize.x;
                }
                verticalMarginWindow = (newGameWindowSize.y - gameWindowSize.y * ratioWindow) / 2;
                horizontalMarginWindow = (newGameWindowSize.x - gameWindowSize.x * ratioWindow) / 2;
            }
            ImVec2 p;
            p = ImGui::GetWindowContentRegionMin();

            if (verticalMarginWindow > 0.1) ImGui::Dummy(ImVec2(0, verticalMarginWindow));
            if (horizontalMarginWindow > 0.1) ImGui::Indent(horizontalMarginWindow);

            if (mainCamera->viewportH != 0.0f) ImGui::Dummy(ImVec2(0, ImGui::GetWindowSize().y * mainCamera->viewportH)); //need to crop when getting out of the game window
            if (mainCamera->viewportW != 0.0f) ImGui::Indent(ImGui::GetWindowSize().x * mainCamera->viewportW);

            ImGui::Image(fbo.RENDER_TO_TEXTURE_ID, ImVec2(gameWindowSize.x * ratio, gameWindowSize.y * ratio), ImVec2(0, 1), ImVec2(1, 0));

            p = ImGui::GetWindowContentRegionMin();

            glEnable(GL_DEPTH_TEST);
        }
        ImGui::End();
        ImGui::PopStyleVar();
    }

    void GameWindow::BeginRender()
    {
        if (fbo.FBO_ID == 0 || shouldRefresh)
        {
            CreateFBO((int)gameWindowSize.x, (int)gameWindowSize.y, fbo);
            shouldRefresh = false;
        }

        RenderContext ctx;
        ctx.view = mainCamera->GetViewMatrix();
        ctx.projection = mainCamera->GetProjectionMatrix();
        ctx.cameraPos = mainCamera->GetGameObject()->transform->GetWorldPosition();

        RenderModule::Get().BeginPass(fbo, (int)gameWindowSize.x, (int)gameWindowSize.y, ctx);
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