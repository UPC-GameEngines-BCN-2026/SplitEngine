#include "Time/Time.h"
#include "SceneWindow.h"
#include "WindowRegistry.h"
#include "Camera/SceneCameraContoller.h"
#include "Components/MeshRenderer.h"
#include "Components/SpriteRenderer.h"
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

#include "Font/IconsFontAwesome6.h"
#include "Font/IconsMaterialDesign.h"

#include <Utility/Gizmos.h>
#include <Modules/RenderModule.h>
#include "Widgets/ObjectSelector.h"

#include <glm/gtc/type_ptr.hpp>
#include <glad/glad.h>

namespace Editor
{
    using namespace Engine;

    static void AccumulateRendererBounds(const std::shared_ptr<Engine::GameObject>& go, Vector3& mn, Vector3& mx, bool& any)
    {
        const Engine::Bounds b = go->GetRendererBounds(true, true);
        if (!b.valid) return;

        mn = Vector3(std::min(mn.x, b.min.x), std::min(mn.y, b.min.y), std::min(mn.z, b.min.z));
        mx = Vector3(std::max(mx.x, b.max.x), std::max(mx.y, b.max.y), std::max(mx.z, b.max.z));
        any = true;
    }

    static Vector3 GetSelectionCenter(const std::vector<std::shared_ptr<GameObject>>& selection, const Vector3& fallback)
    {
        Vector3 mn(FLT_MAX, FLT_MAX, FLT_MAX), mx(-FLT_MAX, -FLT_MAX, -FLT_MAX);
        bool any = false;
        for (const auto& obj : selection) AccumulateRendererBounds(obj, mn, mx, any);
        if (!any) return fallback;
        return Vector3((mn.x + mx.x) * 0.5f, (mn.y + mx.y) * 0.5f, (mn.z + mx.z) * 0.5f);
    }

    SceneWindow::SceneWindow()
    {
        this->name = "Scene";
        gizmoType = ImGuizmo::OPERATION::TRANSLATE;
        mode = ImGuizmo::MODE::LOCAL;
        Engine::DropHandler::Get().AddDropHandler(name, [this](Engine::DropContext ctx) { /* load ctx.path and add game object */ });
        Engine::DropHandler::Get().AddHoverHandler(name, [this](Engine::DropContext ctx) { hovered = true; });
    }

    void SceneWindow::DrawWindow()
    {
        if (hoveredObject) {
            hoveredObject->SetSelected(false);
            hoveredObject = nullptr;
        }

        const bool overGizmo = !Engine::SelectionManager::Get().GetSelection().empty() && ImGuizmo::IsOver();

        ImGuiWindowFlags flags = ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse | ImGuiWindowFlags_MenuBar;
        if (overGizmo || ImGuizmo::IsUsing()) flags |= ImGuiWindowFlags_NoMove;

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
            viewportPos = ImGui::GetCursorScreenPos();

            // Get the current scene size
            ImVec2 newSceneWindowSize = ImGui::GetContentRegionAvail();

            if (newSceneWindowSize.x > 0 && newSceneWindowSize.y > 0 &&
                (newSceneWindowSize.x != sceneWindowSize.x || newSceneWindowSize.y != sceneWindowSize.y))
            {
                sceneWindowSize = Vector2(newSceneWindowSize.x, newSceneWindowSize.y);
                sceneCamera.SetViewportSize(sceneWindowSize.x, sceneWindowSize.y);
                shouldRefresh = true;
            }

            // Update camera only when interacting with Scene and not writing
            if (!ImGui::GetIO().WantTextInput)
            {
                if (ImGui::IsWindowHovered())
                {
                    if (Input::GetMouseButton(SDL_BUTTON_RIGHT) && !isRotating && !isOrbiting) isRotating = true;
                    if (Input::GetKey(SDL_SCANCODE_LALT) && Input::GetMouseButton(SDL_BUTTON_LEFT) && !isOrbiting && !isRotating && !overGizmo) isOrbiting = true;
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
            }

            // Update camera matrices
            viewMatrix = sceneCamera.GetViewMatrix();
            projectionMatrix = sceneCamera.GetProjectionMatrix();

            // Select Object
            if (!Input::GetMouseButton(SDL_BUTTON_LEFT))
            {
                if (waitMouseRelease)
                {
                    waitMouseRelease = false;
                    if (!singlePicking) SelectMultiple();
                    singlePicking = true;
                }
            }

            if (Input::GetMouseButtonDown(SDL_BUTTON_LEFT) && !overGizmo && ImGui::IsWindowHovered() && !isOrbiting)
            {
                PickingPhase();
                waitMouseRelease = true;
            }

            // Get the current cursor position and the available content region size for the scene window
            ImVec2 cursorScreenPos = ImGui::GetCursorScreenPos();

            ImGui::Image(fbo.RENDER_TO_TEXTURE_ID, newSceneWindowSize, ImVec2(0, 1), ImVec2(1, 0));

            if (waitMouseRelease)
            {
                endPickingPosition = ImGui::GetMousePos();
                 if (abs(initialPickingPosition.x - endPickingPosition.x) > 5 || abs(initialPickingPosition.y - endPickingPosition.y) > 5) singlePicking = false;
                if (!singlePicking)
                {
                    ImDrawList* draw_list = ImGui::GetWindowDrawList();
                    draw_list->AddRectFilled(initialPickingPosition, endPickingPosition, IM_COL32(50, 100, 255, 40));
                }
            }

            if (ImGui::BeginDragDropTarget())
            {
                std::shared_ptr<GameObject> hoveredObject = sceneCamera.Is2D() ? GetHoveredObject2D() : GetHoveredObject3D();
                if (hoveredObject)
                {
                    hoveredObject->SetSelected(true);
                    this->hoveredObject = hoveredObject;
                }
                else
                {
                    this->hoveredObject = nullptr;
                    SelectionManager::Get().ClearSelection();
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
                Vector3 center;
                if (selection.size() == 1)
                {
                    center = selection[0]->transform->GetWorldPosition();
                    gizmoMat = selection[0]->transform->GetWorldMatrix();
                }
                else
                {
                    center = Vector3::zero;
                    for (const auto& obj : selection)
                        center += obj->transform->GetWorldPosition();
                    gizmoMat = Matrix4x4::Translate(center / static_cast<float>(selection.size()));
                }

                if (centerMode)
                {
                    if (!ImGuizmo::IsUsing()) dragCenter = GetSelectionCenter(selection, Vector3(gizmoMat.m[3][0], gizmoMat.m[3][1], gizmoMat.m[3][2]));

                    gizmoMat.m[3][0] = dragCenter.x;
                    gizmoMat.m[3][1] = dragCenter.y;
                    gizmoMat.m[3][2] = dragCenter.z;
                }

                const Matrix4x4 before = gizmoMat;

                ImGuizmo::SetOrthographic(sceneCamera.GetCamera().GetProjectionType() == Camera::ProjectionType::Orthographic);

                ImGuizmo::MODE gizmoMode = (ImGuizmo::MODE)mode;
                ImGuizmo::OPERATION op = (ImGuizmo::OPERATION)gizmoType;
                if (sceneCamera.Is2D())
                {
                    if (op == ImGuizmo::TRANSLATE) { op = (ImGuizmo::OPERATION)(ImGuizmo::TRANSLATE_X | ImGuizmo::TRANSLATE_Y); gizmoMode = ImGuizmo::WORLD; }
                    else if (op == ImGuizmo::ROTATE)    op = (ImGuizmo::OPERATION)(ImGuizmo::ROTATE_X | ImGuizmo::ROTATE_Y | ImGuizmo::ROTATE_Z);
                    else if (op == ImGuizmo::SCALE)     op = (ImGuizmo::OPERATION)(ImGuizmo::SCALE_X | ImGuizmo::SCALE_Y | ImGuizmo::SCALE_Z);
                }

                const bool jPressed = Input::GetKey(SDL_SCANCODE_J);
                const float* snap = nullptr;
                float snapValuesTranslation[3] = { snapValueTranslation, snapValueTranslation, snapValueTranslation };
                 
                if (jPressed)
                {
                    switch ((ImGuizmo::OPERATION)gizmoType)
                    {
                    case ImGuizmo::TRANSLATE: 
                        snap = snapValuesTranslation;
                        break;
                    case ImGuizmo::ROTATE:    snap = snapValuesRotation; break;
                    case ImGuizmo::SCALE:     snap = snapValuesScale; break;
                    default: break;
                    }
                }
                else if (snapActive && (ImGuizmo::OPERATION)gizmoType==ImGuizmo::TRANSLATE) {
                    snap = snapValuesTranslation;
                }
                ImGuizmo::Enable(!waitMouseRelease);

                //get the local bounds, work in progress
				const bool useBounds = false; // Erase this line when this is finished
                float localBoundsData[6] = {};
                const float* localBounds = nullptr;
                if (useBounds)
                {
                    const Bounds selectionBounds = SelectionManager::Get().GetBoundingBox();
                    if (selectionBounds.valid)
                    {
                        const Vector3 extents = selectionBounds.Extents();
                        localBoundsData[0] = -extents.x; localBoundsData[1] = -extents.y; localBoundsData[2] = -extents.z;
                        localBoundsData[3] = extents.x;  localBoundsData[4] = extents.y;  localBoundsData[5] = extents.z;
                        localBounds = localBoundsData;
                    }
                }

                ImGuizmo::Manipulate(viewMatrix.data(), projectionMatrix.data(), op, gizmoMode, gizmoMat.data(), nullptr, snap, useBounds ? localBounds : nullptr, useBounds ? snap : nullptr);

                if (ImGuizmo::IsUsing())
                {
                    if (!gizmoActive && op == ImGuizmo::TRANSLATE && Input::GetKey(SDL_SCANCODE_LALT)) for (auto& go : selection) GameObject::Duplicate(go);
                    gizmoActive = true;
                    if (centerMode) dragCenter = Vector3(gizmoMat.m[3][0], gizmoMat.m[3][1], gizmoMat.m[3][2]);
                    delta = gizmoMat * before.Inverse();

                    for (const auto& obj : selection)
                    {
                        if (!HasSelectedAncestor(obj, selection))
                        {
                            UpdateTransform(obj);
                            UpdateAABB(obj);
                        }
                    }
                }
                else if (gizmoActive)
                {
                    gizmoActive = false;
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
            renderer->UpdateAABB();
        else if (auto spriteRenderer = obj->TryGetComponent<SpriteRenderer>())
            spriteRenderer->UpdateAABB();

        for (const auto& child : obj->GetChildren()) UpdateAABB(child.second);
    }

    void SceneWindow::SceneMenuBar()
    {
        if (ImGui::BeginMenuBar())
        {
            if (ImGui::MenuItem(centerMode ? "Center" : "Pivot")) centerMode = !centerMode;
            ImGui::SetItemTooltip("Gizmo position: object pivot or center of its renderers");
            ImGui::SeparatorEx(ImGuiSeparatorFlags_Vertical);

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

            bool is2D = sceneCamera.Is2D();
            if (ImGui::MenuItem("2D", nullptr, &is2D)) sceneCamera.Set2D(is2D);
            ImGui::SetItemTooltip("Toggle 2D mode");

            ImGui::SeparatorEx(ImGuiSeparatorFlags_Vertical);

            ImGui::MenuItem(ICON_FA_EYE, nullptr, &showFrustum);
            ImGui::SetItemTooltip("Toggle show frustum culling in Scene view");

            ImGui::SeparatorEx(ImGuiSeparatorFlags_Vertical);

            auto& scene = SceneManager::Get().GetActiveScene();
            ImGui::MenuItem("Octree", nullptr, &scene->useOctree);

            ImGui::SeparatorEx(ImGuiSeparatorFlags_Vertical);

            ImGui::MenuItem("Draw Octree", nullptr, &scene->drawOctree);

            ImGui::SeparatorEx(ImGuiSeparatorFlags_Vertical);

             ImGui::MenuItem(ICON_FA_STAIRS, nullptr, &snapActive);
            ImGui::SetItemTooltip("Snap objects on translation");
            ImGui::InputFloat("", &snapValueTranslation);


            // Draw Gizmos button
            const ImGuiStyle& style = ImGui::GetStyle();
            float iconW = ImGui::CalcTextSize(ICON_MD_VIEW_IN_AR).x;
            ImGui::SetCursorPosX(ImGui::GetWindowWidth() - iconW - style.ItemSpacing.x * 2.0f - style.WindowPadding.x);

            ImGui::MenuItem(ICON_MD_VIEW_IN_AR, nullptr, &showGizmos);
            ImGui::SetItemTooltip("Toggle gizmos");

            ImGui::EndMenuBar();
        }

        if (!ImGui::GetIO().WantTextInput)
        {
            if (Input::GetKey(SDL_SCANCODE_LALT) && Input::GetKeyDown(SDL_SCANCODE_G)) showGrid = !showGrid;
            if (Input::GetKey(SDL_SCANCODE_LALT) && Input::GetKeyDown(SDL_SCANCODE_T)) SetDrawMode(DrawMode::TEXTURED);
            if (Input::GetKey(SDL_SCANCODE_LALT) && Input::GetKeyDown(SDL_SCANCODE_R)) SetDrawMode(DrawMode::TEXTURED_WIREFRAME);
            if (Input::GetKey(SDL_SCANCODE_LALT) && Input::GetKeyDown(SDL_SCANCODE_W)) SetDrawMode(DrawMode::WIREFRAME);
            if (Input::GetKey(SDL_SCANCODE_LALT) && Input::GetKeyDown(SDL_SCANCODE_C)) SetDrawMode(DrawMode::CHECKERS);
            if (Input::GetKey(SDL_SCANCODE_LALT) && Input::GetKeyDown(SDL_SCANCODE_L)) showLight = !showLight;
        }
    }

    void SceneWindow::BeginRender()
    {
        if (fbo.FBO_ID == 0 || shouldRefresh)
        {
            CreateFBO((int)sceneWindowSize.x, (int)sceneWindowSize.y, fbo);
            shouldRefresh = false;
        }

        RenderContext ctx;
        ctx.view = viewMatrix;
        ctx.projection = projectionMatrix;
        ctx.cameraPos = sceneCamera.GetPosition();
        ctx.is2D = sceneCamera.Is2D();
        ctx.worldByPixel = sceneCamera.GetWorldByPixel();

        RenderModule::Get().BeginPass(fbo, (int)sceneWindowSize.x, (int)sceneWindowSize.y, ctx);
        if (showGrid) RenderModule::Get().DrawGrid(ctx);
    }

    void SceneWindow::EndRender() const
    {
        RenderModule::Get().BeginOverlay();

        if (showGizmos)
        {
            SceneManager::Get().GetActiveScene()->DrawGizmos();
            Gizmos::Flush(viewMatrix, projectionMatrix);
        }

        RenderModule::Get().EndPass();
    }

    void SceneWindow::PickingPhase()
    {
        const ImVec2 m = ImGui::GetMousePos();
        initialPickingPosition = m;

        if (m.x < viewportPos.x || m.y < viewportPos.y || m.x > viewportPos.x + sceneWindowSize.x || m.y > viewportPos.y + sceneWindowSize.y)
            return;

        auto picked = sceneCamera.Is2D() ? GetHoveredObject2D() : GetHoveredObject3D();

        if (!Input::GetKey(SDL_SCANCODE_LCTRL)) SelectionManager::Get().ClearSelection();
        if (picked)
        {
            SelectionManager::Get().Select(picked);
            picked->SetSelected(true);
        }
    }

    void SceneWindow::SelectMultiple() //in progress
    {
        /* float xCenter = (initialPickingPosition.x + endPickingPosition.x) / 2;
        float yCenter = (initialPickingPosition.y + endPickingPosition.y) / 2;
        float xLeft, xRight, yTop, yBottom;
        if (initialPickingPosition.x > endPickingPosition.x) {
            xLeft = endPickingPosition.x;
            xRight = initialPickingPosition.x;
        }
        else {
            xLeft = initialPickingPosition.x;
            xRight = endPickingPosition.x;
        }
        if (initialPickingPosition.y > endPickingPosition.y) {
            yBottom = endPickingPosition.y;
            yTop = initialPickingPosition.y;
        }
        else {
            yBottom = initialPickingPosition.y;
            yTop = endPickingPosition.y;
        }

        Raycast top(ImVec2(xCenter, yTop), sceneWindowSize, projectionMatrix, viewMatrix);
        Raycast bottom(ImVec2(xCenter, yBottom), sceneWindowSize, projectionMatrix, viewMatrix);
        Raycast left(ImVec2(xLeft, yCenter), sceneWindowSize, projectionMatrix, viewMatrix);
        Raycast right(ImVec2(xRight, yCenter), sceneWindowSize, projectionMatrix, viewMatrix);
        Raycast center(ImVec2(xCenter, yCenter), sceneWindowSize, projectionMatrix, viewMatrix);

        Frustum selectionFrustum;
        selectionFrustum.SetNearFace(Vector4(-sceneCamera.GetForward(), center.GetInitialPosition().magnitude()));
        selectionFrustum.SetFarFace(Vector4(sceneCamera.GetForward(), (center.GetInitialPosition() + sceneCamera.GetForward() * 1000).magnitude()));
        selectionFrustum.SetRightFace(Vector4(sceneCamera.GetRight(), left.GetInitialPosition().magnitude()));
        selectionFrustum.SetLeftFace(Vector4(-sceneCamera.GetRight(), left.GetInitialPosition().magnitude()));
        selectionFrustum.SetTopFace(Vector4(sceneCamera.GetUp(), top.GetInitialPosition().magnitude()));
        selectionFrustum.SetBottomFace(Vector4(-sceneCamera.GetUp(), bottom.GetInitialPosition().magnitude()));
        std::vector<std::shared_ptr<GameObject>> selection;
        SceneManager::Get().GetActiveScene()->MultipleSelection(selectionFrustum, selection);
        for (auto& o : selection) {
            SelectionManager::Get().Select(o);
            o->SetSelected(true);
        }*/
    }

    std::shared_ptr<GameObject> SceneWindow::GetHoveredObject3D()
    {
        const ImVec2 m = ImGui::GetMousePos();
        const float mx = m.x - viewportPos.x, my = m.y - viewportPos.y;
        if (mx < 0 || my < 0 || mx > sceneWindowSize.x || my > sceneWindowSize.y) return nullptr;

        Engine::Raycast ray(ImVec2(mx, my), sceneWindowSize, projectionMatrix, viewMatrix);
        std::vector<std::shared_ptr<GameObject>> candidates;
        SceneManager::Get().GetActiveScene()->CollectRayCandidates(ray.GetInitialPosition(), ray.GetDirection(), candidates);

        std::shared_ptr<GameObject> best;
        float bestT = FLT_MAX;
        for (auto& obj : candidates)
        {
            float t;
            if (auto* mr = obj->TryGetComponent<MeshRenderer>())
            {
                const Matrix4x4 world = obj->transform->GetWorldMatrix();
                for (auto& mesh : mr->GetMeshes())
                {
                    if (!mesh || mesh->GetVertices().empty()) continue;
                    const Engine::AABB box = mesh->GetAABB();
                    float boxT;

                    if (!ray.IntersectRayAABB(box.GetMin(), box.GetMax(), boxT) || boxT >= bestT) continue;
                    if (ray.IntersectRayMesh(*mesh, world, t) && t < bestT) { bestT = t; best = obj; }
                }
            }
            else if (auto* sr = obj->TryGetComponent<SpriteRenderer>())
            {
                if (sr->IntersectsRay(ray.GetInitialPosition(), ray.GetDirection(), t) && t < bestT)
                {
                    bestT = t;
                    best = obj;
                }
            }
        }
        return best;
    }

    std::shared_ptr<GameObject> SceneWindow::GetHoveredObject2D()
    {
        const ImVec2 mouse = ImGui::GetMousePos();
        const float mx = mouse.x - viewportPos.x, my = mouse.y - viewportPos.y;
        if (mx < 0 || my < 0 || mx > sceneWindowSize.x || my > sceneWindowSize.y) return nullptr;

        const float nx = 2.0f * mx / sceneWindowSize.x - 1.0f;
        const float ny = 1.0f - 2.0f * my / sceneWindowSize.y;
        const Matrix4x4 invViewProj = (projectionMatrix * viewMatrix).Inverse();

        auto unproject = [&](float z) {
            const Vector4 p = invViewProj.MultiplyVector4(Vector4(nx, ny, z, 1.0f));
            return Vector3(p.x / p.w, p.y / p.w, p.z / p.w);
            };

        const Vector3 origin = unproject(-1.0f);
        Vector3 dir = unproject(1.0f) - origin;
        dir = dir / sqrtf(dir.x * dir.x + dir.y * dir.y + dir.z * dir.z);

        std::vector<std::shared_ptr<GameObject>> candidates;
        SceneManager::Get().GetActiveScene()->CollectRayCandidates(origin, dir, candidates);

        std::shared_ptr<GameObject> best;
        float bestT = FLT_MAX;
        int bestOrder = INT_MIN;

        Engine::Raycast ray(ImVec2(mx, my), sceneWindowSize, projectionMatrix, viewMatrix);
        for (auto& obj : candidates)
        {
            float t;
            if (auto* sr = obj->TryGetComponent<SpriteRenderer>())
            {
                if (!sr || !sr->IntersectsRay(origin, dir, t)) continue;

                const bool closer = t < bestT - 1e-4f;
                const bool sameDepth = fabsf(t - bestT) <= 1e-4f;
                if (closer || (sameDepth && sr->sortingOrder > bestOrder))
                {
                    best = obj;
                    bestT = t;
                    bestOrder = sr->sortingOrder;
                }
            }
            else if (auto* mr = obj->TryGetComponent<MeshRenderer>())
            {
                const Matrix4x4 world = obj->transform->GetWorldMatrix();
                for (auto& mesh : mr->GetMeshes())
                {
                    if (!mesh || mesh->GetVertices().empty()) continue;
                    const Engine::AABB box = mesh->GetAABB();
                    float boxT;

                    if (!ray.IntersectRayAABB(box.GetMin(), box.GetMax(), boxT) || boxT >= bestT) continue;
                    if (ray.IntersectRayMesh(*mesh, world, t) && t < bestT) { bestT = t; best = obj; }
                }
            }
        }
        return best;
    }

    void SceneWindow::SetDrawMode(Engine::DrawMode drawMode) {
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

    bool SceneWindow::IsInsideWindow(Engine::Vector2 pos)
    {
        return pos.x >= position.x &&
            pos.x <= position.x + size.x &&
            pos.y >= position.y &&
            pos.y <= position.y + size.y;
    }

    // Auto-registration of the SceneWindow in the WindowRegistry
    namespace
    {
        bool registered = Editor::WindowRegistry::Register([]() -> std::unique_ptr<Editor::WindowsManager> { return std::make_unique<Editor::SceneWindow>(); });
    }
}