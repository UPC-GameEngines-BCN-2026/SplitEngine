#include "ConfigurationWindow.h"
#include <glad/glad.h>

void ConfigurationWindow::draw() {
    if (!ImGui::Begin("Configuration")) {
        ImGui::End();
        return;
    }
    ImGui::Text("Options");
    drawApplicationTab();
    drawWindowTab();
    drawHardwareTab();
    ImGui::End();
}

void ConfigurationWindow::drawApplicationTab()
{

}

void ConfigurationWindow::drawWindowTab()
{

}

void ConfigurationWindow::drawHardwareTab()
{
    const char* cpu = "";

    const char* ram = "";

    const char* caps = "";

    const GLubyte* gpuByte = glGetString(GL_RENDERER);
    const char* gpu = reinterpret_cast<const char*>(gpuByte);

    const GLubyte* gpuBrandByte = glGetString(GL_VENDOR);
    const char* gpuBrand = reinterpret_cast<const char*>(gpuBrandByte);

    const char* vramBudget = "";

    const char* vramUsage = "";

    const char* vramAvailable = "";

    const char* vramReserved = "";

    if (ImGui::TreeNodeEx("Hardware", ImGuiTreeNodeFlags_Framed)) {
        ImGui::Separator();

        ImGui::Text("CPUs: ");
        ImGui::SameLine();
        ImGui::PushStyleColor(ImGuiCol_Text, specsColor);
        ImGui::Text(cpu);
        ImGui::PopStyleColor();

        ImGui::Text("System RAM: ");
        ImGui::SameLine();
        ImGui::PushStyleColor(ImGuiCol_Text, specsColor);
        ImGui::Text(ram);
        ImGui::PopStyleColor();

        ImGui::Text("Caps: ");
        ImGui::SameLine();
        ImGui::PushStyleColor(ImGuiCol_Text, specsColor);
        ImGui::Text(caps);
        ImGui::PopStyleColor();

        ImGui::Separator();

        ImGui::Text("GPU: ");
        ImGui::SameLine();
        ImGui::PushStyleColor(ImGuiCol_Text, specsColor);
        ImGui::Text(gpu);
        ImGui::PopStyleColor();

        ImGui::Text("Brand: ");
        ImGui::SameLine();
        ImGui::PushStyleColor(ImGuiCol_Text, specsColor);
        ImGui::Text(gpuBrand);
        ImGui::PopStyleColor();

        ImGui::Text("VRAM Budget: ");
        ImGui::SameLine();
        ImGui::PushStyleColor(ImGuiCol_Text, specsColor);
        ImGui::Text(vramBudget);
        ImGui::PopStyleColor();

        ImGui::Text("VRAM Usage: ");
        ImGui::SameLine();
        ImGui::PushStyleColor(ImGuiCol_Text, specsColor);
        ImGui::Text(vramUsage);
        ImGui::PopStyleColor();

        ImGui::Text("VRAM Available: ");
        ImGui::SameLine();
        ImGui::PushStyleColor(ImGuiCol_Text, specsColor);
        ImGui::Text(vramAvailable);
        ImGui::PopStyleColor();

        ImGui::Text("VRAM Reserved: ");
        ImGui::SameLine();
        ImGui::PushStyleColor(ImGuiCol_Text, specsColor);
        ImGui::Text(vramReserved);
        ImGui::PopStyleColor();

        ImGui::TreePop();
    }
}
