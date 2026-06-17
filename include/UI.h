#pragma once
#include <filesystem>
#include <string>
#include <vector>

#include "SKSEMenuFramework.h"

namespace UI {
    void Register();

    namespace TextViewer {
        inline std::string RootFolder = "Data\\SKSE\\Plugins\\SimpleTextViewer";
        inline std::vector<std::filesystem::path> FileList;
        inline std::filesystem::path CurrentOpenFile;

        // Increased editor buffer to 1024 KB (1 MB)
        inline char TextBuffer[1024 * 1024];

        inline MENU_WINDOW EditorWindow;

        void RefreshFileList();
        void SaveCurrentFile();

        void __stdcall RenderExplorer();
        void __stdcall RenderEditorWindow();
    }
};
