#pragma once
#include "companion.h"
#include "play_types.h"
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
    // Separate from free/ready: Leo can join a family performance without
    // becoming a target for Emma's activities, rewards or reminders.
    bool hugReady=false;
    bool canHug() const {
        return hugReady && size>0 && monitor &&
            (isLeo(costume) || (awake && ready && free && int(costumeFrom(costume))==costume));
    }
    bool operator==(const Presence& b) const {
        return awake==b.awake && ready==b.ready && free==b.free && roam==b.roam &&
            readable==b.readable && working==b.working && x==b.x && y==b.y &&
            size==b.size && costume==b.costume && monitor==b.monitor && hugReady==b.hugReady;
    }
};
inline double distance(const Presence& a,const Presence& b){
    return std::hypot(double(a.x)-b.x,double(a.y)-b.y);
}
inline bool nearby(const Presence& a,const Presence& b){
    return a.monitor==b.monitor && distance(a,b)<=2.5*std::max(a.size,b.size);
}
template<class Eligible>
int nearest(const Presence& origin,const std::array<Presence,8>& people,int slot,Eligible eligible,bool wholeScreen=false){
    int best=-1;
    for(int i=0;i<8;++i)if(i!=slot && eligible(i) &&
        (wholeScreen?origin.monitor==people[i].monitor:nearby(origin,people[i]))){
        if(best<0 || distance(origin,people[i])<distance(origin,people[best]))best=i;
    }
    return best;
}
template<class Eligible>
int nearestFamily(const std::array<Presence,8>& people,int slot,Eligible eligible){
    return nearest(people[slot],people,slot,[&](int i){
        return isLeo(people[i].costume)!=isLeo(people[slot].costume) && people[i].canHug() && eligible(i);
    },true);
}
enum class Act { None, Reunion, Cake, Berry, Water, Flowers, Night, Hello, Share, Dance };
enum class Reply { Ready, Shown, Taken, Done, Abort, Grip, Throw };
struct Encounter {
    uint64_t id=0;
    Act type=Act::None;
    int first=-1,second=-1,recipe=0;
    play::Mode mode=play::Mode::None;
    int milestone=0;
    bool reunion=false,started=false,shown=false,fromBook=false,manual=false;
    unsigned ready=0,done=0,grip=0;
    int64_t until=0,startMs=0,handoffMs=0;
    Presence actors[2]{};
    struct Contact {int x=0,y=0;} grips[2];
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
    struct {
        uint64_t id=0,instance=0;
        int milestone=0,costume=0;
    } interrupted;
    unsigned draw(){random=1664525u*random+1013904223u;return random>>8;}
    int recipe(bool& fromBook){
        if(!state.favorites.any())return state.recipe;
        auto n=draw()%state.favorites.count();
        for(int i=0;i<125;++i)if(state.favorites[i] && n--==0){fromBook=true;return i;}
        return state.recipe;
    }
    bool available(int i) const {return instance[i] && people[i].free && !meals.busy(instance[i]);}
    bool careAllowed() const {
        return state.care && !pendingGift() && now.utc>=state.lastCareUtc+5400 &&
            (now.day>state.careDay || (now.day==state.careDay && state.careCount<2));
    }
    void offer(Act type,int first,int second=-1,play::Mode mode=play::Mode::None){
        show={};show.id=++serial;show.type=type;show.first=first;show.second=second;
        show.mode=mode;show.reunion=mode==play::Mode::None && second<0 && reunion;
        if(type==Act::Cake)show.recipe=recipe(show.fromBook);
        show.until=now.ms+2500;
    }
    int milestone() const {
        if(!state.firstDay)return 0;
        const int days=now.day-state.firstDay+1;
        int rank=days>=365?4:days>=100?3:days>=30?2:days>=7?1:0;
        return rank>state.milestone?rank:0;
    }
    int lastScene() const {
        // Read only on the infrequent automatic draw, including after import.
        for(const auto& day:state.days)for(const auto& e:day.entries){
            if(e.kind==Kind::Social)return e.detail-int(Act::Hello);
            if(e.kind==Kind::Theatre)return e.detail+3;
        }
        return -1;
    }
    void schedule(){
        if(busy() || now.ms<retryAt)return;
        int any=-1;
        for(int i=0;i<8;++i)if(available(i)){any=i;break;}
        if(any<0)return;
        if(state.care && (reunion || (surprise && now.ms<=welcomeUntil && careAllowed()))){
            const bool cake=surprise && now.ms<=welcomeUntil && careAllowed();
            offer(cake?Act::Cake:Act::Reunion,any);return;
        }
        if(careAllowed()){
            if(int rank=milestone()){
                offer(Act::None,any,-1,play::Mode::Gift);show.milestone=rank;
                if(rank==3 && state.favorites.any())show.recipe=recipe(show.fromBook);
                return;
            }
            if(now.ms>=careAt){
                constexpr Act acts[]{Act::Water,Act::Berry,Act::Flowers};
                offer(now.hour>=23||now.hour<5?Act::Night:acts[draw()%3],any);return;
            }
        }
        if(!state.social || now.ms<socialAt || now.utc<state.lastSocialUtc+1200)return;
        for(int i=0;i<8;++i)if(available(i)&&people[i].roam){
            int j=nearest(people[i],people,i,[&](int k){return available(k)&&people[k].roam;});
            if(j<0)continue;
            int last=lastScene(),scene=draw()%(last<0?6:5);
            if(last>=0 && scene>=last)++scene;
            if(scene<3)offer(Act(int(Act::Hello)+scene),i,j);
            else offer(Act::None,i,j,play::Mode(int(play::Mode::Portrait)+scene-3));
            return;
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
    void countCare(){
        if(state.careDay<now.day){state.careDay=now.day;state.careCount=0;}
        ++state.careCount;
        state.lastCareUtc=now.utc;
        careAt=now.ms+5400000;
        dirty=true;
    }
    void deliverGift(int rank,int costume){
        state.milestone=rank;
        state.record(now.day,Kind::Milestone,costume,rank-1);
        countCare();
    }
    void markShown(){
        if(show.shown)return;
        show.shown=true;
        if(show.reunion)reunion=false;
        if(show.second>=0)return;
        if(show.type==Act::Cake){surprise=false;state.lastGiftUtc=now.utc;}
        if(show.type!=Act::Reunion)countCare();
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
    bool pendingGift() const {return interrupted.id!=0;}
    bool busy() const {
        return remaining || show.id || std::any_of(people.begin(),people.end(),[](const auto& p){return p.working;});
    }
    int request(int slot,play::Mode mode,const std::array<uint64_t,8>& ids,const Presence& origin){
        if(remaining)return 1;
        if(busy() || !instance[slot] || ids[slot]!=instance[slot])return 2;
        if(mode==play::Mode::Hug){
            if(!people[slot].canHug() || !origin.canHug() || origin.costume!=people[slot].costume ||
               origin.monitor!=people[slot].monitor || meals.busy(instance[slot]))return 2;
            int other=nearestFamily(people,slot,[&](int i){
                return instance[i] && ids[i]==instance[i] && !meals.busy(instance[i]);
            });
            if(other<0)return 4;
            // Always render both actors on Emma's thread, even if Leo asked.
            const bool leo=isLeo(origin.costume);
            offer(Act::None,leo?other:slot,leo?slot:other,mode);
            show.manual=true;
            return 0;
        }
        if(!available(slot) || !origin.free)return 2;
        int partner=-1;
        if(play::theatre(mode)){
            partner=nearest(origin,people,slot,[&](int i){return available(i) && ids[i]==instance[i];});
            if(partner<0)return 3;
        }else if(!play::game(mode))return 2;
        offer(Act::None,slot,partner,mode);show.manual=true;
        return 0;
    }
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
        // An independent character occupies a desktop slot but never a seat
        // at a meal, a study timer, a care event or a two-gardener activity.
        if(isLeo(p.costume))p.awake=p.ready=p.free=p.roam=p.readable=p.working=false;
        if(show.id && (p.working || (show.has(slot) && ((!p.awake && !isLeo(p.costume)) ||
           p.costume!=people[slot].costume || (show.second>=0 && !show.manual && !p.roam)))))abort();
        people[slot]=p;
        chooseReader();
    }
    void leave(int slot){
        if(show.has(slot))abort();
        if(interrupted.instance==instance[slot])interrupted={};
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
        if(!opt && show.id && !show.manual && (show.second<0)==care)abort();
    }
    void focus(int slot,bool start,int minutes=25,bool rest=false,bool performed=true){
        if(!start){
            if(remaining && !session.rest && remaining<session.total())dirty=true;
            remaining=0;reader=-1;backToWork(false);return;
        }
        if(remaining || !people[slot].readable || minutes<1 || minutes>180)return;
        // The gift may already be on screen in another window. Its queued
        // Shown or Abort will settle this instance after focus takes over.
        if(performed && show.milestone && show.started && !show.shown)
            interrupted={show.id,instance[show.first],show.milestone,show.actors[0].costume};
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
    bool hasGardener() const {
        for(int i=0;i<8;++i)if(instance[i] && !isLeo(people[i].costume))return true;
        return false;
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
    void step(ClockPoint t,bool invite=true){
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
        if(invite)schedule();
    }
    void respond(int slot,uint64_t id,Reply reply,const std::array<uint64_t,8>& ids={},const Presence& p={}){
        if(pendingGift() && interrupted.id==id && ids[slot]==interrupted.instance){
            if(reply==Reply::Shown)deliverGift(interrupted.milestone,interrupted.costume);
            else if(reply!=Reply::Abort)return;
            interrupted={};return;
        }
        if(!show.has(slot)||show.id!=id)return;
        const bool playing=show.mode!=play::Mode::None;
        if(playing && ids[slot]!=instance[slot])return;
        if(reply==Reply::Abort){abort();return;}
        const unsigned bit=1u<<slot;
        const int who=slot==show.first?0:1;
        if(!show.started){
            if(reply!=Reply::Ready || (show.ready&bit))return;
            const bool hug=show.mode==play::Mode::Hug;
            if(playing && (p.costume!=people[slot].costume || (hug?!p.canHug():!p.free))){abort();return;}
            show.actors[who]=p;
            show.ready|=bit;
            if(show.ready!=show.mask())return;
            // Occupied windows stop sending coordinates and no longer report
            // free. Their own Ready snapshots are the shared stage geometry.
            if(playing && show.second>=0 && (hug?show.actors[0].monitor!=show.actors[1].monitor:
                !nearby(show.actors[0],show.actors[1]))){abort();return;}
            show.started=true;show.startMs=now.ms;
            show.until=now.ms+(show.mode==play::Mode::Ball?60000:35000);
            return;
        }
        if(playing){
            if(show.mode==play::Mode::Hug && reply==Reply::Shown){
                if(!who && !show.handoffMs)show.handoffMs=std::max<int64_t>(1,now.ms);
                return;
            }
            if(show.mode==play::Mode::Ball && reply==Reply::Throw){
                // Reset the watchdog once per actual release, never per frame.
                show.until=now.ms+60000;
                return;
            }
            if(show.mode==play::Mode::Flower && !show.handoffMs){
                if(reply!=Reply::Grip || (show.grip&bit))return;
                show.grips[who]={p.x,p.y};show.grip|=bit;
                if(show.grip==show.mask()){
                    show.handoffMs=now.ms;show.until=show.startMs+35000;
                }else show.until=std::min(show.until,now.ms+2500);
                return;
            }
            if(show.milestone && !show.shown){
                if(reply==Reply::Shown){
                    show.shown=true;deliverGift(show.milestone,show.actors[0].costume);
                }
                return;
            }
            if(reply!=Reply::Done)return;
        }else{
            if(reply==Reply::Shown){markShown();return;}
            if(reply!=(show.gift()?Reply::Taken:Reply::Done))return;
            markShown();
        }
        show.done|=bit;
        if(show.done!=show.mask())return;
        // This manual encounter does not consume a social cooldown, modify
        // the journal or count as either character's reward.
        if(show.mode==play::Mode::Hug){show={};retryAt=now.ms+12000;return;}
        const int costume=people[show.first].costume;
        if(show.second>=0){
            int detail=playing?int(show.mode)-int(play::Mode::Portrait):int(show.type);
            state.record(now.day,playing?Kind::Theatre:Kind::Social,costume,detail,0,people[show.second].costume);
            socialAt=now.ms+1200000;state.lastSocialUtc=now.utc;
        }else if(playing){
            if(!show.milestone)state.record(now.day,Kind::Play,costume,int(show.mode)-int(play::Mode::Ball));
        }else if(show.gift()){
            const auto food=show.type==Act::Cake?Food::Cake:Food::Strawberry;
            state.record(now.day,show.reunion?Kind::ReunionGift:Kind::Gift,costume,int(food),show.recipe);
        }else state.record(now.day,show.reunion?Kind::Reunion:Kind::Care,costume,int(show.type));
        if(!show.milestone)dirty=true;
        show={};retryAt=now.ms+12000;
    }
};
}
