#pragma once
#include <filesystem>

// Only called on directories created exclusively by the current test.
inline void removeTestHistory(const std::wstring& root){
    std::filesystem::remove_all(root+L"\\backups");
    std::filesystem::remove(root+L"\\last-build");
}
