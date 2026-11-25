#include "Utility/Time.h"
#include "SceneWindow.h"
#include "WindowRegistry.h"
#include "Camera/SceneCameraContoller.h"
#include "Components/MeshRenderer.h"
#include "PrintLog/Log.h"
#include "Utility/SelectionManager.h"
#include "Utility/Raycast.h"
#include "Input/Input.h"

#include "imgui.h"
#include "imgui_impl_sdl3.h"
#include "imgui_impl_opengl3.h"
#include "imgui_internal.h"
#include "ImGuizmo.h"
#include "Input/DropHandler.h"

#include <glm/gtc/type_ptr.hpp>
#include <glad/glad.h>

#include "Config.h"

#include "Font/IconsFontAwesome6.h"
#include "Font/IconsMaterialDesign.h"

#include <Utility/Gizmos.h>

SceneWindow::SceneWindow()
{
	this->name = "Scene";
    gizmoType = ImGuizmo::OPERATION::TRANSLATE;
    mode = ImGuizmo::MODE::LOCAL;
    DropHandler::Get().AddDropHandler(name, [this](DropContext ctx) { /* load ctx.path and add game object */ });
    DropHandler::Get().AddHoverHandler(name, [this](DropContext ctx) { hovered = true; });
    glGenVertexArrays(1, &gridVAO);
}

void SceneWindow::DrawWindow()
{
    if (hoveredObject) {
        hoveredObject->SetSelected(false);
	    hoveredObject = nullptr;
    }

    ImGuiWindowFlags flags = ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse | ImGuiWindowFlags_MenuBar;
    if (ImGuizmo::IsOver() || ImGuizmo::IsUsing()) flags |= ImGuiWindowFlags_NoMove;

    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.f, 0.f));
    // Creates the scene window
    if (ImGui::Begin("Scene", nullptr, flags))
    {
        if (hovered) {
            ImGui::SetWindowFocus();
            hovered = false;
        }
        position = ImGui::GetWindowPos();
        size = ImGui::GetWindowSize();

        SceneMenuBar();

        // Get the current scene size
        ImVec2 newSceneWindowSize = ImGui::GetContentRegionAvail();

        if (newSceneWindowSize.x > 0 && newSceneWindowSize.y > 0 &&
            (newSceneWindowSize.x != sceneWindowSize.x || newSceneWindowSize.y != sceneWindowSize.y))
        {
            sceneWindowSize = Vector2(newSceneWindowSize.x, newSceneWindowSize.y);
            sceneCamera.SetViewportSize(sceneWindowSize.x, sceneWindowSize.y);
            shouldRefresh = true;
        }

        // Update camera matrices
        viewMatrix = sceneCamera.GetViewMatrix();
        projectionMatrix = sceneCamera.GetProjectionMatrix();

        // Update camera only when interacting with Scene
        if (ImGui::IsWindowHovered())
        {
            if (Input::GetMouseButton(SDL_BUTTON_RIGHT) && !isRotating && !isOrbiting) isRotating = true;
            if (Input::GetKey(SDL_SCANCODE_LALT) && Input::GetMouseButton(SDL_BUTTON_LEFT) && !isOrbiting && !isRotating && !ImGuizmo::IsOver()) isOrbiting = true;
            input.wheel = Input::GetMouseWheel();
        }
        else input.wheel = 0.0f;

        if (isRotating && !Input::GetMouseButton(SDL_BUTTON_RIGHT)) isRotating = false;
        if (isOrbiting && (!Input::GetKey(SDL_SCANCODE_LALT) || !Input::GetMouseButton(SDL_BUTTON_LEFT))) isOrbiting = false;
        isFocus = Input::GetKeyDown(SDL_SCANCODE_F);

        input.mouseDelta = Input::GetMouseDelta();
        input.orbit = isOrbiting;
        input.rotate = isRotating;
        input.focus = isFocus;
        input.pan = Input::GetMouseButton(SDL_BUTTON_MIDDLE);

        sceneCamera.Update(input, Time::unscaledTime);

        // Select Object
        if (ImGui::IsMouseClicked(ImGuiMouseButton_Left) && !ImGuizmo::IsOver() && ImGui::IsWindowHovered() && !isOrbiting) PickingPhase();

        // Get the current cursor position and the available content region size for the scene window
        ImVec2 cursorScreenPos = ImGui::GetCursorScreenPos();

        ImGui::Image(fbo.RENDER_TO_TEXTURE_ID, newSceneWindowSize, ImVec2(0, 1), ImVec2(1, 0));

        if (ImGui::BeginDragDropTarget())
        {
            std::shared_ptr<GameObject> hoveredObject = nullptr;
            auto hoveredMesh = GetHoveredMesh();
            if (hoveredMesh) hoveredObject = hoveredMesh->GetGameObject();
            if (hoveredObject)
            {
                hoveredObject->SetSelected(true);
				this->hoveredObject = hoveredObject;
            }
            if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("ASSET_PATH"))
            {
                fs::path path = (char*)payload->Data;
                if (hoveredObject) SelectionManager::Get().AddAssetToObject(path, hoveredObject);
                else SelectionManager::Get().AddAssetToObject(path);
                this->hoveredObject = nullptr;
            }
            ImGui::EndDragDropTarget();
        }

        const auto& selection = SelectionManager::Get().GetSelection();

        if (!selection.empty())
        {
            glDisable(GL_DEPTH_TEST);

            ImGuizmo::SetRect(cursorScreenPos.x, cursorScreenPos.y, newSceneWindowSize.x, newSceneWindowSize.y);
            ImGuizmo::SetDrawlist();

            Matrix4x4 gizmoMat;
            if (selection.size() == 1) gizmoMat = selection[0]->transform->GetWorldMatrix();
            else
            {
                Vector3 center = Vector3::zero;
                for (const auto& obj : selection) 
                    center += obj->transform->GetWorldPosition();

                gizmoMat = Matrix4x4::Translate(center / static_cast<float>(selection.size()));
            }

            const Matrix4x4 before = gizmoMat;

            ImGuizmo::Manipulate(viewMatrix.data(), projectionMatrix.data(), (ImGuizmo::OPERATION)gizmoType, (ImGuizmo::MODE)mode, gizmoMat.data());

            if (ImGuizmo::IsUsing())
            {
                gizmoActive = true;
                delta = gizmoMat * before.Inverse();

                for (const auto& obj : selection)
                    if (!HasSelectedAncestor(obj, selection))
                        UpdateTransform(obj);
            }
            else if (gizmoActive){
                gizmoActive = false;
              /*  if (gizmoType == ImGuizmo::OPERATION::ROTATE) {*/
                    for (const auto& obj : selection)
                    {
                        UpdateAABB(obj);
                /*    }*/
                }
                    SceneManager::Get().GetActiveScene()->RefreshOctreeAABB();
            }
        }
        glEnable(GL_DEPTH_TEST);
    }
    ImGui::End();
    ImGui::PopStyleVar();
}

void SceneWindow::UpdateTransform(std::shared_ptr<GameObject> obj) {
    obj->transform->SetWorldMatrix(delta * obj->transform->GetWorldMatrix());
}

bool SceneWindow::HasSelectedAncestor(const std::shared_ptr<GameObject>& obj, const std::vector<std::shared_ptr<GameObject>>& selection)
{
    for (auto p = obj->GetParent(); p; p = p->GetParent())
        for (const auto& s : selection)
            if (s == p) return true;
    return false;
}

void SceneWindow::UpdateAABB(std::shared_ptr<GameObject> obj) {
    if (MeshRenderer* renderer = obj->TryGetComponent<MeshRenderer>())
    {
        renderer->UpdateAABB();
    }

    for (const auto& child : obj->GetChildren()) UpdateAABB(child.second);
}

void SceneWindow::SceneMenuBar()
{
    if (ImGui::BeginMenuBar()) 
    {
        ImGui::MenuItem(ICON_FA_TABLE_CELLS, "Alt+G", &showGrid);
        ImGui::SetItemTooltip("Toggle grid [Alt+G]");

        ImGui::SeparatorEx(ImGuiSeparatorFlags_Vertical);
        
        if (ImGui::MenuItem(ICON_FA_SQUARE, "Alt+T", &textured)) SetDrawMode(DrawMode::TEXTURED);
        ImGui::SetItemTooltip("Show textured [Alt+T]");
        if (ImGui::MenuItem(ICON_FA_CUBE, "Alt+R", &texturedWireframe)) SetDrawMode(DrawMode::TEXTURED_WIREFRAME);
        ImGui::SetItemTooltip("Show textured + wireframe [Alt+R]");
        if (ImGui::MenuItem(ICON_FA_VECTOR_SQUARE, "Alt+W", &wireframe)) SetDrawMode(DrawMode::WIREFRAME);
        ImGui::SetItemTooltip("Show wireframe [Alt+W]");
        if (ImGui::MenuItem(ICON_FA_CHESS_BOARD, "Alt+C", &checkers)) SetDrawMode(DrawMode::CHECKERS);
        ImGui::SetItemTooltip("Show checkers [Alt+C]");

        ImGui::SeparatorEx(ImGuiSeparatorFlags_Vertical);

        ImGui::MenuItem(ICON_FA_LIGHTBULB, "Alt+L", &showLight);
        ImGui::SetItemTooltip("Toggle lightning [Alt+L]");

        ImGui::SeparatorEx(ImGuiSeparatorFlags_Vertical);

        if (ImGui::MenuItem(ICON_FA_VIDEO, "Alt+P")) ToggleProjectionType();
        ImGui::SetItemTooltip("Toggle perspective/orthographic projection [Alt+P]");

        const ImGuiStyle& style = ImGui::GetStyle();
        float iconW = ImGui::CalcTextSize(ICON_MD_VIEW_IN_AR).x;
        ImGui::SetCursorPosX(ImGui::GetWindowWidth() - iconW - style.ItemSpacing.x * 2.0f - style.WindowPadding.x);

        ImGui::MenuItem(ICON_MD_VIEW_IN_AR, nullptr, &showGizmos);
        ImGui::SetItemTooltip("Toggle gizmos");

        ImGui::EndMenuBar();
    }

    if (Input::GetKey(SDL_SCANCODE_LALT) && Input::GetKeyDown(SDL_SCANCODE_G)) showGrid = !showGrid;
    if (Input::GetKey(SDL_SCANCODE_LALT) && Input::GetKeyDown(SDL_SCANCODE_T)) SetDrawMode(DrawMode::TEXTURED);
    if (Input::GetKey(SDL_SCANCODE_LALT) && Input::GetKeyDown(SDL_SCANCODE_R)) SetDrawMode(DrawMode::TEXTURED_WIREFRAME);
    if (Input::GetKey(SDL_SCANCODE_LALT) && Input::GetKeyDown(SDL_SCANCODE_W)) SetDrawMode(DrawMode::WIREFRAME);
    if (Input::GetKey(SDL_SCANCODE_LALT) && Input::GetKeyDown(SDL_SCANCODE_C)) SetDrawMode(DrawMode::CHECKERS);
    if (Input::GetKey(SDL_SCANCODE_LALT) && Input::GetKeyDown(SDL_SCANCODE_L)) showLight = !showLight;
    if (Input::GetKey(SDL_SCANCODE_LALT) && Input::GetKeyDown(SDL_SCANCODE_P)) ToggleProjectionType();
}


void SceneWindow::BeginRender()
{
    if (fbo.FBO_ID == 0 || shouldRefresh)
    {
        CreateFBO((int)sceneWindowSize.x, (int)sceneWindowSize.y, fbo);
        shouldRefresh = false;
    }

    glBindFramebuffer(GL_FRAMEBUFFER, fbo.FBO_ID);
    glViewport(0, 0, (int)sceneWindowSize.x, (int)sceneWindowSize.y);

    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    glDepthMask(GL_TRUE);
    glStencilMask(0xFF);

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_STENCIL_TEST);
    glClearColor(0.2f, 0.2f, 0.2f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);

    glStencilFunc(GL_ALWAYS, 1, 0xFF);
    glStencilOp(GL_KEEP, GL_REPLACE, GL_REPLACE);
    if (showGrid) DrawGrid();
}

void SceneWindow::EndRender() const
{
    glDisable(GL_STENCIL_TEST);
    glDisable(GL_DEPTH_TEST);

    if (showGizmos)
    {
        SceneManager::Get().GetActiveScene()->DrawGizmos();
        Gizmos::Flush(viewMatrix, projectionMatrix);
    }

    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void SceneWindow::DrawGrid() const
{
    Matrix4x4 viewProj = GetProjection() * GetView();
    Matrix4x4 invViewProj = viewProj.Inverse();

    GLuint gridProgram = Config::gridShaderProgram;
    Vector3 cameraPos = sceneCamera.GetPosition();
    float camPos[3] = { cameraPos.x, cameraPos.y, cameraPos.z };
    float gridColor[3] = { 0.4f, 0.4f, 0.4f };
    float majorGridColor[3] = { 0.5f, 0.5f, 0.5f };
    float xAxisColor[3] = { 0.9f, 0.1f, 0.1f };
    float zAxisColor[3] = { 0.3f, 0.5f, 0.9f };

    glUseProgram(gridProgram);

    glUniformMatrix4fv(glGetUniformLocation(gridProgram, "InvViewProj"), 1, GL_FALSE, invViewProj.data());
    glUniform3fv(glGetUniformLocation(gridProgram, "CameraPos"), 1, camPos);
    glUniform1f(glGetUniformLocation(gridProgram, "GridSize"), 1.0f);
    glUniform1f(glGetUniformLocation(gridProgram, "MajorGridSize"), 10.0f);
    glUniform1f(glGetUniformLocation(gridProgram, "FadeDistance"), 200.0f);
    glUniform3fv(glGetUniformLocation(gridProgram, "GridColor"), 1, gridColor);
    glUniform3fv(glGetUniformLocation(gridProgram, "MajorGridColor"), 1, majorGridColor);
    glUniform3fv(glGetUniformLocation(gridProgram, "XAxisColor"), 1, xAxisColor);
    glUniform3fv(glGetUniformLocation(gridProgram, "ZAxisColor"), 1, zAxisColor);

    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LESS);
    glDepthMask(GL_FALSE);
    glStencilMask(GL_FALSE);

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    glDisable(GL_CULL_FACE);

    glBindVertexArray(gridVAO);
    glDrawArrays(GL_TRIANGLES, 0, 3);
    glBindVertexArray(0);

    glDepthMask(GL_TRUE);
    glStencilMask(GL_TRUE);
    glDisable(GL_BLEND);
    glEnable(GL_CULL_FACE);
}

std::shared_ptr<Mesh> SceneWindow::GetHoveredMesh()
{
    Raycast raycast;
    raycast = Raycast(ImVec2(ImGui::GetMousePos().x - ImGui::GetWindowPos().x, ImGui::GetMousePos().y - ImGui::GetWindowPos().y - 30), sceneWindowSize, sceneCamera.GetPosition(), projectionMatrix, viewMatrix);
    std::vector<std::shared_ptr<GameObject>> intersectingObjects(0);
    SceneManager::Get().GetActiveScene()->GetOctree().CollectIntersectingObjectsWithRay(raycast.GetInitialPosition(), raycast.GetDirection(), intersectingObjects);

    closestGameObject.first = nullptr;
    for (auto& object : intersectingObjects) {
        for (auto& mesh : object->GetComponent<MeshRenderer>()->GetMeshes()) {
            raycast.IntersectRayAABB(mesh->GetAABB().GetMin(), mesh->GetAABB().GetMax(), closestGameObject, object);
            if (closestGameObject.second) return mesh;
        }
    }
    return nullptr;
}

void SceneWindow::PickingPhase()
{
    Raycast raycast;
    raycast = Raycast(ImVec2(ImGui::GetMousePos().x - ImGui::GetWindowPos().x, ImGui::GetMousePos().y - ImGui::GetWindowPos().y - 30), sceneWindowSize, sceneCamera.GetPosition(), projectionMatrix, viewMatrix);
    std::vector<std::shared_ptr<GameObject>> intersectingObjects(0);
    SceneManager::Get().GetActiveScene()->GetOctree().CollectIntersectingObjectsWithRay(raycast.GetInitialPosition(), raycast.GetDirection(), intersectingObjects);

    std::pair<std::shared_ptr<GameObject>, float> closestGameObject; //the float is the object's distance from the ray
    closestGameObject.first = nullptr;
    for (auto& object : intersectingObjects)
        for (auto& mesh : object->GetComponent<MeshRenderer>()->GetMeshes())
            raycast.IntersectRayAABB(mesh->GetAABB().GetMin(), mesh->GetAABB().GetMax(), closestGameObject, object);

    SelectionManager::Get().ClearSelection();
    if (closestGameObject.first != nullptr) {
        SelectionManager::Get().Select(closestGameObject.first);
        closestGameObject.first->SetSelected(true);
    }
}

void SceneWindow::SetDrawMode(DrawMode drawMode) {
    auto& scene = SceneManager::Get().GetActiveScene();
    switch (drawMode)
    {
    case TEXTURED:
    default:
        textured = true;
        texturedWireframe = false;
        wireframe = false;
        checkers = false;
        break;
    case TEXTURED_WIREFRAME:
        textured = false;
        texturedWireframe = true;
        wireframe = false;
        checkers = false;
        break;
    case WIREFRAME:
        textured = false;
        texturedWireframe = false;
        wireframe = true;
        checkers = false;
        break;
    case CHECKERS:
        textured = false;
        texturedWireframe = false;
        wireframe = false;
        checkers = true;
        break;
    }
    scene->SetDrawMode(drawMode);
}

void SceneWindow::SetOperation(ImGuizmo::OPERATION _operation) {
    if (isOrbiting || isRotating || input.pan || !input.wheel == 0.0f) return;
    gizmoType = _operation;
}

void SceneWindow::SetMode(ImGuizmo::MODE _mode) {
    if (isOrbiting || isRotating || input.pan || !input.wheel == 0.0f) return;
    mode = _mode;
}

void SceneWindow::ToggleProjectionType()
{
    Camera::ProjectionType projType = sceneCamera.GetCamera().GetProjectionType();
    if (projType == Camera::ProjectionType::Orthographic) projType = Camera::ProjectionType::Perspective;
    else if (projType == Camera::ProjectionType::Perspective) projType = Camera::ProjectionType::Orthographic;
    sceneCamera.GetCamera().SetProjectionType(projType);
}

bool SceneWindow::IsInsideWindow(Vector2 pos)
{
    return pos.x >= position.x &&
        pos.x <= position.x + size.x &&
        pos.y >= position.y &&
        pos.y <= position.y + size.y;
}

// Auto-registration of the SceneWindow in the WindowRegistry
namespace
{
    bool registered = WindowRegistry::Register([]() -> std::unique_ptr<WindowsManager> { return std::make_unique<SceneWindow>(); });
}