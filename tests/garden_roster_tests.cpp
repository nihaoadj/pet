#include "../src/garden/roster.h"
#include "../src/garden/animation.h"
#include <cassert>
#include <cstdio>

using garden::Roster;

int main() {
    using namespace garden;
    _set_abort_behavior(0,_WRITE_ABORT_MSG|_CALL_REPORTFAULT);
    _set_error_mode(_OUT_TO_STDERR);
    assert(Roster::folder(L"profiles",0)==L"profiles");
    assert(Roster::folder(L"profiles",1)==L"profiles\\Role2");
    assert(Roster::vacancy(0b0101)==1);
    assert(Roster::vacancy(0b0110)==0);
    assert(Roster::vacancy(Roster::mask)==Roster::capacity);
    static_assert(int(Costume::Leo)==8 && characterFrom(8)==Costume::Leo &&
                  costumeFrom(8)==Costume::Idol && characterFrom(6)==Costume::Idol &&
                  characterFrom(9)==Costume::Idol && characterCount==8 && costumeCount==7);
    assert(roleSize(8,100,96)==210 && roleSize(8,75,96)==158 && roleSize(8,100,144)==315);
    assert(roleSize(0,100,96)==168 && roleSize(7,150,144)==378);
    {
        Garden actor(42,1);actor.useLeo();
        Area field{0,0,1280,800};
        actor.pet.x=400;actor.pet.y=590;
        bool nod=false,walk=false;
        for(int i=0;i<1500;++i){
            actor.tick(.1,field,210,0,0);
            assert(actor.scene==Scene::Idle || actor.scene==Scene::Nod || actor.scene==Scene::Walk);
            if(i<200)assert(actor.scene==Scene::Idle);
            nod|=actor.scene==Scene::Nod;walk|=actor.scene==Scene::Walk;
        }
        assert(nod && walk);
        actor.pet.roam=false;actor.play(Scene::Idle);
        for(int i=0;i<500;++i)actor.tick(.1,field,210,0,0);
        assert(actor.scene==Scene::Idle && actor.pet.pose.age>49);
    }
    std::array<RECT,Roster::capacity> slots{};
    slots[0]={-240,80,0,320};
    Area left{-1000,0,0,800};
    auto neighbor=Roster::beside(slots[0],left,240,slots);
    auto leo=Roster::beside(slots[0],left,300,slots);
    assert(leo.x+300<=slots[0].left && leo.y+300==slots[0].bottom);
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
