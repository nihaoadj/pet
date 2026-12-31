#pragma once
#include "companion.h"
#include "study.h"
#include <array>
#include <cstdint>
#include <algorithm>
#include <cmath>

namespace garden::companion {
// ms excludes suspend. UTC measures absence, local day indexes journal pages.
struct ClockPoint { int64_t ms,utc; int day,hour; };
struct Presence {
    bool awake=false,ready=false,free=false,roam=false,readable=false,working=false;
    int x=0,y=0,size=0,costume=0;
    uintptr_t monitor=0;
    bool operator==(const Presence& b) const {
        return awake==b.awake && ready==b.ready && free==b.free && roam==b.roam &&
            readable==b.readable && working==b.working && x==b.x && y==b.y &&
            size==b.size && costume==b.costume && monitor==b.monitor;
    }
};
enum class Act { None, Reunion, Cake, Berry, Water, Flowers, Night, Hello, Share, Dance };
enum class Reply { Ready, Shown, Taken, Done, Abort };
struct Encounter {
    uint64_t id=0;
    Act type=Act::None;
    int first=-1,second=-1,recipe=0;
    bool reunion=false,started=false,shown=false,fromBook=false;
    unsigned ready=0,done=0;
    int64_t until=0;
    bool has(int s) const {return id && (s==first || s==second);}
    bool gift() const {return type==Act::Cake || type==Act::Berry;}
    unsigned mask() const {return (1u<<first)|(second<0?0:1u<<second);}
};

class Company {
    ClockPoint now{};
    int64_t welcomeUntil=0,careAt=0,socialAt=0,retryAt=0;
    bool reunion=false,surprise=false;
    int hungerNotice=0;
    int64_t hungerAfter=0;
    unsigned random=0;
    uint64_t serial=0;
    unsigned draw(){random=1664525u*random+1013904223u;return random>>8;}
    int recipe(bool& fromBook){
        if(!state.favorites.any())return state.recipe;
        auto n=draw()%state.favorites.count();
        for(int i=0;i<125;++i)if(state.favorites[i] && n--==0){fromBook=true;return i;}
        return state.recipe;
    }
    bool available(int i) const {return instance[i] && people[i].free && !meals.busy(instance[i]);}
    bool careAllowed() const {
        return state.care && now.utc>=state.lastCareUtc+5400 &&
            (now.day>state.careDay || (now.day==state.careDay && state.careCount<2));
    }
    void offer(Act type,int first,int second=-1){
        show={};show.id=++serial;show.type=type;show.first=first;show.second=second;
        show.reunion=second<0 && reunion;
        if(type==Act::Cake)show.recipe=recipe(show.fromBook);
        show.until=now.ms+2500;
    }
    void schedule(){
        if(show.id || remaining || now.ms<retryAt)return;
        int any=-1;
        for(int i=0;i<8;++i){
            if(people[i].working)return;
            if(available(i) && any<0)any=i;
        }
        if(any<0)return;
        if(state.care && (reunion || (surprise && now.ms<=welcomeUntil && careAllowed()))){
            const bool cake=surprise && now.ms<=welcomeUntil && careAllowed();
            offer(cake?Act::Cake:Act::Reunion,any);return;
        }
        if(careAllowed() && now.ms>=careAt){
            constexpr Act acts[]{Act::Water,Act::Berry,Act::Flowers};
            offer(now.hour>=23||now.hour<5?Act::Night:acts[draw()%3],any);return;
        }
        if(!state.social || now.ms<socialAt || now.utc<state.lastSocialUtc+1200)return;
        for(int i=0;i<8;++i)if(available(i)&&people[i].roam){
            auto& a=people[i];
            for(int j=i+1;j<8;++j)if(available(j)&&people[j].roam){
                auto& b=people[j];
                if(a.monitor!=b.monitor || std::hypot(double(a.x)-b.x,double(a.y)-b.y)>2.5*std::max(a.size,b.size))continue;
                constexpr Act acts[]{Act::Hello,Act::Share,Act::Dance};
                offer(acts[draw()%3],i,j);return;
            }
        }
    }
    std::array<study::Mode,8> previous{};
    std::array<int64_t,8> blockedUntil{};
    int64_t nextBreak=0,backAt=0;
    void assign(int slot){
        int loads[study::lessons]{};
        for(int j=0;j<8;++j)if(j!=slot && session.jobs[j]<study::Phone &&
            people[j].readable)++loads[session.jobs[j]];
        int score=100,n=0;
        for(int k=0;k<study::lessons;++k){
            int cost=loads[k]*2+(previous[slot]==k);
            if(cost<score){score=cost;n=0;}
            if(cost==score && draw()%++n==0)session.jobs[slot]=study::Mode(k);
        }
        previous[slot]=session.jobs[slot];
    }
    void scheduleBreak(){
        using namespace study;
        int64_t elapsed=session.total()-remaining;
        if(session.slacker>=0){
            if(elapsed>=backAt)backToWork(false);
            return;
        }
        if(!state.allowSlacking || elapsed<nextBreak || remaining<60000)return;
        nextBreak=elapsed+480000+draw()%420001;
        if(draw()%5==0)return;
        int n=0;
        for(int i=0;i<8;++i)if(instance[i] && people[i].readable && elapsed>=blockedUntil[i]
            && draw()%++n==0)session.slacker=i;
        if(session.slacker<0)return;
        // Select from six sets of compatible gestures. The last entry is rare.
        constexpr Mode options[][5]={{Phone,Doze,Daydream,Phone,Cookie},{Daydream,Doze,Cookie,Phone,Console},
            {Phone,Doze,Daydream,Cookie,Console},{Daydream,Cookie,Phone,Doze,Console},
            {Phone,Daydream,Doze,Cookie,Console},{Doze,Daydream,Phone,Cookie,Console}};
        unsigned roll=draw()%10;
        session.diversion=options[session.jobs[session.slacker]][roll==9?4:roll%4];
        constexpr int minSec[]{15,15,10,10,20},span[]{16,31,16,11,16};
        int k=session.diversion-Phone;
        backAt=elapsed+1000*(minSec[k]+draw()%span[k]);
        changedStudy=true;
    }
    void chooseReader(){
        if(!remaining){reader=-1;return;}
        if(session.slacker>=0 && !people[session.slacker].readable)backToWork(false);
        for(int i=0;i<8;++i)if(instance[i] && people[i].readable && session.jobs[i]==study::None)assign(i);
        if(reader>=0 && people[reader].readable)return;
        reader=-1;
        for(int i=0;i<8;++i)if(instance[i] && people[i].readable){reader=i;return;}
    }
    void markShown(){
        if(show.shown)return;
        show.shown=true;
        if(show.reunion)reunion=false;
        if(show.second>=0)return;
        if(show.type==Act::Cake){surprise=false;state.lastGiftUtc=now.utc;}
        if(show.type!=Act::Reunion){
            if(state.careDay<now.day){state.careDay=now.day;state.careCount=0;}
            ++state.careCount;
            state.lastCareUtc=now.utc;
            careAt=now.ms+5400000;
            dirty=true;
        }
    }
public:
    study::Session session;
    bool changedStudy=false;
    State state;
    Meals meals;
    std::array<uint64_t,8> instance{};
    std::array<Presence,8> people{};
    Encounter show;
    int reader=-1,finishedReader=-1;
    int64_t remaining=0;
    bool dirty=false;
    void afterImport(){
        // Keep window IDs, cooldowns and event counters. A file import is
        // not a new login and must not trigger a second welcome gift.
        reunion=surprise=false;
        hungerNotice=0;hungerAfter=now.ms+60000;
        dirty=true;
    }
    void start(ClockPoint t,unsigned seed,bool fresh){
        now=t;random=seed;
        previous.fill(study::None);session.jobs.fill(study::None);
        if(fresh){state.firstDay=t.day;dirty=true;}
        reunion=!fresh && state.care && state.lastSeenUtc>0 && t.utc-state.lastSeenUtc>=86400;
        welcomeUntil=t.ms+120000;
        hungerAfter=t.ms+60000;
        careAt=t.ms+5400000;
        socialAt=t.ms+1200000;
        if(!fresh && careAllowed() && t.day>state.lastGiftDay && t.utc-state.lastGiftUtc>=259200){
            state.lastGiftDay=t.day;
            surprise=seed%100<20;
            dirty=true;
        }
    }
    void join(int slot,uint64_t id,Presence p){instance[slot]=id;update(slot,p);}
    void update(int slot,Presence p){
        people[slot]=p;
        if((p.working || (show.has(slot) && !p.awake)) && show.id)abort();
        chooseReader();
    }
    void leave(int slot){
        if(show.has(slot))abort();
        meals.leave(instance[slot]);
        instance[slot]=0;session.jobs[slot]=previous[slot]=study::None;update(slot,{});
    }
    void abort(){
        if(!show.id)return;
        if(show.shown && show.reunion){
            state.record(now.day,Kind::Reunion,people[show.first].costume);dirty=true;
        }
        show={};retryAt=now.ms+15000;
    }
    void toggle(bool care){
        bool& opt=care?state.care:state.social;
        opt=!opt;dirty=true;
        if(!opt && care)reunion=surprise=false;
        if(!opt && show.id && (show.second<0)==care)abort();
    }
    void focus(int slot,bool start,int minutes=25,bool rest=false){
        if(!start){
            if(remaining && !session.rest && remaining<session.total())dirty=true;
            remaining=0;reader=-1;backToWork(false);return;
        }
        if(remaining || !people[slot].readable || minutes<1 || minutes>180)return;
        abort();reader=slot;
        session={};session.id=++serial;session.minutes=minutes;session.rest=rest;
        session.jobs.fill(study::None);
        remaining=session.total();blockedUntil.fill(0);nextBreak=300000+draw()%180001;
        if(!rest && minutes!=state.lastMinutes){state.lastMinutes=minutes;dirty=true;}
        chooseReader();
    }
    void switchLesson(int i,int mode){
        if(!remaining || session.rest || !people[i].readable || unsigned(mode)>study::lessons)return;
        if(session.slacker==i)backToWork(false);
        if(mode==study::lessons)mode=(session.jobs[i]+1+draw()%(study::lessons-1))%study::lessons;
        previous[i]=session.jobs[i]=study::Mode(mode);
    }
    void backToWork(bool caught){
        if(session.slacker<0)return;
        if(caught)blockedUntil[session.slacker]=session.total()-remaining+600000;
        session.slacker=-1;session.diversion=study::None;changedStudy=true;
    }
    void extend(){
        if(!remaining || session.rest || session.minutes>175)return;
        session.minutes+=5;remaining+=300000;
    }
    int64_t wakeIn() const {
        if(reader<0 || session.paused || session.rest || !state.allowSlacking || (remaining<60000 && session.slacker<0))
            return remaining;
        return std::min(remaining,(session.slacker<0?nextBreak:backAt)-(session.total()-remaining));
    }
    bool active() const {
        return std::any_of(people.begin(),people.end(),[](const auto& p){return p.awake;});
    }
    // One quiet reminder per shared hunger stage. Use the existing desktop
    // clock and defer until a single idle window can speak.
    int hungerSpeaker(){
        if(appetite(state.satiety)!=Appetite::Hungry){hungerNotice=0;return -1;}
        const int stage=state.satiety<10?2:1;
        if(stage<=hungerNotice || now.ms<hungerAfter || !state.care || remaining ||
           finishedReader>=0 || show.id || !meals.empty())return -1;
        for(const auto& p:people)if(p.working)return -1;
        for(int i=0;i<8;++i)if(instance[i] && people[i].free){
            hungerNotice=stage;
            hungerAfter=now.ms+2700000;
            return i;
        }
        return -1;
    }
    void step(ClockPoint t){
        const auto dt=std::max<int64_t>(0,t.ms-now.ms);
        now=t;
        if(active() && state.advance(dt))dirty=true;
        if(reader>=0 && remaining>0 && !session.paused){
            // Count the shared clock once, even if all eight windows are open.
            // Keep partial minutes through pauses, manual stops and checkpoints.
            auto spent=std::min(remaining,dt);
            if(!session.rest)state.addFocusTime(spent);
            remaining-=spent;
            if(!remaining){
                if(!session.rest){state.focus(t.day,people[reader].costume,session.minutes);dirty=true;}
                backToWork(false);
                finishedReader=reader;reader=-1;retryAt=now.ms+6000;
            }else if(!session.rest)scheduleBreak();
        }
        if(show.id && now.ms>=show.until)abort();
        schedule();
    }
    void respond(int slot,uint64_t id,Reply reply){
        if(!show.has(slot)||show.id!=id)return;
        if(reply==Reply::Abort){abort();return;}
        if(!show.started){
            if(reply==Reply::Ready)show.ready|=1u<<slot;
            if(show.ready==show.mask()){show.started=true;show.until=now.ms+35000;}
            return;
        }
        if(reply==Reply::Shown){markShown();return;}
        if(reply!=Reply::Taken && reply!=Reply::Done)return;
        if((reply==Reply::Taken)!=show.gift())return;
        markShown();
        show.done|=1u<<slot;
        if(show.done!=show.mask())return;
        const int costume=people[show.first].costume;
        if(show.second>=0){
            state.record(now.day,Kind::Social,costume,int(show.type),0,people[show.second].costume);
            socialAt=now.ms+1200000;state.lastSocialUtc=now.utc;
        }else if(show.gift()){
            const auto food=show.type==Act::Cake?Food::Cake:Food::Strawberry;
            state.record(now.day,show.reunion?Kind::ReunionGift:Kind::Gift,costume,int(food),show.recipe);
        }else state.record(now.day,show.reunion?Kind::Reunion:Kind::Care,costume,int(show.type));
        dirty=true;show={};retryAt=now.ms+12000;
    }
};
}
