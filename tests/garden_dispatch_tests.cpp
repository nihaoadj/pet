#include "../src/garden/dispatch.h"
#include <cassert>
#include <filesystem>
#include <cstdio>
#include "garden_profile_cleanup.h"
using namespace garden::companion;
using garden::Food;
using garden::play::Mode;
namespace {
void play(Dispatch& d,const View& view){
    auto read=[&](int slot,Effect expected){
        std::vector<Notice> notes;
        d.ports[slot].receive(notes);
        assert(notes.size()==1 && notes[0].effect==expected);
        return notes[0];
    };
    auto send=[&](int i,Action action,int value,uint64_t id=0){
        Event e{action,id,value};
        e.status=view.people[i];e.ids=view.ids;
        assert(d.ports[i].send(e));
    };
    assert(!view.playBusy && view.partner(2)==1);
    send(2,Action::Play,int(Mode::Flower));send(0,Action::Play,int(Mode::Ball));d.pump();
    auto event=read(2,Effect::Invite).encounter;
    assert(event.first==2 && event.second==1 && read(1,Effect::Invite).id==event.id);
    assert(read(0,Effect::PlayRefused).value==2);
    assert(d.updateBusy() && d.ports[0].view->playBusy && d.ports[0].view->available==1);
    send(2,Action::Feed,0,53);
    Event group{Action::Feed,54,1,0,Food::MilkTea,7,view.ids};
    d.ports[0].send(group);d.pump();
    assert(read(2,Effect::Refuse).id==53 && read(0,Effect::Refuse).id==54);
    send(0,Action::Feed,0,55);d.pump();
    auto meal=read(0,Effect::Begin);send(0,Action::Cancel,0,meal.id);d.pump();
    for(int i=0;i<3;++i)read(i,Effect::Stop);
    auto reply=[&](int i,Reply result){send(i,Action::Response,int(result),event.id);};
    reply(1,Reply::Ready);reply(2,Reply::Ready);d.pump();
    auto a=read(1,Effect::Perform),b=read(2,Effect::Perform);
    assert(a.encounter.startMs && a.encounter.startMs==b.encounter.startMs);
    reply(1,Reply::Grip);reply(2,Reply::Grip);d.pump();
    a=read(1,Effect::Handoff);b=read(2,Effect::Handoff);
    assert(a.encounter.handoffMs && a.encounter.handoffMs==b.encounter.handoffMs);
    reply(1,Reply::Grip);d.pump();reply(1,Reply::Done);reply(2,Reply::Done);d.pump();
    read(1,Effect::End);read(2,Effect::End);
    assert(!d.updateBusy() && !d.ports[0].view->playBusy);
    auto& e=d.ports[0].view->state->days.front().entries.front();
    assert(e.kind==Kind::Theatre && e.detail==1 && e.costumes==std::vector<int>({2,1}));
    send(1,Action::Focus,1);send(0,Action::Play,int(Mode::Hands));d.pump();
    assert(read(0,Effect::PlayRefused).value==1);
    send(1,Action::Focus,0,d.ports[1].view->session.id);d.pump();
}
}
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
        d.ports[1].reset(GetCurrentThreadId());d.join(1,nullptr);
        Event leo{Action::Presence};leo.status.costume=int(garden::Costume::Leo);
        // Even a stale report with all of Emma's capabilities must be inert.
        leo.status.awake=leo.status.ready=leo.status.readable=leo.status.free=leo.status.roam=true;
        assert(d.ports[1].send(leo));d.pump();
        auto v=d.ports[1].view;
        assert(v && v->ids[1] && v->people[1].costume==8 && !v->people[1].awake &&
               !v->people[1].readable && !v->people[1].free && !v->available && !d.canNotify(1));
        d.ports[1].send({Action::Touch,0,1});
        d.ports[1].send({Action::Focus,0,1});
        d.ports[1].send({Action::Feed,100,0,0,Food::Milk});
        d.ports[1].send({Action::Play,0,int(Mode::Hug)});
        d.pump();v=d.ports[1].view;
        assert(v->state->days.empty() && !v->state->xp && !v->state->totalTouches &&
               !v->state->firstDay && !v->remaining && !v->reserved);
        d.leave(1);assert(d.close());
        assert(!std::filesystem::exists(root+L"\\companion.dat"));
    }
    {
        Dispatch d;
        assert(d.open(root)==Load::Fresh);
        d.ports[3].reset(GetCurrentThreadId());d.join(3,nullptr);
        Event leo{Action::Presence};leo.status.costume=int(garden::Costume::Leo);
        leo.status.hugReady=true;leo.status.monitor=1;leo.status.size=210;
        assert(d.ports[3].send(leo));d.pump();
        HWND windows[3];
        for(int i=0;i<3;++i){
            auto h=CreateWindowW(L"STATIC",L"",0,0,0,0,0,HWND_MESSAGE,nullptr,nullptr,nullptr);
            assert(h);windows[i]=h;
            d.ports[i].reset(GetCurrentThreadId());d.join(i,h);
            Event join{Action::Presence};join.status.awake=join.status.ready=join.status.readable=true;
            join.status.free=true;join.status.monitor=1;join.status.size=168;
            join.status.hugReady=true;
            join.status.costume=i;
            join.status.x=i*100;
            assert(d.ports[i].send(join));
        }
        d.pump();
        std::vector<Notice> notices;
        auto v=d.ports[0].receive(notices);
        assert(v && v->available==7 && v->state->satiety==60 && v->state->firstDay);
        assert(v->familyPartner(3)==0 && v->familyPartner(0)==3);
        // Slot 3 no longer has a window. Its undeliverable invitation must
        // release Emma immediately, without waiting for an actor watchdog.
        Event hug{Action::Play,0,int(Mode::Hug)};
        hug.ids=v->ids;hug.status=v->people[3];
        assert(d.ports[3].send(hug));d.pump();
        notices.clear();v=d.ports[0].receive(notices);
        assert(notices.size()==2 && notices[0].effect==Effect::Invite && notices[1].effect==Effect::End &&
               notices[0].id==notices[1].id && notices[1].encounter.mode==Mode::Hug &&
               !v->playBusy && !d.updateBusy() && v->state->days.empty() && v->available==7);
        d.ports[3].send({Action::Touch,0,0});
        Event offer{Action::Feed,123,1,47,Food::Cake,15,v->ids};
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
        }
        play(d,*v);
        for(int i=0;i<3;++i){
            d.leave(i);DestroyWindow(windows[i]);
        }
        assert(!d.ports[3].view->available && !d.ports[3].view->remaining);
        d.leave(3);
        assert(DeleteFileW(copy->c_str()) && d.close());
    }
    {
        State s;Store store;
        assert(store.open(root,s)==Load::Loaded);
        assert(s.xp==18 && s.satiety==90 && s.favorites[47] && s.totalTouches==4);
        auto now=clockPoint();s.firstDay=now.day-103;s.lastGiftDay=now.day;
        assert(store.save(s));
    }
    for(bool performed:{false,true}){
        Dispatch d;assert(d.open(root)==Load::Loaded);
        HWND windows[2];
        Event seat{Action::Presence};seat.status.awake=seat.status.free=seat.status.ready=seat.status.readable=true;
        seat.status.size=168;seat.status.monitor=1;
        for(int i=0;i<2;++i){
            windows[i]=CreateWindowW(L"STATIC",L"",0,0,0,0,0,HWND_MESSAGE,nullptr,nullptr,nullptr);
            assert(windows[i]);d.ports[i].reset(GetCurrentThreadId());d.join(i,windows[i]);
            d.ports[i].send(seat);
        }
        d.pump();
        std::vector<Notice> notes;auto v=d.ports[0].receive(notes);
        assert(notes.size()==1 && notes[0].encounter.milestone==3);
        Event report{Action::Response,notes[0].id,int(Reply::Ready)};
        report.status=seat.status;report.ids=v->ids;d.ports[0].send(report);
        if(performed)d.pump();
        d.ports[1].send({Action::Focus,0,1});d.pump();
        d.ports[1].send({Action::Focus,d.ports[1].view->session.id,0});
        if(!performed){
            d.pump();assert(!d.updateBusy() && !d.ports[1].view->state->milestone);
            d.leave(0);d.leave(1);for(auto h:windows)DestroyWindow(h);
            assert(d.close());continue;
        }
        Event import{Action::ImportData};
        import.path=std::make_shared<const std::wstring>(root+L"\\companion.dat");
        d.ports[1].send(import);d.pump();
        notes.clear();d.ports[1].receive(notes);
        assert(notes.size()==1 && notes[0].effect==Effect::TransferDone && notes[0].value==int(Transfer::Busy));
        assert(d.updateBusy());
        report.value=int(Reply::Shown);
        d.ports[0].send(report);d.leave(0);
        assert(!d.updateBusy() && d.ports[1].view->state->milestone==3);
        d.leave(1);for(auto h:windows)DestroyWindow(h);
        assert(d.close());
    }
    {
        State s;Store store;
        assert(store.open(root,s)==Load::Loaded && s.milestone==3);
        assert(s.days.front().entries.front().kind==Kind::Milestone);
    }
    for(auto file:{L"\\companion.dat",L"\\companion.lock"})DeleteFileW((root+file).c_str());
    removeTestHistory(root);
    assert(RemoveDirectoryW(root.c_str()));
    puts("PASS: ordered requests, meals, shared rewards, theatre handoff, late milestone receipt and reload");
}
