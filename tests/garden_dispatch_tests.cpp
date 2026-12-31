#include "../src/garden/dispatch.h"
#include <cassert>
#include <filesystem>
#include <cstdio>
#include "garden_profile_cleanup.h"
using namespace garden::companion;
using garden::Food;
int main(){
    _set_error_mode(_OUT_TO_STDERR);
    View clock;clock.reader=1;clock.at=10000;clock.remaining=90000;clock.focusBaseMs=35000;
    assert(clock.focusedMinutes(34999)==0 && clock.focusedMinutes(35000)==1);
    assert(clock.focusedMinutes(200000)==2);
    clock.session.paused=true;assert(clock.focusedMinutes(200000)==0);
    clock.session.paused=false;clock.session.rest=true;assert(clock.focusedMinutes(200000)==0);
    clock.session.rest=false;clock.reader=-1;assert(clock.focusedMinutes(200000)==0);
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
            join.status.x=i*100;
            assert(d.ports[i].send(join));
        }
        d.pump();
        std::vector<Notice> notices;
        auto v=d.ports[0].receive(notices);
        assert(v && v->available==7 && v->state->satiety==60);
        Event offer{Action::Feed,123,1,47,Food::Cake,7,v->ids};
        offer.status.x=150;
        d.ports[0].send(offer);d.pump();
        uint64_t id=0;
        for(int i=0;i<3;++i){
            notices.clear();auto meal=d.ports[i].receive(notices);
            assert(meal->reserved==30-10*i && meal->reserved+meal->state->satiety==90);
            assert(notices.size()==1 && notices.front().effect==Effect::Begin && notices.front().people==3);
            assert(notices.front().index==i && notices.front().leftGuests==2);
            id=notices.front().id;
            for(int b=1;b<=6;++b)d.ports[i].send({Action::Swallow,id,b});
            d.ports[i].send({Action::Swallow,id,6});
            d.pump();
            notices.clear();v=d.ports[0].receive(notices);
            assert(v->state->satiety==70+10*i && v->state->xp==(i==2?8:0));
            assert(v->reserved==20-10*i);
        }
        assert(v->state->days[0].entries[0].costumes.size()==3 && v->state->recipe==47);
        d.ports[0].send({Action::Bookmark,0,1,47});
        for(int i:{2,1,0,2})d.ports[i].send({Action::Touch,0,i});
        d.pump();
        for(int i=0;i<3;++i){
            notices.clear();d.ports[i].receive(notices);
            assert(!notices.empty() && notices.back().effect==Effect::Praise);
            assert(notices.back().value==(i==2?6:i==1?3:1));
        }
        auto copy=std::make_shared<const std::wstring>(root+L"\\export.dat");
        auto transfer=[&](Action action,Transfer expected){
            Event event{action};event.path=copy;
            assert(d.ports[2].send(event));d.pump();
            notices.clear();d.ports[2].receive(notices);
            assert(!notices.empty() && notices.back().effect==Effect::TransferDone &&
                   notices.back().value==int(expected));
        };
        transfer(Action::ExportData,Transfer::Exported);
        transfer(Action::ExportData,Transfer::Exists);
        d.ports[0].send({Action::Bookmark,0,0,47});
        d.ports[0].send({Action::Focus,0,1,25});d.pump();
        transfer(Action::ImportData,Transfer::Busy);
        notices.clear();v=d.ports[0].receive(notices);
        assert(!v->state->favorites[47]);
        d.ports[0].send({Action::Focus,v->session.id,0});
        transfer(Action::ImportData,Transfer::Imported);
        for(int i=0;i<3;++i){
            notices.clear();v=d.ports[i].receive(notices);
            assert(v->state->favorites[47] && v->state->xp==18);
            d.leave(i);DestroyWindow(windows[i]);
        }
        assert(DeleteFileW(copy->c_str()) && d.close());
    }
    {
        State s;Store store;
        assert(store.open(root,s)==Load::Loaded);
        assert(s.xp==18 && s.satiety==90 && s.favorites[47] && s.totalTouches==4);
    }
    for(auto file:{L"\\companion.dat",L"\\companion.lock"})DeleteFileW((root+file).c_str());
    removeTestHistory(root);
    assert(RemoveDirectoryW(root.c_str()));
    puts("PASS: thread message queue, 3 equal pieces, no duplicate XP, shared touch and favorites reloaded");
}
