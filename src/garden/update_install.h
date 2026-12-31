#pragma once
#include "update_package.h"
#include "companion_store.h"

namespace garden::updates {
inline Path module(HANDLE process=nullptr){
    wchar_t path[MAX_PATH];DWORD n=MAX_PATH;
    if(process){if(!QueryFullProcessImageNameW(process,0,path,&n))return {};}
    else n=GetModuleFileNameW(nullptr,path,MAX_PATH);
    return n && n<MAX_PATH?Path(path,n):Path();
}
inline HANDLE start(const Path& exe,const Path& option=L"",HANDLE argument=nullptr){
    Path command=L"\""+exe+L"\"";
    if(argument)command+=L" "+option+L" "+std::to_wstring(UINT_PTR(argument));
    STARTUPINFOW si{};si.cb=sizeof si;
    PROCESS_INFORMATION pi{};
    if(!CreateProcessW(exe.c_str(),command.data(),nullptr,nullptr,argument!=nullptr,
        CREATE_DEFAULT_ERROR_MODE,nullptr,nullptr,&si,&pi))return nullptr;
    CloseHandle(pi.hThread);
    return pi.hProcess;
}
inline HANDLE argument(const wchar_t* args,const wchar_t* prefix){
    if(wcsncmp(args,prefix,wcslen(prefix)))return nullptr;
    wchar_t* end=nullptr;
    auto value=_wcstoui64(args+wcslen(prefix),&end,10);
    DWORD flags=0;
    auto h=reinterpret_cast<HANDLE>(UINT_PTR(value));
    return value && !*end && GetHandleInformation(h,&flags) && (flags&HANDLE_FLAG_INHERIT)?h:nullptr;
}
inline bool launchHelper(const Files& f){
    Release r;
    if(!f.staged(r))return false;
    auto self=module();
    if(self.empty() || !_wcsicmp(self.c_str(),f.helper.c_str()))return false;
    // The helper is a short-lived copy of this trusted executable. Its only
    // input is a handle to this process, never an arbitrary destination path.
    Handle parent(OpenProcess(SYNCHRONIZE|PROCESS_QUERY_LIMITED_INFORMATION,TRUE,GetCurrentProcessId()));
    if(!parent)return false;
    Path gate=L"Local\\GardenerPixel.Apply."+std::to_wstring(GetCurrentProcessId());
    Handle listening(CreateEventW(nullptr,TRUE,FALSE,gate.c_str()));
    if(!listening)return false;
    DeleteFileW(f.helper.c_str());
    if(!CopyFileW(self.c_str(),f.helper.c_str(),TRUE))return false;
    Handle child(start(f.helper,L"--apply-garden",parent.h));
    if(!child)return false;
    HANDLE pair[]{listening.h,child.h};
    return WaitForMultipleObjects(2,pair,FALSE,6000)==WAIT_OBJECT_0;
}
inline bool restoreFile(const Path& backup,const Path& path){
    auto stage=path+L".restoring";
    DeleteFileW(stage.c_str());
    return CopyFileW(backup.c_str(),stage.c_str(),TRUE) && commit(stage,path);
}
inline int apply(const Files& f,HANDLE parent){
    Handle process(parent);
    auto exe=module(parent);
    Path gate=L"Local\\GardenerPixel.Apply."+std::to_wstring(GetProcessId(parent));
    Handle listening(OpenEventW(EVENT_MODIFY_STATE,FALSE,gate.c_str()));
    if(exe.empty() || _wcsicmp(module().c_str(),f.helper.c_str()) || !listening || !SetEvent(listening.h) ||
       WaitForSingleObject(parent,30000)!=WAIT_OBJECT_0)return 1;
    auto previous=f.dir+L"previous.exe",oldData=f.dir+L"previous.dat";
    auto data=f.root+L"\\companion.dat",stage=exe+L".garden-new";
    auto resume=[&](){
        f.put(L"Failed",1);DeleteFileW(f.manifest.c_str());
        Handle old(start(exe));return 1;
    };
    auto identity=hashFile(f.helper);
    if(identity.empty() || hashFile(exe)!=identity)return 1;
    Release r;
    if(!f.staged(r))return resume();
    // Protect the exact pre-migration save before launching a newer reader.
    companion::State check;
    if(GetFileAttributesW((f.root+L"\\emergency.dat").c_str())!=INVALID_FILE_ATTRIBUTES ||
       companion::Store::read(data,check)!=companion::Load::Loaded ||
       !restoreFile(data,oldData) || !restoreFile(exe,previous))return resume();
    if(!CopyFileW(f.image.c_str(),stage.c_str(),TRUE))return resume();
    if(hashFile(stage,r.size)!=r.sha || !ReplaceFileW(exe.c_str(),stage.c_str(),nullptr,0,nullptr,nullptr)){
        DeleteFileW(stage.c_str());
        if(GetFileAttributesW(exe.c_str())==INVALID_FILE_ATTRIBUTES)restoreFile(previous,exe);
        return resume();
    }
    SECURITY_ATTRIBUTES sa{sizeof sa,nullptr,TRUE};
    Handle ready(CreateEventW(&sa,TRUE,FALSE,nullptr));
    Handle child(ready?start(exe,L"--garden-updated",ready.h):nullptr);
    if(child){
        HANDLE signals[]{ready.h,child.h};
        DWORD state=WaitForMultipleObjects(2,signals,FALSE,90000);
        if(state==WAIT_OBJECT_0){
            for(auto& path:{previous,oldData,f.image,f.manifest})DeleteFileW(path.c_str());
            f.put(L"Failed",0);
            return 0;
        }
        // A slow/hung process might still own the database. Never overwrite
        // it or terminate a live pet. Retain both backups for manual repair.
        if(state!=WAIT_OBJECT_0+1){f.put(L"Failed",1);return 2;}
    }
    if(!restoreFile(previous,exe) || !restoreFile(oldData,data)){
        MessageBoxW(nullptr,L"自动恢复未完成。旧程序和存档保留在 %LOCALAPPDATA%\\EmmaWoodsPixel\\updates。",
                    L"园丁更新",MB_ICONWARNING);
        return 2;
    }
    return resume();
}
}
