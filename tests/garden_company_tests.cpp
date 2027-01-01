#include "../src/garden/company.h"
#include <cassert>
#include <cstdio>
using namespace garden;
using namespace companion;
namespace {
using play::Mode;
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
void independentLeo(){
    Company c;
    c.start(t,1,true);
    auto leo=available();
    leo.costume=int(Costume::Leo);
    c.join(0,11,leo);
    c.focus(0,true);
    auto now=t;now.ms+=7200000;c.step(now);
    assert(!c.hasGardener() && !c.active() && !c.remaining && !c.show.id);
    assert(c.state.satiety==60 && c.state.days.empty() && !c.state.xp);
    c.state.care=false;
    c.join(1,12,available());
    assert(c.hasGardener() && c.active());
    assert(c.request(1,Mode::Portrait,c.instance,available())==3);
    c.focus(1,true);
    assert(c.reader==1 && c.session.jobs[0]==study::None);
    c.leave(1);
    now.ms+=7200000;c.step(now);
    assert(c.reader<0 && !c.hasGardener() && c.state.satiety==60 && !c.state.totalFocusMs);
}
void familyHug(){
    Company c;
    c.start(t,1,true);c.state.care=false;
    auto emma=available();
    emma.hugReady=true;emma.x=970;
    auto leo=emma;
    leo.costume=int(Costume::Leo);leo.x=30;leo.size=210;
    c.join(0,11,leo);
    assert(!c.active() && c.request(0,Mode::Hug,c.instance,leo)==4);
    c.join(1,12,emma);
    auto other=emma;
    other.x=100;other.monitor=2;
    c.join(2,13,other);
    other.monitor=1;other.hugReady=false;
    c.join(3,14,other);
    auto ids=c.instance;
    ids[1]=22;
    assert(c.request(0,Mode::Hug,ids,leo)==4);
    ids[0]=23;
    assert(c.request(0,Mode::Hug,ids,leo)==2);
    c.focus(1,true);
    assert(c.request(0,Mode::Hug,c.instance,leo)==1);
    c.focus(1,false);
    c.dirty=false;
    for(auto outfit:costumes){
        emma.costume=int(outfit);c.update(1,emma);
        assert(!nearby(leo,emma) && !c.request(0,Mode::Hug,c.instance,leo));
        auto id=c.show.id;
        assert(id && c.show.manual && c.show.first==1 && c.show.second==0);
        assert(c.request(1,Mode::Hug,c.instance,emma)==2);
        c.respond(0,id,Reply::Ready,c.instance,c.people[0]);
        c.respond(1,id,Reply::Ready,c.instance,emma);
        assert(c.show.started && c.show.actors[0].costume==int(outfit));
        c.respond(0,id,Reply::Shown,c.instance);
        assert(!c.show.handoffMs);
        c.respond(1,id,Reply::Shown,c.instance);
        assert(c.show.handoffMs && !c.show.done);
        c.respond(0,id,Reply::Done,c.instance);
        assert(c.show.id==id);
        c.respond(1,id,Reply::Done,c.instance);
        assert(!c.show.id && !c.dirty && c.state.days.empty() && !c.state.lastSocialUtc &&
               !c.state.xp && !c.state.totalTouches && !c.state.totalFocusMs && !c.state.totalMeals);
    }
    other.hugReady=true;c.update(3,other);
    assert(!c.request(0,Mode::Hug,c.instance,leo) && c.show.first==3);
    auto id=c.show.id;
    c.respond(0,id,Reply::Ready,c.instance,leo);
    other.monitor=2;c.respond(3,id,Reply::Ready,c.instance,other);
    assert(!c.show.id);
    auto close=leo;close.x=emma.x-80;
    c.join(4,15,close);
    assert(!c.request(1,Mode::Hug,c.instance,emma) && c.show.first==1 && c.show.second==4);
    id=c.show.id;
    c.leave(4);c.join(4,16,close);
    c.respond(4,id,Reply::Done,c.instance);
    assert(!c.show.id && c.state.days.empty() && !c.state.xp);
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
void anniversaries(){
    Company c;
    auto now=t;
    now.day=20818; // 2026-12-31
    c.state.firstDay=now.day-5;
    c.start(now,98,false);
    c.join(0,101,available());
    c.step(now);assert(!c.show.id);
    ++now.day;now.utc+=86400;
    c.step(now);assert(c.show.id);
    assert(c.show.mode==Mode::Gift && c.show.milestone==1 && !c.show.fromBook);
    auto id=c.show.id;
    c.respond(0,id,Reply::Shown,c.instance);assert(!c.state.milestone);
    c.respond(0,id,Reply::Ready,c.instance,available());
    c.respond(0,id,Reply::Done,c.instance);
    assert(!c.state.milestone && c.state.days.empty());
    c.respond(0,id,Reply::Shown,c.instance);
    c.respond(0,id,Reply::Shown,c.instance);
    c.respond(0,id,Reply::Done,c.instance);
    assert(!c.show.id && c.state.milestone==1 && c.state.careCount==1 && !c.state.lastGiftUtc);
    const auto& e=c.state.days.front().entries.front();
    assert(e.kind==Kind::Milestone && e.detail==0 && !e.recipe && e.count==1);
    assert(!c.state.xp && c.state.satiety==60 && !c.state.totalMeals && !c.state.totalTouches);
    for(int days:{29,30,99,100,104,364,365}){
        Company back;
        back.state=c.state;
        back.state.firstDay=now.day-days+1;
        back.state.favorites.set(87);
        back.state.lastCareUtc=now.utc-5400;
        back.start(now,98,false);
        for(int i=0;i<8;++i)back.join(i,20+i,available());
        back.step(now);
        if(days==29){assert(!back.show.id);continue;}
        int rank=days>=365?4:days>=100?3:2;
        assert(back.show.milestone==rank && back.show.first==0 && back.show.second<0);
        if(rank==3)assert(back.show.fromBook && back.show.recipe==87);
        id=back.show.id;
        back.respond(0,id,Reply::Ready,back.instance,available());
        back.respond(0,id,Reply::Shown,back.instance);
        back.focus(1,true);assert(!back.pendingGift());
        back.respond(0,id,Reply::Abort,back.instance);
        assert(back.state.milestone==rank && back.state.careCount==2);
        assert(back.state.days.front().entries.front().detail==rank-1);
        Company reload;
        reload.state=back.state;
        auto later=now;later.utc+=86400;later.day++;
        reload.start(later,98,false);reload.join(0,11,available());reload.step(later);
        if(days==99 || days==364)assert(reload.show.milestone==rank+1);
        else {
            assert(!reload.show.id);
            reload.afterImport();reload.step(now);assert(!reload.show.id);
        }
    }
}
void delivery(){
    Company c;
    auto now=t;
    c.state.firstDay=t.day-103;c.state.careDay=t.day;c.state.careCount=2;
    c.start(now,98,false);
    c.join(0,21,available());c.join(1,22,available());
    c.step(now);assert(!c.show.id);
    c.state.careCount=1;c.state.lastCareUtc=now.utc-5399;
    c.step(now);assert(!c.show.id);
    ++now.utc;c.toggle(true);c.step(now);assert(!c.show.id);
    c.toggle(true);c.focus(1,true);c.session.paused=true;c.step(now);assert(!c.show.id);
    c.focus(1,false);c.step(now);
    auto id=c.show.id;assert(id && !c.show.fromBook);
    c.respond(0,id,Reply::Ready,c.instance,available());
    c.focus(1,true);c.focus(1,false);
    now.ms+=16000;c.step(now);
    assert(!c.show.id && c.pendingGift());
    c.respond(1,id,Reply::Shown,c.instance);
    assert(!c.state.milestone && c.pendingGift());
    c.respond(0,id+1,Reply::Shown,c.instance);
    assert(!c.state.milestone && c.pendingGift());
    auto stale=c.instance;stale[0]=15;
    c.respond(0,id,Reply::Shown,stale);
    assert(!c.state.milestone && c.pendingGift());
    c.respond(0,id,Reply::Abort,c.instance);c.step(now);
    assert(c.show.id!=id && c.show.milestone==3 && !c.pendingGift());
    c.respond(0,id,Reply::Shown,c.instance);assert(!c.state.milestone);
    id=c.show.id;
    c.respond(0,id,Reply::Ready,c.instance,available());
    c.focus(1,true);
    c.respond(0,id,Reply::Shown,c.instance);
    c.respond(0,id,Reply::Shown,c.instance);
    assert(c.state.milestone==3 && c.state.careCount==2 && !c.pendingGift());
    assert(c.state.days.front().entries.front().count==1);
    Company exits;
    exits.state.firstDay=t.day-6;
    exits.start(t,98,false);exits.join(0,21,available());exits.join(1,22,available());
    exits.step(t);id=exits.show.id;
    exits.respond(0,id,Reply::Ready,exits.instance,available());
    exits.focus(1,true);assert(exits.pendingGift());
    exits.leave(0);exits.join(0,23,available());
    exits.respond(0,id,Reply::Shown,exits.instance);
    assert(!exits.pendingGift() && !exits.state.milestone);
    Company welcome;
    welcome.state.firstDay=t.day-103;welcome.state.lastSeenUtc=t.utc-90000;
    welcome.start(t,0,false);welcome.join(0,11,available());welcome.step(t);
    assert(welcome.show.type==Act::Cake && welcome.show.reunion && !welcome.show.milestone);
    Company ahead;
    ahead.state.firstDay=t.day-6;
    ahead.start(t,98,false);ahead.join(0,21,available());
    ahead.step(t,false);
    assert(!ahead.request(0,Mode::Ball,ahead.instance,available()));
    ahead.step(t);assert(ahead.show.mode==Mode::Ball);
    ahead.abort();now=t;now.ms+=15000;ahead.step(now);
    assert(ahead.show.milestone==1);ahead.toggle(true);
    assert(!ahead.show.id && !ahead.state.milestone);
}
void games(){
    Company c;
    c.start(t,98,true);
    auto p=available();p.roam=false;
    c.join(0,11,p);c.join(1,12,p);
    auto ids=c.instance;
    auto ask=[&](Mode mode){return c.request(0,mode,ids,p);};
    assert(ask(Mode::Ball)==0 && c.show.manual);
    auto id=c.show.id;
    assert(c.request(1,Mode::Petals,ids,p)==2 && c.show.id==id);
    auto now=t;now.ms+=2500;c.step(now);assert(!c.show.id);
    assert(ask(Mode::Ball)==0);
    c.respond(0,id,Reply::Ready,ids,p);assert(!c.show.started);
    id=c.show.id;
    auto stale=ids;stale[0]=10;
    c.respond(1,id,Reply::Abort,ids);assert(c.show.id==id);
    c.respond(0,id,Reply::Ready,stale,p);assert(!c.show.started);
    c.respond(0,id,Reply::Ready,ids,p);
    assert(c.show.started && c.show.startMs==now.ms);
    now.ms+=57000;c.step(now);
    c.respond(0,id,Reply::Throw,stale);assert(c.show.until==now.ms+3000);
    c.respond(0,id,Reply::Throw,ids);
    now.ms+=6000;c.step(now);assert(c.show.id==id);
    now.ms+=54000;c.step(now);assert(!c.show.id && c.state.days.empty());
    auto order=c.meals.begin(c.state,Food::MilkTea,0,1,{{11,0}});
    assert(ask(Mode::Hands)==2);c.meals.cancel(order.id);
    auto busy=p;busy.free=false;
    c.update(0,busy);assert(ask(Mode::Hands)==2);c.update(0,p);
    busy.working=true;c.update(1,busy);assert(ask(Mode::Hands)==2);c.update(1,p);
    busy.working=false;
    assert(c.request(0,Mode::Hands,ids,busy)==2);
    assert(!ask(Mode::Hands));c.respond(0,c.show.id,Reply::Ready,ids,busy);assert(!c.show.id);
    assert(!ask(Mode::Hands));c.update(0,{});assert(!c.show.id);c.update(0,p);
    assert(!ask(Mode::Hands));busy.costume=4;c.update(0,busy);assert(!c.show.id);c.update(0,p);
    assert(!ask(Mode::Hands));busy.free=true;
    c.respond(0,c.show.id,Reply::Ready,ids,busy);assert(!c.show.id);
    assert(ask(Mode::Hands)==0);c.focus(1,true);
    assert(!c.show.id && ask(Mode::Hands)==1);c.session.paused=true;
    assert(ask(Mode::Hands)==1);c.focus(1,false);c.focus(1,true,5,true);
    assert(ask(Mode::Hands)==1);c.focus(1,false);
    for(auto mode:{Mode::Ball,Mode::Hands,Mode::Petals}){
        assert(!ask(mode));id=c.show.id;
        if(c.state.care)c.toggle(true);
        c.respond(0,id,Reply::Done,ids);assert(!c.show.started);
        c.respond(0,id,Reply::Ready,ids,p);
        c.respond(0,id,Reply::Shown,ids);c.respond(0,id,Reply::Taken,ids);
        assert(c.show.started && !c.state.careCount);
        c.respond(0,id,Reply::Done,ids);c.respond(0,id,Reply::Done,ids);
        assert(!c.show.id && !c.state.xp && !c.state.touchCount && c.state.satiety==60);
        auto& e=c.state.days.front().entries.front();
        assert(e.kind==Kind::Play && e.detail==int(c.state.days.front().entries.size())-1 && e.count==1);
    }
    auto far=p;far.x+=3000;far.costume=3;
    c.update(1,far);
    assert(ask(Mode::Flower)==3);
    assert(ask(Mode(99))==2 && !c.show.id); // unknown game ID
    c.leave(1);
    c.leave(0);c.join(0,13,p);assert(ask(Mode::Ball)==2);
}
void theatre(){
    Company c;
    c.start(t,98,true);
    auto p=available();p.roam=false;p.x=-500;
    auto other=p;other.size=84;other.costume=7;other.x=-920;
    c.join(4,24,p);c.join(1,21,other);other.x=-80;c.join(2,22,other);
    auto q=p;q.monitor=2;c.join(0,20,q);
    auto ids=c.instance;
    auto ask=[&](Mode mode){return c.request(4,mode,ids,p);};
    assert(!ask(Mode::Flower) && c.show.second==1);
    c.toggle(false);
    auto id=c.show.id;
    c.respond(4,id,Reply::Ready,ids,p);c.respond(4,id,Reply::Ready,ids,q);
    q=p;q.free=q.ready=false;q.x=q.y=q.size=0;q.monitor=0;
    c.update(4,q);
    auto now=t;now.ms+=200;c.step(now);
    c.respond(1,id,Reply::Ready,ids,c.people[1]);
    assert(c.show.started && c.show.actors[0]==p && c.show.actors[1]==c.people[1]);
    c.respond(4,id,Reply::Grip,ids,p);c.respond(4,id,Reply::Grip,ids,q);
    assert(!c.show.handoffMs);
    c.respond(4,id,Reply::Done,ids);assert(!c.show.done);
    now.ms+=100;c.step(now);c.respond(1,id,Reply::Grip,ids,c.people[1]);
    assert(c.show.handoffMs==now.ms && c.show.grips[0].x==-500 && c.show.grips[1].x==-920);
    c.respond(4,id,Reply::Done,ids);assert(c.show.id && c.state.days.empty());
    c.leave(1);c.join(1,31,other);c.respond(1,id,Reply::Done,ids);
    assert(!c.show.id && c.state.days.empty());
    c.update(4,p);
    assert(!ask(Mode::Portrait) && c.show.second==2);c.abort();
    ids=c.instance;
    auto order=c.meals.begin(c.state,Food::Cake,0,1,{{31,7}});
    assert(!ask(Mode::Portrait) && c.show.second==2);c.abort();c.meals.cancel(order.id);
    assert(!ask(Mode::Flower));id=c.show.id;
    c.respond(4,id,Reply::Ready,ids,p);c.respond(1,id,Reply::Ready,ids,other);
    c.respond(4,id,Reply::Grip,ids);
    now.ms+=2500;c.step(now);assert(!c.show.id && c.state.days.empty());
    assert(!ask(Mode::Flower));id=c.show.id;
    ++other.x;c.respond(4,id,Reply::Ready,ids,p);c.respond(1,id,Reply::Ready,ids,other);
    assert(!c.show.id);c.update(1,other);c.update(2,other);
    assert(ask(Mode::Portrait)==3);--other.x;c.update(1,other);
    for(auto mode:{Mode::Portrait,Mode::Flower,Mode::Butterfly}){
        assert(!ask(mode));id=c.show.id;
        c.respond(4,id,Reply::Ready,ids,p);c.respond(1,id,Reply::Ready,ids,other);
        if(mode==Mode::Flower){c.respond(4,id,Reply::Grip,ids);c.respond(1,id,Reply::Grip,ids);}
        c.respond(1,id,Reply::Done,ids);c.respond(1,id,Reply::Done,ids);
        assert(c.show.id);c.respond(4,id,Reply::Done,ids);
        assert(!c.show.id && !c.state.careCount && c.state.lastSocialUtc==now.utc);
        auto& e=c.state.days.front().entries.front();
        assert(e.kind==Kind::Theatre && e.detail==int(c.state.days.front().entries.size())-1);
        assert(e.count==1 && e.costumes==std::vector<int>({0,7}));
    }
    now.ms+=1200000;now.utc+=1200;
    c.update(4,available());c.update(1,available());c.step(now);assert(!c.show.id);
    c.toggle(false);c.update(4,p);c.step(now);assert(!c.show.id);
    c.update(4,available());c.step(now);assert(c.show.id && !c.show.manual);
    c.update(4,p);assert(!c.show.id);
}
void neighbors(){
    Company c;
    c.state.care=false;
    c.start(t,2,true);
    c.join(0,101,available());c.join(1,102,available());
    auto now=t;now.ms+=1210000;now.utc+=1210;c.step(now);
    assert(c.show.second==1);
    auto id=c.show.id;
    auto perform=[&](){
        c.respond(0,id,Reply::Ready,c.instance,available());c.respond(1,id,Reply::Ready,c.instance,available());
        if(c.show.mode==Mode::Flower){
            c.respond(0,id,Reply::Grip,c.instance);c.respond(1,id,Reply::Grip,c.instance);
        }
    };
    perform();
    c.respond(0,id,Reply::Done,c.instance);
    c.leave(1);c.join(1,103,available());c.respond(1,id,Reply::Done,c.instance);
    assert(c.state.days.empty());
    now.ms+=1300000;now.utc+=1300;c.step(now);
    id=c.show.id;assert(id);
    perform();
    c.respond(1,id,Reply::Done,c.instance);c.respond(0,id,Reply::Done,c.instance);c.respond(1,id,Reply::Done,c.instance);
    assert(c.state.days.size()==1 && c.state.days[0].entries.front().count==1);
    assert(c.state.xp==0);
    unsigned plays=0,acts=0;
    for(int j=0;j<80;++j){
        auto last=c.state.days.front().entries.front();
        now.ms+=1199999;now.utc+=1200;c.step(now);assert(!c.show.id);
        ++now.ms;c.step(now);assert(c.show.id && !c.show.manual);
        id=c.show.id;perform();
        c.respond(0,id,Reply::Done,c.instance);c.respond(1,id,Reply::Done,c.instance);
        auto& e=c.state.days.front().entries.front();
        assert(e.kind!=last.kind || e.detail!=last.detail);
        if(e.kind==Kind::Theatre)plays|=1u<<e.detail;
        else acts|=1u<<e.detail;
    }
    assert(plays==7 && acts==(7u<<int(Act::Hello)));
}
}
int main(){
    _set_error_mode(_OUT_TO_STDERR);
    studySession();sharedClock();independentLeo();familyHug();hunger();gifts();careBoundaries();neighbors();
    anniversaries();delivery();games();theatre();
    puts("PASS: shared time, focus, games, milestones, handoff, two-party completion, stale replies");
}
