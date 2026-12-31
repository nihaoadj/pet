#pragma once

#include <windows.h>
#include <shlobj.h>
#include <wrl/client.h>
#include <string>

namespace garden::startup {
constexpr wchar_t filename[]=L"Gardener.lnk";
constexpr wchar_t description[]=L"登录 Windows 时启动 Gardener";
// Recognize shortcuts made by earlier versions without creating a second login entry.
constexpr wchar_t legacyFilename[]=L"园丁桌宠（像素版）.lnk";
constexpr wchar_t legacyDescription[]=L"登录 Windows 时启动园丁桌宠（GardenerPixel）";
enum class State { Off, On, OtherPath, Conflict, Unavailable };

struct Apartment {
    HRESULT result=CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED);
    ~Apartment(){if(SUCCEEDED(result))CoUninitialize();}
};

// The shortcut itself is the preference. Check it only when opening the
// menu or changing the setting, never on the animation path.
struct Entry {
    std::wstring folder,program;

    static Entry current() {
        wchar_t exe[MAX_PATH]{};
        DWORD n=GetModuleFileNameW(nullptr,exe,MAX_PATH);
        if(!n || n>=MAX_PATH)return {};
        PWSTR dir=nullptr;
        if(FAILED(SHGetKnownFolderPath(FOLDERID_Startup,KF_FLAG_DEFAULT,nullptr,&dir)))return {};
        Entry entry{dir,exe};
        CoTaskMemFree(dir);
        return entry;
    }
    std::wstring path() const {return folder+L"\\"+filename;}

    State state(std::wstring* checkedPath=nullptr) const {
        if(folder.empty() || program.empty())return State::Unavailable;
        auto file=path();
        auto expected=description;
        auto attr=GetFileAttributesW(file.c_str());
        if(attr==INVALID_FILE_ATTRIBUTES){
            if(GetLastError()!=ERROR_FILE_NOT_FOUND)return State::Unavailable;
            file=folder+L"\\"+legacyFilename;
            expected=legacyDescription;
            attr=GetFileAttributesW(file.c_str());
            if(attr==INVALID_FILE_ATTRIBUTES)
                return GetLastError()==ERROR_FILE_NOT_FOUND?State::Off:State::Unavailable;
        }
        if(attr&(FILE_ATTRIBUTE_DIRECTORY|FILE_ATTRIBUTE_REPARSE_POINT))return State::Conflict;
        Apartment com;
        Microsoft::WRL::ComPtr<IShellLinkW> link;
        Microsoft::WRL::ComPtr<IPersistFile> data;
        if(FAILED(com.result) ||
           FAILED(CoCreateInstance(CLSID_ShellLink,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&link))) ||
           FAILED(link.As(&data)))return State::Unavailable;
        wchar_t note[MAX_PATH]{},target[MAX_PATH]{};
        // Never resolve or execute the target when inspecting an existing link.
        if(FAILED(data->Load(file.c_str(),STGM_READ)) ||
           FAILED(link->GetDescription(note,MAX_PATH)) || wcscmp(note,expected)!=0)
            return State::Conflict;
        if(checkedPath)*checkedPath=file;
        if(link->GetPath(target,MAX_PATH,nullptr,SLGP_RAWPATH)!=S_OK ||
           CompareStringOrdinal(target,-1,program.c_str(),-1,TRUE)!=CSTR_EQUAL)
            return State::OtherPath;
        return State::On;
    }

    bool set(bool enabled) const {
        auto file=path();
        State before=state(&file);
        if(before==State::Conflict || before==State::Unavailable)return false;
        if(!enabled)return before==State::Off || DeleteFileW(file.c_str())!=FALSE;
        if(before!=State::Off)return before==State::On;

        Apartment com;
        Microsoft::WRL::ComPtr<IShellLinkW> link;
        Microsoft::WRL::ComPtr<IPersistFile> data;
        if(FAILED(com.result) ||
           FAILED(CoCreateInstance(CLSID_ShellLink,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&link))) ||
           FAILED(link->SetPath(program.c_str())) ||
           FAILED(link->SetWorkingDirectory(program.substr(0,program.find_last_of(L'\\')+1).c_str())) ||
           FAILED(link->SetDescription(description)) || FAILED(link.As(&data)))return false;
        // Publish a complete link without replacing another file of the same name.
        wchar_t temp[MAX_PATH]{};
        if(!GetTempFileNameW(folder.c_str(),L"gdp",0,temp))return false;
        if(FAILED(data->Save(temp,FALSE)) || !MoveFileW(temp,file.c_str())) {
            DeleteFileW(temp);
            return false;
        }
        return true;
    }
};
}
