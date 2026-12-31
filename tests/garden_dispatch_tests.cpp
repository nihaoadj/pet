#include "../src/garden/dispatch.h"
#include <cassert>
#include <filesystem>
#include <cstdio>
using namespace garden::companion;
using garden::Food;
int main(){
    _set_error_mode(_OUT_TO_STDERR);
    wchar_t temp[MAX_PATH];GetTempPathW(MAX_PATH,temp);
    std::wstring root=std::wstring(temp)+L"Garden.Dispatch."+std::to_wstring(GetCurrentProcessId())+L"-"+std::to_wstring(GetTickCount64());
    assert(CreateDirectoryW(root.c_str(),nullptr));
    MSG msg{};PeekMessageW(&msg,nullptr,0,0,PM_NOREMOVE);
    {
        Dispatch d;
        assert(d.open(root)==Load::Fresh);
        HWND windows[3];
        for(int i=0;i<3;++i){
            auto h=CreateWindowW(L"STATIC",L"",0,0,0,0,0,HWND_MESSAGE,nullptr,nullptr,nullptr);
            assert(h);windows[i]=h;
            d.ports[i].reset(GetCurrentThreadId());d.join(i,h);
            Event join{Action::Presence};join.status.awake=join.status.ready=join.status.readable=true;
            join.status.costume=i;
            assert(d.ports[i].send(join));
        }
        d.pump();
        std::vector<Notice> notices;
        auto v=d.ports[0].receive(notices);
        assert(v && v->available==7 && v->state->satiety==60);
        Event offer{Action::Feed,123,1,47,Food::Cake,7,v->ids};
        d.ports[0].send(offer);d.pump();
        uint64_t id=0;
        for(int i=0;i<3;++i){
            notices.clear();d.ports[i].receive(notices);
            assert(notices.size()==1 && notices.front().effect==Effect::Begin && notices.front().people==3);
            id=notices.front().id;
            for(int b=1;b<=6;++b)d.ports[i].send({Action::Swallow,id,b});
            d.ports[i].send({Action::Swallow,id,6});
            d.pump();
            notices.clear();v=d.ports[0].receive(notices);
            assert(v->state->satiety==70+10*i && v->state->xp==(i==2?8:0));
        }
        assert(v->state->days[0].entries[0].costumes.size()==3 && v->state->recipe==47);
        d.ports[0].send({Action::Bookmark,0,1,47});
        for(int i=0;i<4;++i)d.ports[i%3].send({Action::Touch,0,i%3});
        d.pump();
        for(int i=0;i<3;++i){d.leave(i);DestroyWindow(windows[i]);}
        d.close();
    }
    {
        State s;Store store;
        assert(store.open(root,s)==Load::Loaded);
        assert(s.xp==18 && s.satiety==90 && s.favorites[47] && s.totalTouches==4);
    }
    for(auto file:{L"\\companion.dat",L"\\companion.lock"})DeleteFileW((root+file).c_str());
    assert(RemoveDirectoryW(root.c_str()));
    puts("PASS: thread message queue, 3 equal pieces, no duplicate XP, shared touch and favorites reloaded");
}
