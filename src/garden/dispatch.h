#pragma once
#include "company.h"
#include "companion_store.h"
#include "feeding.h"
#include <windows.h>
#include <ctime>
#include <memory>
#include <mutex>

namespace garden::companion {
constexpr UINT incoming=WM_APP+71,delivered=WM_APP+72;
inline int64_t awakeTime(){
    ULONGLONG t=0;
    QueryUnbiasedInterruptTime(&t);
    return int64_t(t/10000);
}
inline ClockPoint clockPoint(){
    auto now=std::time(nullptr);
    std::tm local{};
    localtime_s(&local,&now);
    int hour=local.tm_hour;
    return {awakeTime(),now,int(_mkgmtime64(&local)/86400),hour};
}
struct View {
    std::shared_ptr<const State> state;
    std::array<Presence,8> people{};
    std::array<uint64_t,8> ids{};
    unsigned available=0;
    int reader=-1,day=0;
    int64_t remaining=0,at=0;
    int seconds() const {
        int64_t ms=remaining-(reader>=0?awakeTime()-at:0);
        return int(std::max<int64_t>(ms+999,0)/1000);
    }
};
enum class Action {
    Presence, Feed, Swallow, Cancel, Leave, Bookmark, Touch, Focus, Care, Social, Response, Flush
};
struct Event {
    Action action;
    uint64_t id=0;
    int value=0,recipe=0;
    Food food=Food::Candy;
    unsigned mask=0;
    std::array<uint64_t,8> ids{};
    Presence status{};
    std::shared_ptr<void> signal{};
};
enum class Effect { Begin, Refuse, Stop, Praise, Finished, Invite, Perform, End, WriteError };
struct Notice {
    Effect effect;
    uint64_t id=0;
    int value=0,recipe=0,people=0,index=0;
    Food food=Food::Candy;
    Encounter encounter{};
};
// Win32 carries only a wake-up. A slot owns both queues until its thread
// joins. No externally posted message can supply a pointer or a command.
struct Port {
    std::mutex lock;
    DWORD owner=0;
    HWND window=nullptr;
    std::shared_ptr<const View> view;
    std::vector<Event> incomingEvents;
    std::vector<Notice> notices;
    void reset(DWORD thread){
        std::lock_guard<std::mutex> guard(lock);
        owner=thread;window=nullptr;view.reset();incomingEvents.clear();notices.clear();
    }
    bool send(Event e){
        std::lock_guard<std::mutex> guard(lock);
        if(incomingEvents.empty() && !PostThreadMessageW(owner,incoming,0,0))return false;
        incomingEvents.push_back(std::move(e));return true;
    }
    void flush(){
        Event event{Action::Flush};
        auto handle=std::shared_ptr<void>(CreateEventW(nullptr,TRUE,FALSE,nullptr),CloseHandle);
        event.signal=handle;
        if(handle && send(event))WaitForSingleObject(handle.get(),1200);
    }
    bool deliver(Notice n){
        std::lock_guard<std::mutex> guard(lock);
        if(!window || !PostMessageW(window,delivered,0,0))return false;
        notices.push_back(n);return true;
    }
    void publish(std::shared_ptr<const View> v){
        std::lock_guard<std::mutex> guard(lock);
        view=std::move(v);
        if(window)PostMessageW(window,delivered,0,0);
    }
    auto receive(std::vector<Notice>& out){
        std::lock_guard<std::mutex> guard(lock);
        out.swap(notices);
        return view;
    }
    void take(std::vector<Event>& out){
        std::lock_guard<std::mutex> guard(lock);
        out.swap(incomingEvents);
    }
};
class Dispatch {
    Company c;
    Store store;
    std::shared_ptr<const State> snapshot;
    uint64_t serial=0;
    Encounter sent{};
    int64_t saveAt=0,checkpoint=0;
    ClockPoint now{};
    bool changed=true,warned=false;
    UINT_PTR timer=0;
    int reader=-1;
    int64_t focus=0;
    unsigned available() const {
        unsigned mask=0;
        for(int i=0;i<8;++i)if(c.instance[i] && c.people[i].ready && !c.meals.busy(c.instance[i])
              && i!=c.reader && !c.show.has(i))mask|=1u<<i;
        return mask;
    }
    void save(){
        c.state.lastSeenUtc=std::max(c.state.lastSeenUtc,now.utc);
        checkpoint=now.ms+120000;
        if(store.save(c.state)){saveAt=0;warned=false;}
        else {
            saveAt=now.ms+30000;
            if(!warned)for(auto& p:ports)if(p.deliver({Effect::WriteError})){warned=true;break;}
        }
    }
    void requestMeal(int slot,const Event& e){
        auto reject=[&](Reason reason){ports[slot].deliver({Effect::Refuse,e.id,int(reason)});};
        if(!c.people[slot].awake || !c.instance[slot] || c.reader==slot ||
           c.meals.busy(c.instance[slot]) || unsigned(e.food)>=std::size(treats) || unsigned(e.recipe)>=125){
            reject(Reason::Busy);return;
        }
        if(e.food==Food::Cake && c.state.recipe!=e.recipe){c.state.recipe=e.recipe;c.dirty=true;}
        std::vector<int> group{slot};
        const unsigned mask=e.mask&available();
        if(e.value)for(int j=0;j<8;++j)if(j!=slot && (mask&(1u<<j)) && c.instance[j]==e.ids[j])
            group.push_back(j);
        if(e.value && group.size()<2){reject(Reason::Busy);return;}
        std::vector<Person> who;
        for(int j:group)who.push_back({c.instance[j],c.people[j].costume});
        const int n=int(group.size());
        auto result=c.meals.begin(c.state,e.food,e.recipe,feeding::bites(e.food,n),who);
        if(!result.id){reject(result.reason);return;}
        changed=true;
        for(int k=0;k<n;++k){
            const int j=group[k];
            if(!ports[j].deliver({Effect::Begin,result.id,int(e.id),e.recipe,n,k,e.food})){
                c.meals.cancel(result.id);
                for(int l=0;l<k;++l)ports[group[l]].deliver({Effect::Stop,result.id});
                return;
            }
        }
    }
    void process(int i,const Event& e){
        const int costume=c.people[i].costume;
        switch(e.action){
        case Action::Presence: c.update(i,e.status);changed=true;break;
        case Action::Feed: requestMeal(i,e);break;
        case Action::Swallow:{
            auto r=c.meals.bite(c.state,e.id,c.instance[i],e.value,now.day);
            if(r.accepted)c.dirty=true;
            if(r.completed)ports[i].deliver({Effect::Praise,e.id,r.gain,r.up?1:0});
            break;
        }
        case Action::Cancel:
            if(c.meals.active(e.id)){
                c.meals.cancel(e.id);
                for(auto& p:ports)p.deliver({Effect::Stop,e.id});
                changed=true;
            }
            break;
        case Action::Leave:
            c.meals.leave(c.instance[i],e.id);changed=true;break;
        case Action::Touch:{
            if(unsigned(e.value)>2)break;
            int old=c.state.xp;
            int points=c.state.touch(now.day,e.value,costume);
            if(points)ports[i].deliver({Effect::Praise,0,points,old+points>=100?1:0});
            c.dirty=true;break;
        }
        case Action::Bookmark:
            if(unsigned(e.recipe)<125){c.state.favorites[e.recipe]=e.value!=0;c.dirty=true;}
            break;
        case Action::Focus:c.focus(i,e.value!=0);changed=true;break;
        case Action::Care:case Action::Social:c.toggle(e.action==Action::Care);break;
        case Action::Response:c.respond(i,e.id,Reply(e.value));break;
        case Action::Flush:
            save();
            SetEvent(e.signal.get());break;
        }
    }
    void sendEncounter(const Encounter& event,Effect effect){
        for(int i=0;i<8;++i)if(event.has(i)){
            Notice n{effect,event.id};n.encounter=event;
            if(!ports[i].deliver(n) && c.show.id==event.id)c.abort();
        }
    }
    void publish(){
        if(sent.id!=c.show.id || sent.started!=c.show.started){
            if(sent.id && sent.id!=c.show.id)sendEncounter(sent,Effect::End);
            sent=c.show;
            if(sent.id)sendEncounter(sent,sent.started?Effect::Perform:Effect::Invite);
            changed=true;
        }
        if(c.dirty || !snapshot){
            snapshot=std::make_shared<const State>(c.state);
            if(!saveAt)saveAt=now.ms+1000;
            c.dirty=false;changed=true;
        }
        if(changed || reader!=c.reader || bool(focus)!=bool(c.remaining)){
            auto v=std::make_shared<View>();
            v->state=snapshot;v->ids=c.instance;v->people=c.people;v->available=available();
            v->day=now.day;v->at=now.ms;v->remaining=focus=c.remaining;v->reader=reader=c.reader;
            for(int i=0;i<8;++i)if(c.instance[i])ports[i].publish(v);
            changed=false;
        }
        if(c.finishedReader>=0){
            ports[c.finishedReader].deliver({Effect::Finished});
            c.finishedReader=-1;
        }
        if((saveAt && saveAt<=now.ms) || now.ms>=checkpoint)save();
        auto due=std::min(now.ms+30000,checkpoint);
        if(saveAt)due=std::min(due,saveAt);
        if(c.show.id)due=std::min(due,c.show.until);
        if(c.reader>=0)due=std::min(due,now.ms+c.remaining);
        if(timer)KillTimer(nullptr,timer);
        timer=SetTimer(nullptr,0,UINT(std::max<int64_t>(10,due-now.ms)),nullptr);
    }
    void advance(){auto t=clockPoint();changed|=now.day!=t.day;now=t;c.step(t);}
public:
    std::array<Port,8> ports;
    Load open(const std::wstring& root){
        auto result=store.open(root,c.state);
        if(result==Load::Loaded || result==Load::Fresh){
            now=clockPoint();checkpoint=now.ms+120000;
            c.start(now,unsigned(GetTickCount64()^GetCurrentProcessId()),result==Load::Fresh);
            if(c.dirty)save();
        }
        return result;
    }
    void join(unsigned slot,HWND h){
        ports[slot].window=h;
        c.join(slot,++serial,{});
        changed=true;
    }
    void leave(unsigned slot){
        pump();c.leave(slot);ports[slot].window=nullptr;changed=true;publish();
    }
    void pump(){
        advance();
        for(int i=0;i<8;++i)if(c.instance[i]){
            std::vector<Event> events;
            ports[i].take(events);
            for(const auto& e:events)process(i,e);
        }
        c.step(now);
        publish();
    }
    void close(){
        if(timer)KillTimer(nullptr,timer);
        now=clockPoint();save();
    }
};
}
