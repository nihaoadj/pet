// Candidate for garden_upgrade.ps1 -Desktop. Exercise real startup and
// window rendering with a private desktop and a disposable LocalAppData.
#define GARDENER_PIXEL
#include <windows.h>
#include <shlobj.h>
#include <cassert>
#include <filesystem>
#include <thread>
#include "../src/desktop.h"

namespace {
HDESK sandbox;
std::wstring localData;
HRESULT testFolder(REFKNOWNFOLDERID id,DWORD,HANDLE,PWSTR* out){
    if(id!=FOLDERID_LocalAppData)return E_FAIL;
    size_t bytes=(localData.size()+1)*sizeof(wchar_t);
    *out=static_cast<PWSTR>(CoTaskMemAlloc(bytes));
    if(!*out)return E_OUTOFMEMORY;
    memcpy(*out,localData.c_str(),bytes);
    return S_OK;
}
BOOL testTray(DWORD,PNOTIFYICONDATAW){return TRUE;}
HANDLE testMutex(LPSECURITY_ATTRIBUTES attr,BOOL owner,LPCWSTR){
    return CreateMutexW(attr,owner,nullptr);
}
int testMessage(HWND,LPCWSTR,LPCWSTR,UINT){return IDCANCEL;}
}
#define SHGetKnownFolderPath testFolder
#define Shell_NotifyIconW testTray
#define CreateMutexW testMutex
#define MessageBoxW testMessage
#include "../src/garden/garden_main.cpp"

int wmain(int argc,wchar_t** argv){
    using namespace garden;
    namespace fs=std::filesystem;
    _set_error_mode(_OUT_TO_STDERR);
    auto base=fs::path(updates::module()).parent_path();
    assert(base.filename()==settingsFolder &&
           base.parent_path().filename().wstring().find(L"update-test-")==0);
    localData=base.parent_path();
    bool first=argc==3 && std::wstring(argv[1])==L"--garden-updated";
    assert(first || argc==1);
    std::wstring args=first?std::wstring(argv[1])+L" "+argv[2]:L"";
    auto name=L"GardenUpgrade."+std::to_wstring(GetCurrentProcessId());
    sandbox=CreateDesktopW(name.c_str(),nullptr,nullptr,0,GENERIC_ALL,nullptr);
    assert(sandbox && SetThreadDesktop(sandbox));
    DWORD owner=GetCurrentThreadId();
    std::thread observer([=]{
        assert(SetThreadDesktop(sandbox));
        bool seen=false;
        for(int i=0;i<130;++i){
            Sleep(50);
            HWND guest=FindWindowW(L"STATIC",L"Gardener.UpdateVisitor");
            if(guest && IsWindowVisible(guest))seen=true;
        }
        HWND host=FindWindowW(garden::windowClass,nullptr);
        assert(host && !FindWindowExW(nullptr,host,garden::windowClass,nullptr));
        assert(seen==first);
        assert(PostThreadMessageW(owner,exitAll,0,0));
    });
    int result=wWinMain(GetModuleHandleW(nullptr),nullptr,args.data(),SW_NORMAL);
    observer.join();
    assert(!result && updates::Files(base).get(L"Welcomed")==updates::current);
    companion::Store store;
    companion::State state;
    assert(store.open(base,state)==companion::Load::Loaded && state.xp==42);
    assert(updates::writeSmall(base/(first?L"first.ok":L"second.ok"),"ok"));
}
