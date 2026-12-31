#pragma once

#include "pet.h"
#include <windows.h>
#include <shlobj.h>
#include <string>

struct Preferences {
    int x = 0, y = 0, zoom = 100, opacity = 100;
    int costume = -1;
    bool usePortrait=true;
    bool top = true, roam = true, pinned = false;
    std::wstring directory;

    void load(const wchar_t* folder=L"DanXiaoHei") {
        PWSTR base = nullptr;
        if (FAILED(SHGetKnownFolderPath(FOLDERID_LocalAppData,0,nullptr,&base))) return;
        directory = std::wstring(base) + L"\\" + folder;
        CoTaskMemFree(base);
        auto file = directory + L"\\settings.ini";
        auto read = [&](const wchar_t* name, int fallback) {
            return int(GetPrivateProfileIntW(L"Pet",name,fallback,file.c_str()));
        };
        x = read(L"X",0);
        y = read(L"Y",0);
        pinned = read(L"Placed",0) == 1 && x >= -100000 && x <= 100000
                 && y >= -100000 && y <= 100000;
        zoom = std::clamp(read(L"Zoom",100),50,200);
        opacity = std::clamp(read(L"Opacity",100),40,100);
        top = read(L"Topmost",1) != 0;
        roam = read(L"Roam",1) != 0;
        if(costume>=0)costume=read(L"Costume",costume);
        if(costume>=0)usePortrait=read(L"UsePortrait",1)!=0;
    }

    bool save(const Pet& pet) const {
        if (directory.empty()) return false;
        if (!CreateDirectoryW(directory.c_str(),nullptr) && GetLastError()!=ERROR_ALREADY_EXISTS)
            return false;
        auto file = directory + L"\\settings.ini";
        auto temp = directory + L"\\settings.tmp";
        char content[256];
        int length = sprintf_s(content,
            "[Pet]\r\nPlaced=1\r\nX=%d\r\nY=%d\r\nZoom=%d\r\nOpacity=%d\r\nTopmost=%d\r\nRoam=%d\r\n",
            int(std::round(pet.x)),pet.y,zoom,opacity,int(top),int(pet.roam));
        if (length < 1) return false;
        if(costume>=0) {
            int n=sprintf_s(content+length,sizeof(content)-length,"Costume=%d\r\nUsePortrait=%d\r\n",
                            costume,int(usePortrait));
            if(n<1)return false;
            length+=n;
        }
        HANDLE h = CreateFileW(temp.c_str(),GENERIC_WRITE,0,nullptr,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);
        if (h==INVALID_HANDLE_VALUE) return false;
        DWORD written = 0;
        bool ok = WriteFile(h,content,DWORD(length),&written,nullptr) && written==DWORD(length);
        CloseHandle(h);
        // Packaged launchers can redirect LocalAppData and report different
        // volumes even for two paths in this directory.
        constexpr DWORD flags = MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH|MOVEFILE_COPY_ALLOWED;
        if (ok && MoveFileExW(temp.c_str(),file.c_str(),flags))
            return true;
        DeleteFileW(temp.c_str());
        return false;
    }
};
