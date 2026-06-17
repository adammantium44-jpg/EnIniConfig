#include "Plugin.h"

void OnMessage(SKSE::MessagingInterface::Message* message) {
    // We don't need to do anything here for this specific mod
}

SKSEPluginLoad(const SKSE::LoadInterface* skse) {
    SKSE::Init(skse);
    SKSE::GetMessagingInterface()->RegisterListener(OnMessage);
    SetupLog();

    logger::info("Simple Text Viewer loaded");

    // This starts our UI logic
    UI::Register();

    return true;
}