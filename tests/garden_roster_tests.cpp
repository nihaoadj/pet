#include "../src/garden/roster.h"
#include <cassert>
#include <cstdio>

using garden::Roster;

int main() {
    _set_abort_behavior(0,_WRITE_ABORT_MSG|_CALL_REPORTFAULT);
    _set_error_mode(_OUT_TO_STDERR);
    assert(Roster::folder(L"profiles",0)==L"profiles");
    assert(Roster::folder(L"profiles",1)==L"profiles\\Role2");
    assert(Roster::vacancy(0b0101)==1);
    assert(Roster::vacancy(0b0110)==0);
    assert(Roster::vacancy(Roster::mask)==Roster::capacity);
    std::array<RECT,Roster::capacity> slots{};
    slots[0]={-240,80,0,320};
    Area left{-1000,0,0,800};
    auto neighbor=Roster::beside(slots[0],left,240,slots);
    assert(neighbor.x>=left.left && neighbor.x+240<=slots[0].left && neighbor.y==80);
    slots[1]={neighbor.x,neighbor.y,neighbor.x+240,neighbor.y+240};
    auto third=Roster::beside(slots[0],left,240,slots);
    assert(third.x+240<=neighbor.x && third.y==80);
    auto above=Roster::beside(slots[0],{-240,-300,0,320},240,slots);
    assert(above.x==-240 && above.y+240<=80);
    auto tiny=Roster::beside(slots[0],{-150,60,0,150},240,slots);
    assert(tiny.x==-150 && tiny.y==60);

    wchar_t root[MAX_PATH]{};
    DWORD n=GetFullPathNameW(L"build",MAX_PATH,root,nullptr);
    assert(n && n<MAX_PATH);
    std::wstring path=std::wstring(root)+L"\\Roster-"+std::to_wstring(GetCurrentProcessId());
    assert(CreateDirectoryW(path.c_str(),nullptr));
    Roster first;
    first.load(path);
    assert(first.active==1);
    first.active=0b110;
    assert(first.save());
    Roster reopened;
    reopened.load(path);
    assert(reopened.active==0b110);
    for(auto bad:{L"0",L"1024",L"invalid"}) {
        assert(WritePrivateProfileStringW(L"Desktop",L"Roles",bad,first.file.c_str()));
        reopened.load(path);
        assert(reopened.active==1);
    }
    assert(DeleteFileW(first.file.c_str()));
    assert(RemoveDirectoryW(path.c_str()));
    puts("PASS: independent role directories, vacancies, negative monitors, crowded placement, saved and invalid layouts");
}
