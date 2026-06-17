#include "UI.h"

#include <algorithm>
#include <chrono>
#include <fstream>
#include <iomanip>
#include <sstream>

namespace fs = std::filesystem;

// =============================
// Internal state
// =============================
namespace {
    fs::path NotesRoot = UI::TextViewer::RootFolder;

    char NewFileName[256]{};
    char RenameBuffer[256]{};

    fs::path PendingDelete;
    fs::path PendingRename;

    bool ShowDeleteConfirm = false;
    bool ShowRenamePopup = false;
    bool ShowLargeFileWarning = false;

    std::ofstream g_log;

    constexpr size_t LARGE_FILE_THRESHOLD = 1024 * 1024;  // 1 MB

    bool IsSupportedFile(const fs::path& path) {
        std::string ext = path.extension().string();
        std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);
        return ext == ".txt" || ext == ".ini" || ext == ".json" || ext == ".log" || ext == ".md" || ext == ".xml" || ext == ".yaml" || ext == ".yml" || ext == ".toml" || ext == ".csv" || ext == ".psc";
    }

    void Log(const std::string& msg) {
        if (!g_log.is_open()) return;
        auto now = std::chrono::system_clock::now();
        auto time = std::chrono::system_clock::to_time_t(now);
        g_log << "[" << std::put_time(std::localtime(&time), "%F %T") << "] " << msg << std::endl;
    }
}

// =============================
// Register UI
// =============================
void UI::Register() {
    if (!SKSEMenuFramework::IsInstalled()) return;

    fs::path logPath = fs::path(SKSE::log::log_directory().value()) / "SimpleTextViewer.log";
    g_log.open(logPath, std::ios::out | std::ios::app);
    Log("SimpleTextViewer loaded");

    TextViewer::RefreshFileList();

    SKSEMenuFramework::SetSection("Simple Text Viewer");
    SKSEMenuFramework::AddSectionItem("Notes", []() { TextViewer::RenderExplorer(); });

    TextViewer::EditorWindow = SKSEMenuFramework::AddWindow(TextViewer::RenderEditorWindow, true);
    TextViewer::EditorWindow->IsOpen = false;
}

// =============================
// Refresh file list
// =============================
void UI::TextViewer::RefreshFileList() {
    FileList.clear();

    if (!fs::exists(NotesRoot)) {
        Log("Notes root does not exist: " + NotesRoot.string());
        return;
    }

    for (const auto& entry : fs::directory_iterator(NotesRoot)) {
        FileList.push_back(entry.path());
    }

    Log("RefreshFileList: " + std::to_string(FileList.size()) + " items in " + NotesRoot.string());
}

// =============================
// Save file
// =============================
void UI::TextViewer::SaveCurrentFile() {
    if (CurrentOpenFile.empty()) return;

    std::ofstream out(CurrentOpenFile, std::ios::trunc);
    if (out.is_open()) {
        out << TextBuffer;
        out.close();
        Log("Saved file: " + CurrentOpenFile.string());
    }
}

// =============================
// Explorer
// =============================
void __stdcall UI::TextViewer::RenderExplorer() {
    ImGuiMCP::TextWrapped("Location: %s", NotesRoot.string().c_str());

    if (ImGuiMCP::Button("Refresh")) {
        RefreshFileList();
        Log("Manual refresh triggered");
    }

    ImGuiMCP::Separator();

    // -----------------------------
    // Create file
    // -----------------------------
    ImGuiMCP::InputText("New File", NewFileName, sizeof(NewFileName));
    ImGuiMCP::SameLine();
    if (ImGuiMCP::Button("Create") && strlen(NewFileName) > 0) {
        fs::path newPath = NotesRoot / NewFileName;
        if (newPath.extension().empty()) newPath += ".txt";

        std::ofstream(newPath).close();
        Log("Created new file: " + newPath.string());
        NewFileName[0] = '\0';
        RefreshFileList();
    }

    if (FileList.empty()) {
        ImGuiMCP::Text("Empty.");
        return;
    }

    // -----------------------------
    // File list
    // -----------------------------
    for (auto& path : FileList) {
        std::string name = path.filename().string();

        ImGuiMCP::ImVec2 avail;
        ImGuiMCP::GetContentRegionAvail(&avail);

        float selectWidth = avail.x - 160.0f;
        if (selectWidth < 50.0f) selectWidth = 50.0f;

        if (fs::is_directory(path)) continue;
        if (!IsSupportedFile(path)) continue;

        if (ImGuiMCP::Selectable(name.c_str(), false, 0, ImGuiMCP::ImVec2(selectWidth, 0))) {
            ShowLargeFileWarning = false;

            std::error_code ec;
            auto size = fs::file_size(path, ec);
            if (!ec && size > LARGE_FILE_THRESHOLD) {
                ShowLargeFileWarning = true;
                Log("Large file opened (>1MB): " + path.string());
            }

            std::ifstream file(path, std::ios::binary);
            if (file.is_open()) {
                std::string content((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());

                // 🔹 Sanitize null bytes so ImGui doesn't truncate
                for (char& c : content) {
                    if (c == '\0') c = '\n';
                }

                memset(TextBuffer, 0, sizeof(TextBuffer));
                strncpy_s(TextBuffer, sizeof(TextBuffer), content.c_str(), _TRUNCATE);

                CurrentOpenFile = path;
                EditorWindow->IsOpen = true;
                Log("Opened file: " + path.string());
            }
        }

        ImGuiMCP::SameLine(selectWidth + 10.0f);

        if (ImGuiMCP::Button(("Rename##" + name).c_str())) {
            PendingRename = path;
            strncpy_s(RenameBuffer, name.c_str(), sizeof(RenameBuffer));
            ShowRenamePopup = true;
        }

        ImGuiMCP::SameLine();

        if (ImGuiMCP::Button(("Delete##" + name).c_str())) {
            PendingDelete = path;
            ShowDeleteConfirm = true;
        }
    }

    // -----------------------------
    // Rename popup
    // -----------------------------
    if (ShowRenamePopup) ImGuiMCP::OpenPopup("Rename File");

    if (ImGuiMCP::BeginPopupModal("Rename File", nullptr, ImGuiMCP::ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGuiMCP::InputText("New name", RenameBuffer, sizeof(RenameBuffer));

        if (ImGuiMCP::Button("OK")) {
            fs::rename(PendingRename, PendingRename.parent_path() / RenameBuffer);
            PendingRename.clear();
            ShowRenamePopup = false;
            RefreshFileList();
            ImGuiMCP::CloseCurrentPopup();
        }

        ImGuiMCP::SameLine();

        if (ImGuiMCP::Button("Cancel")) {
            PendingRename.clear();
            ShowRenamePopup = false;
            ImGuiMCP::CloseCurrentPopup();
        }

        ImGuiMCP::EndPopup();
    }

    // ==============================
    // Delete popup (centered & landscape)
    // ==============================
    if (ShowDeleteConfirm) ImGuiMCP::OpenPopup("Confirm Delete");

    // Set popup position to center of the main viewport
    auto viewport = ImGuiMCP::GetMainViewport();
    ImGuiMCP::SetNextWindowPos(ImGuiMCP::ImVec2(viewport->Pos.x + viewport->Size.x * 0.5f, viewport->Pos.y + viewport->Size.y * 0.5f), ImGuiMCP::ImGuiCond_Appearing, ImGuiMCP::ImVec2(0.5f, 0.5f)  // pivot in the center
    );

    // Force a minimum width to make it landscape
    ImGuiMCP::SetNextWindowSize(ImGuiMCP::ImVec2(400.0f, 0.0f), ImGuiMCP::ImGuiCond_Appearing);

    if (ImGuiMCP::BeginPopupModal("Confirm Delete", nullptr, ImGuiMCP::ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGuiMCP::TextWrapped("Delete this file?");
        ImGuiMCP::Separator();
        ImGuiMCP::TextWrapped("%s", PendingDelete.filename().string().c_str());

        if (ImGuiMCP::Button("Yes")) {
            fs::remove(PendingDelete);
            PendingDelete.clear();
            ShowDeleteConfirm = false;
            RefreshFileList();
            ImGuiMCP::CloseCurrentPopup();
        }

        ImGuiMCP::SameLine();

        if (ImGuiMCP::Button("No")) {
            PendingDelete.clear();
            ShowDeleteConfirm = false;
            ImGuiMCP::CloseCurrentPopup();
        }

        ImGuiMCP::EndPopup();
    }
}

// =============================
// Editor window
// =============================
void __stdcall UI::TextViewer::RenderEditorWindow() {
    auto viewport = ImGuiMCP::GetMainViewport();

    // -----------------------------
    // Set default size
    // -----------------------------
    ImGuiMCP::SetNextWindowSize(ImGuiMCP::ImVec2{viewport->Size.x * 0.8f, viewport->Size.y * 0.8f}, ImGuiMCP::ImGuiCond_Appearing);

    // -----------------------------
    // Set default position to center
    // -----------------------------
    ImGuiMCP::SetNextWindowPos(ImGuiMCP::ImVec2(viewport->Pos.x + viewport->Size.x * 0.5f, viewport->Pos.y + viewport->Size.y * 0.5f), ImGuiMCP::ImGuiCond_Appearing, ImGuiMCP::ImVec2(0.5f, 0.5f)  // pivot in the center
    );

    bool open = EditorWindow->IsOpen;

    std::string title = "Editing: " + CurrentOpenFile.filename().string() + "###TextEditor";

    if (ImGuiMCP::Begin(title.c_str(), &open, ImGuiMCP::ImGuiWindowFlags_MenuBar)) {
        // 🔹 ESC closes editor window
        if (ImGuiMCP::IsKeyPressed(ImGuiMCP::ImGuiKey_Escape)) {
            open = false;
        }

        if (ShowLargeFileWarning) {
            ImGuiMCP::TextWrapped("⚠ Large file (>1 MB). Do not edit or save.");
            ImGuiMCP::Separator();
        }

        if (ImGuiMCP::BeginMenuBar()) {
            if (ImGuiMCP::BeginMenu("File")) {
                if (ImGuiMCP::MenuItem("Save")) SaveCurrentFile();
                if (ImGuiMCP::MenuItem("Close")) open = false;
                ImGuiMCP::EndMenu();
            }
            ImGuiMCP::EndMenuBar();
        }

        ImGuiMCP::InputTextMultiline("##editor", TextBuffer, sizeof(TextBuffer), ImGuiMCP::ImVec2(-1.0f, -1.0f), 0, nullptr, nullptr);

        ImGuiMCP::End();
    }

    EditorWindow->IsOpen = open;
}
