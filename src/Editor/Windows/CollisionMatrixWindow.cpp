#include "CollisionMatrixWindow.h"
#include <imgui.h>
#include <glad/glad.h>
#include <SDL3/SDL_version.h>
#include <glm/glm.hpp>
#include "WindowRegistry.h"

namespace Editor
{
    using namespace Engine;

    CollisionMatrixWindow::CollisionMatrixWindow()
    {
        this->name = "Collision Matrix";
        this->showWindow = false;
    }

    void CollisionMatrixWindow::DrawWindow()
    {
        if (!showWindow) return;

        ImGui::SetNextWindowSize(ImVec2(400, 200), ImGuiCond_FirstUseEver);
        if (ImGui::Begin("Collision Matrix", &showWindow))
        {
            DrawCollisionMatrix();
        }

        ImGui::End();
    }

    void CollisionMatrixWindow::DrawCollisionMatrix()
    {
        auto& layerManager = LayerManager::Get();
        auto& collisionMatrix = layerManager.GetCollisionMatrix();

        const auto& order = layerManager.GetOrder();
        const auto& layers = layerManager.GetLayers();

        if (order.empty()) return;

        ImGui::SeparatorText("Configure layer collisions");

        if (ImGui::Button("Enable all")) collisionMatrix.SetAllCollisions(true);
        ImGui::SameLine();
        if (ImGui::Button("Disable all")) collisionMatrix.SetAllCollisions(false);

        ImGui::Separator();

        ImGui::BeginChild("CollisionMatrixScroll", ImVec2(0, 0), false, ImGuiWindowFlags_HorizontalScrollbar);

        const int layerCount = static_cast<int>(order.size());
        const int columnCount = layerCount + 1;

        if (ImGui::BeginTable("CollisionMatrixTable", columnCount,
            ImGuiTableFlags_Borders
            | ImGuiTableFlags_RowBg
            | ImGuiTableFlags_SizingFixedFit))
        {
            const float rowHeaderWidth = 120.0f;
            const float columnWidth = 90.0f;

            for (int i = 0; i < layerCount; ++i)
                ImGui::TableSetupColumn(layers.at(order[i]).c_str(), ImGuiTableColumnFlags_WidthFixed, columnWidth);

            ImGui::TableSetupColumn("Layer", ImGuiTableColumnFlags_WidthFixed, rowHeaderWidth);
            ImGui::TableHeadersRow();

            for (int row = 0; row < layerCount; ++row)
            {
                const uint64_t rowId = order[row];
                auto rowIt = layers.find(rowId);
                if (rowIt == layers.end()) continue;

                ImGui::TableNextRow();

                // Show only the top right triangle
                for (int column = row; column < layerCount; ++column)
                {
                    const uint64_t columnId = order[column];
                    ImGui::TableSetColumnIndex(column);
                    bool canCollide = collisionMatrix.CanCollide(rowId, columnId);

                    ImGui::PushID(row);
                    ImGui::PushID(column);

                    const float checkboxWidth = ImGui::GetFrameHeight();
                    const float cellWidth = ImGui::GetContentRegionAvail().x;

                    if (cellWidth > checkboxWidth)
                        ImGui::SetCursorPosX(ImGui::GetCursorPosX() + (cellWidth - checkboxWidth) * 0.5f);

                    if (ImGui::Checkbox("##Collision", &canCollide))
                        collisionMatrix.SetCollide(rowId, columnId, canCollide);

                    ImGui::PopID();
                    ImGui::PopID();
                }

                ImGui::TableSetColumnIndex(layerCount);
                ImGui::TextUnformatted(rowIt->second.c_str());
            }

            ImGui::EndTable();
        }

        ImGui::EndChild();
    }

    // Auto-registration of the CollisionMatrixWindow in the WindowRegistry
    namespace
    {
        bool registered = WindowRegistry::Register([]() -> std::unique_ptr<WindowsManager> { return std::make_unique<CollisionMatrixWindow>(); });
    }
}