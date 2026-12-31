#include "../src/garden/startup.h"
#include <cassert>
#include <cstdio>

using namespace garden::startup;

int main() {
    _set_abort_behavior(0,_WRITE_ABORT_MSG|_CALL_REPORTFAULT);
    _set_error_mode(_OUT_TO_STDERR);
    // Exercise real Windows links entirely inside the build directory.
    // Never call set() on the user's Startup folder.
    wchar_t base[MAX_PATH]{};
    DWORD n=GetFullPathNameW(L"build",MAX_PATH,base,nullptr);
    assert(n && n<MAX_PATH);
    std::wstring folder=std::wstring(base)+L"\\园丁 启动测试 "+std::to_wstring(GetCurrentProcessId());
    assert(CreateDirectoryW(folder.c_str(),nullptr));
    std::wstring program=folder+L"\\Gardener.exe";
    wchar_t self[MAX_PATH]{};
    assert(GetModuleFileNameW(nullptr,self,MAX_PATH)>0);
    assert(CopyFileW(self,program.c_str(),TRUE));

    Entry test{folder,program};
    assert(test.state()==State::Off);
    assert(test.set(false) && test.state()==State::Off);
    assert(test.set(true) && test.state()==State::On);
    assert(test.set(true) && test.state()==State::On);
    Entry moved{folder,self};
    assert(moved.state()==State::OtherPath && !moved.set(true));
    assert(test.state()==State::On);
    assert(moved.set(false) && test.state()==State::Off);
    assert(test.set(true));
    assert(DeleteFileW(test.path().c_str()));
    assert(test.state()==State::Off);

    // Old installations should still be able to inspect and disable their own link.
    {
        Apartment com;
        Microsoft::WRL::ComPtr<IShellLinkW> link;
        Microsoft::WRL::ComPtr<IPersistFile> data;
        assert(SUCCEEDED(CoCreateInstance(CLSID_ShellLink,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&link))));
        assert(SUCCEEDED(link.As(&data)) && SUCCEEDED(link->SetPath(program.c_str())));
        assert(SUCCEEDED(link->SetDescription(legacyDescription)));
        auto old=folder+L"\\"+legacyFilename;
        assert(SUCCEEDED(data->Save(old.c_str(),FALSE)));
        assert(test.state()==State::On && test.set(true));
        assert(GetFileAttributesW(test.path().c_str())==INVALID_FILE_ATTRIBUTES);
        assert(moved.state()==State::OtherPath && moved.set(false));
        assert(test.state()==State::Off);
    }

    // An unrelated file under the reserved name must survive both operations.
    auto file=test.path();
    HANDLE h=CreateFileW(file.c_str(),GENERIC_WRITE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);
    assert(h!=INVALID_HANDLE_VALUE);
    CloseHandle(h);
    assert(test.state()==State::Conflict);
    assert(!test.set(true) && !test.set(false));
    assert(DeleteFileW(file.c_str()));
    assert(DeleteFileW(program.c_str()));
    assert(RemoveDirectoryW(folder.c_str()));
    assert(test.state()==State::Unavailable && !test.set(true));
    std::puts("PASS: login link, Unicode path with spaces, moved program, external removal, conflict and missing folder");
}
