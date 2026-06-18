#include "Plugin.h"

void OnMessage(SKSE::MessagingInterface::Message* message) {
    // Untuk mod test ini, tidak perlu handle message apapun
}

// Biarkan nama/signature fungsi sama persis seperti di template asli
SKSEPluginLoad(const SKSE::LoadInterface* skse) {
    SKSE::Init(skse);
    SKSE::GetMessagingInterface()->RegisterListener(OnMessage);
    SetupLog();

    logger::info("EnIniConfig test plugin loaded");

    // Mulai UI logic: register section & item ke SKSE Menu Framework
    UI::Register();

    return true;
}