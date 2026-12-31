#pragma once
#include "companion.h"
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
    void chooseReader(){
        if(!remaining){reader=-1;return;}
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
    State state;
    Meals meals;
    std::array<uint64_t,8> instance{};
    std::array<Presence,8> people{};
    Encounter show;
    int reader=-1,finishedReader=-1;
    int64_t remaining=0;
    bool dirty=false;
    void start(ClockPoint t,unsigned seed,bool fresh){
        now=t;random=seed;
        if(fresh){state.firstDay=t.day;dirty=true;}
        reunion=!fresh && state.care && state.lastSeenUtc>0 && t.utc-state.lastSeenUtc>=86400;
        welcomeUntil=t.ms+120000;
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
        instance[slot]=0;update(slot,{});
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
    void focus(int slot,bool start){
        if(!start){remaining=0;reader=-1;return;}
        if(remaining || !people[slot].readable)return;
        abort();reader=slot;remaining=1500000;
    }
    bool active() const {
        return std::any_of(people.begin(),people.end(),[](const auto& p){return p.awake;});
    }
    void step(ClockPoint t){
        const auto dt=std::max<int64_t>(0,t.ms-now.ms);
        now=t;
        if(active() && state.advance(dt))dirty=true;
        if(reader>=0 && remaining>0 && (remaining=std::max<int64_t>(0,remaining-dt))==0){
            state.focus(t.day,people[reader].costume);
            dirty=true;finishedReader=reader;reader=-1;retryAt=now.ms+6000;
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
