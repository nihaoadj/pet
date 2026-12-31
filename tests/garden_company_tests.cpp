#include "../src/garden/company.h"
#include <cassert>
#include <cstdio>
using namespace garden;
using namespace companion;
namespace {
ClockPoint t{10000,1900000000,22000,13};
Presence available(){
    Presence p;
    p.awake=p.ready=p.free=p.roam=p.readable=true;p.monitor=1;p.size=168;
    return p;
}
void hunger(){
    Company c;
    c.start(t,1,true);c.state.satiety=29;c.state.social=false;
    auto p=available();
    c.join(0,11,p);c.join(1,12,p);
    assert(c.hungerSpeaker()<0);
    auto now=t;now.ms+=60000;c.step(now);
    c.state.care=false;assert(c.hungerSpeaker()<0);
    c.state.care=true;
    p.working=true;c.update(0,p);assert(c.hungerSpeaker()<0);
    p.working=false;c.update(0,p);
    c.focus(0,true);assert(c.hungerSpeaker()<0);c.focus(0,false);
    auto order=c.meals.begin(c.state,Food::MilkTea,0,1,{{11,0}});
    assert(order.id && c.hungerSpeaker()<0);
    c.meals.cancel(order.id);
    p.free=false;c.update(0,p);
    assert(c.hungerSpeaker()==1 && c.hungerSpeaker()<0);
    c.state.satiety=9;assert(c.hungerSpeaker()<0);
    now.ms+=2700000;c.step(now);
    assert(c.hungerSpeaker()==1 && c.hungerSpeaker()<0);
    c.state.satiety=30;assert(c.hungerSpeaker()<0);
    now.ms+=2700000;c.step(now);
    // The scheduled 90-minute care event takes priority over a reminder.
    assert(c.show.id && c.hungerSpeaker()<0);
    c.abort();
    assert(c.hungerSpeaker()==1 && c.hungerSpeaker()<0);
}
void sharedClock(){
    Company c;
    c.start(t,1,true);
    auto p=available();
    c.join(0,11,p); c.join(1,12,p);
    c.step(t);
    auto begin=t;
    begin.ms+=3600000; begin.utc+=3600;
    c.step(begin);
    assert(c.state.satiety==36);
    c.update(0,{});c.update(1,{});
    begin.ms+=3600000;
    c.step(begin);
    assert(c.state.satiety==36);
    c.update(0,p);c.update(1,p);
    c.focus(0,true);c.focus(1,true);
    assert(c.reader==0);
    begin.ms+=600000;
    c.step(begin);
    c.update(0,{});
    assert(c.reader==1);
    c.update(1,{});
    begin.ms+=1000000;c.step(begin);
    assert(c.remaining==900000 && c.state.xp==0);
    assert(c.state.totalFocusMs==600000);
    c.update(1,p);
    begin.ms+=900000;c.step(begin);
    assert(!c.remaining && c.state.xp==18 && c.state.days.size()==1);
    assert(c.state.totalFocusMs==1500000);
    c.focus(1,true);
    begin.ms+=45250;c.step(begin);c.step(begin);c.focus(0,false);
    begin.ms+=1600000;c.step(begin);
    assert(c.state.xp==18 && c.state.totalFocusMs==1545250 && c.state.totalFocus==1);
}
void studySession(){
    Company c;
    auto now=t;
    auto p=available();
    c.start(now,342,true);
    for(int i=0;i<8;++i)c.join(i,i+1,p);
    c.focus(3,true,0);assert(!c.remaining);
    c.focus(3,true,181);assert(!c.remaining);
    c.focus(3,true,1);
    int count[study::lessons]{};
    for(auto j:c.session.jobs)++count[j];
    for(int load:count)assert(load==1||load==2);
    c.switchLesson(4,study::Drawing);
    c.switchLesson(5,study::Drawing);
    assert(c.session.jobs[4]==study::Drawing && c.session.jobs[5]==study::Drawing);
    c.extend();assert(c.remaining==360000 && c.session.minutes==6);
    c.session.paused=true;c.leave(3);
    now.ms+=400000;c.step(now);
    assert(c.remaining==360000 && c.reader!=3);
    assert(c.state.totalFocusMs==0);
    c.session.paused=false;
    now.ms+=360999;c.step(now);
    assert(c.state.totalFocusMs==360000);
    assert(!c.remaining && c.state.totalFocus==1 && c.state.xp==4 && c.state.focusCarry==8);
    assert(c.state.days.front().entries.front().detail==6);
    c.focus(2,true,5,true);now.ms+=300000;c.step(now);
    assert(c.state.totalFocusMs==360000);
    assert(c.state.totalFocus==1 && c.state.xp==4 && c.state.lastMinutes==1);
    c.focus(0,true,180);
    int seen=0,prior=-1,last=-1000;
    for(int sec=1;sec<=10800;++sec){
        now.ms+=1000;c.step(now);
        int i=c.session.slacker;
        if(i>=0 && prior<0){
            assert(sec>=300 && sec-last>=480 && c.people[i].readable);
            assert(c.session.mode(i)>=study::Phone && c.session.mode(i)<study::None);
            last=sec;
            if(++seen%2==0)c.backToWork(true);
        }
        prior=c.session.slacker;
    }
    assert(seen>3 && c.state.totalFocus==2);
    c.state.allowSlacking=false;c.focus(0,true,25);
    for(int j=0;j<25;++j){now.ms+=60000;c.step(now);assert(c.session.slacker<0);}
}
void gifts(){
    Company c;
    c.state.lastSeenUtc=t.utc-86400;
    c.state.favorites.set(47);
    c.state.satiety=100;
    c.start(t,0,false);
    for(int i=0;i<8;i++)c.join(i,10+i,available());
    auto now=t;now.ms+=5000;
    c.step(now);
    assert(c.show.type==Act::Cake && c.show.recipe==47 && c.show.second<0);
    int i=c.show.first;
    auto id=c.show.id;
    c.respond(i,id,Reply::Ready);
    c.respond(i,id,Reply::Shown);
    c.respond(i,id,Reply::Taken);
    c.respond(i,id,Reply::Taken);
    assert(c.state.days.size()==1 && c.state.days[0].entries.size()==1);
    assert(c.state.days[0].entries[0].kind==Kind::ReunionGift);
    assert(c.state.satiety==100 && c.state.xp==0 && c.state.recipe==0);
    Company again;
    again.state=c.state;
    again.start(now,0,false);
    again.join(0,110,available());
    now.ms+=5000;again.step(now);
    assert(again.show.type!=Act::Cake);
    Company quiet;
    quiet.state.care=false;
    quiet.start(t,0,false);quiet.join(0,11,available());quiet.step(now);
    assert(!quiet.show.id);
}
void careBoundaries(){
    Company c;
    c.start(t,0,false);
    auto p=available();
    p.working=true;c.join(0,11,p);c.step(t);assert(!c.show.id);
    p.working=false;c.update(0,p);c.focus(0,true);
    c.step(t);assert(!c.show.id);
    c.focus(0,false);c.step(t);
    auto id=c.show.id;assert(c.show.type==Act::Cake);
    c.respond(0,id,Reply::Ready);c.respond(0,id,Reply::Shown);
    c.respond(0,id,Reply::Abort);c.respond(0,id,Reply::Taken);
    assert(c.state.days.empty() && c.state.careCount==1 && c.state.lastGiftUtc==t.utc);
    for(int days:{0,1,2,3}){
        Company back;back.state=c.state;
        auto now=t;now.day+=days;now.utc+=days*86400;
        back.start(now,0,false);back.join(0,12,p);back.step(now);
        assert((back.show.type==Act::Cake)==(days==3));
    }
    Company late;late.start(t,0,false);
    auto now=t;now.ms+=120001;now.utc+=120;
    late.join(0,13,p);late.step(now);assert(!late.show.id);
    now.hour=23;now.ms+=5400000;now.utc+=5400;
    late.step(now);assert(late.show.type==Act::Night);
    id=late.show.id;
    late.respond(0,id,Reply::Ready);late.respond(0,id,Reply::Shown);
    late.respond(0,id,Reply::Done);
    assert(late.state.days.front().entries.front().kind==Kind::Care);
}
void neighbors(){
    Company c;
    c.state.care=false;
    c.start(t,2,true);
    c.join(0,101,available());c.join(1,102,available());
    auto now=t;now.ms+=1210000;now.utc+=1210;c.step(now);
    assert(c.show.second==1);
    auto id=c.show.id;
    c.respond(0,id,Reply::Ready);c.respond(1,id,Reply::Ready);
    c.respond(0,id,Reply::Done);
    c.leave(1);c.join(1,103,available());c.respond(1,id,Reply::Done);
    assert(c.state.days.empty());
    now.ms+=1300000;now.utc+=1300;c.step(now);
    id=c.show.id;assert(id);
    c.respond(0,id,Reply::Ready);c.respond(1,id,Reply::Ready);
    c.respond(1,id,Reply::Done);c.respond(0,id,Reply::Done);c.respond(1,id,Reply::Done);
    assert(c.state.days.size()==1 && c.state.days[0].entries.front().count==1);
    assert(c.state.xp==0);
}
}
int main(){
    studySession();sharedClock();hunger();gifts();careBoundaries();neighbors();
    puts("PASS: shared active time, focus handoff/pause, one gift, two-party completion, stale replies");
}
