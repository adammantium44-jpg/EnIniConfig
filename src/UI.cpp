#include "UI.h"

void __stdcall UI::Test::Render() {
    ImGuiMCP::Text("EnIniConfig - Test Page");
    ImGuiMCP::Separator();
    ImGuiMCP::TextWrapped("Jika kamu melihat ini, SKSE Menu Framework sudah terhubung dengan plugin EnIniConfig.");
}

void UI::Register() {
    if (!SKSEMenuFramework::IsInstalled()) return;

    SKSEMenuFramework::SetSection("EnIniConfig");
    SKSEMenuFramework::AddSectionItem("Test", UI::Test::Render);
}