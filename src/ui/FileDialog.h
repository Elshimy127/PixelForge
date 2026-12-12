#pragma once

#include <string>

namespace pixelforge {

/// @brief Thin Win32 Open/Save file dialog helpers isolated from core domain logic.
class FileDialog {
public:
    static bool openImageFile(void* ownerHwnd, std::string& outPath);
    static bool saveFile(
        void* ownerHwnd,
        const std::string& defaultExt,
        const std::string& formatLabel,
        std::string& outPath);
};

}  // namespace pixelforge
