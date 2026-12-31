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
void sharedClock(){
    Company c;
    c.start(t,1,true);
    auto p=available();
    c.join(0,11,p); c.join(1,12,p);
    c.step(t);
    auto begin=t;
    begin.ms+=3600000; begin.utc+=3600;
    c.step(begin);
    assert(c.state.satiety==52);
    c.update(0,{});c.update(1,{});
    begin.ms+=3600000;
    c.step(begin);
    assert(c.state.satiety==52);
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
    c.update(1,p);
    begin.ms+=900000;c.step(begin);
    assert(!c.remaining && c.state.xp==18 && c.state.days.size()==1);
    c.focus(1,true);c.focus(0,false);
    begin.ms+=1600000;c.step(begin);
    assert(c.state.xp==18);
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
    sharedClock();gifts();neighbors();
    puts("PASS: shared active time, focus handoff/pause, one gift, two-party completion, stale replies");
}
