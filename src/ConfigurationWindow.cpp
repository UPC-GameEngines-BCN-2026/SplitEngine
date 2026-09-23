#include "ConfigurationWindow.h"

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

}
