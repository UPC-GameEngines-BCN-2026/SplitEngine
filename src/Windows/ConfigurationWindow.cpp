#include "ConfigurationWindow.h"
#include "WindowRegistry.h"

ConfigurationWindow::ConfigurationWindow()
{
	this->name = "Configuration";
}

void ConfigurationWindow::DrawWindow()
{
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

}

// Auto-registration of the ConfigurationWindow in the WindowRegistry
namespace
{
    bool registered = WindowRegistry::Register([]() -> std::unique_ptr<WindowsManager> { return std::make_unique<ConfigurationWindow>(); });
}