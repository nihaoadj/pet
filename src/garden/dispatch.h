#pragma once
#include "company.h"
#include "archive.h"
#include "feeding.h"
#include <windows.h>
#include <ctime>
#include <atomic>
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
    uint64_t revision=0;
    std::array<Presence,8> people{};
    std::array<uint64_t,8> ids{};
    unsigned available=0;
    int reserved=0;
    int reader=-1,day=0;
    bool finishing=false,playBusy=false;
    int partner(int slot) const {
        if(isLeo(people[slot].costume))return -1;
        return nearest(people[slot],people,slot,[&](int i){return (available&(1u<<i)) && people[i].free;});
    }
    int familyPartner(int slot) const {
        if(playBusy || !ids[slot])return -1;
        return nearestFamily(people,slot,[&](int i){
            return ids[i] && (isLeo(people[i].costume) || (available&(1u<<i)));
        });
    }
    int familyCostume(int slot) const {
        const int other=familyPartner(slot);
        return other<0?-1:people[other].costume;
    }
    study::Session session;
    int64_t remaining=0,at=0;
    // The diary snapshot is only copied on change. Carry the time base
    // separately so a moving clock never forces new copies or disk writes.
    uint64_t focusBaseMs=0;
    uint64_t focusedMinutes(int64_t now)const{
        const auto elapsed=reader>=0 && !session.paused && !session.rest
            ?std::clamp<int64_t>(now-at,0,remaining):0;
        return (focusBaseMs+std::min<uint64_t>(elapsed,UINT64_MAX-focusBaseMs))/60000;
    }
    int seconds() const {
        int64_t ms=remaining-(reader>=0 && !session.paused?awakeTime()-at:0);
        return int(std::max<int64_t>(ms+999,0)/1000);
    }
};
enum class Action {
    Presence, Feed, Swallow, Cancel, Leave, Bookmark, Touch, Focus, Care, Social, Response, Flush, Pause, Extend, Lesson, Catch, Antics, Rest,
    ExportData, ImportData, Play
};
struct Event {
    Action action;
    uint64_t id=0;
    int value=0,recipe=0;
    Food food=Food::MilkTea;
    unsigned mask=0;
    std::array<uint64_t,8> ids{};
    Presence status{};
    std::shared_ptr<void> signal{};
    uint64_t order=0;
    std::shared_ptr<const std::wstring> path{};
};
enum class Effect { Begin, Refuse, Stop, Praise, Finished, Invite, Perform, End, WriteError, Hunger, TransferDone, BackupError,
    Handoff, PlayRefused };
struct Notice {
    Effect effect;
    uint64_t id=0;
    int value=0,recipe=0,people=0,index=0;
    Food food=Food::MilkTea;
    Encounter encounter{};
    unsigned leftGuests=0;
    Appetite before=Appetite::Normal;
};
// Win32 carries only a wake-up. A slot owns both queues until its thread
// joins. No externally posted message can supply a pointer or a command.
struct Port {
    std::mutex lock;
    std::wstring profile; // Assigned once before any window thread starts.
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
        static std::atomic<uint64_t> sequence{};
        e.order=sequence.fetch_add(1,std::memory_order_relaxed);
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
};
class Dispatch {
    Company c;
    Archive store;
    std::shared_ptr<const State> snapshot;
    uint64_t serial=0,revision=0;
    Encounter sent{};
    int64_t saveAt=0,checkpoint=0;
    ClockPoint now{};
    bool changed=true,warned=false,backupWarned=false,started=false,fresh=false;
    UINT_PTR timer=0;
    int reader=-1;
    int64_t focus=0;
    unsigned available() const {
        unsigned mask=0;
        for(int i=0;i<8;++i)if(c.instance[i] && c.people[i].ready && !c.meals.busy(c.instance[i])
              && !c.remaining && !c.show.has(i))mask|=1u<<i;
        return mask;
    }
    bool save(bool final=false){
        if(!started)return true;
        if(c.hasGardener())c.state.lastSeenUtc=std::max(c.state.lastSeenUtc,now.utc);
        checkpoint=now.ms+120000;
        if(store.save(c.state,now.day,final)){saveAt=0;warned=false;}
        else {
            saveAt=now.ms+30000;
            if(!warned)for(int i=0;i<8;++i)if(!isLeo(c.people[i].costume) &&
                ports[i].deliver({Effect::WriteError})){warned=true;break;}
        }
        return !saveAt;
    }
    bool finishSave(){
        return save(true) || save(true) || store.rescue(c.state);
    }
    void transfer(int slot,const Event& e){
        if(!e.path)return;
        auto result=Transfer::Busy;
        if(e.action==Action::ExportData)result=store.exportTo(*e.path,c.state);
        else if(!updateBusy()){
            result=store.importFrom(*e.path,c.state,now.day);
            if(result==Transfer::Imported){
                c.afterImport();++revision;
                saveAt=0;warned=false;
            }
        }
        ports[slot].deliver({Effect::TransferDone,0,int(result)});
    }
    void requestMeal(int slot,const Event& e){
        auto reject=[&](Reason reason){ports[slot].deliver({Effect::Refuse,e.id,int(reason)});};
        if(!c.people[slot].awake || !c.instance[slot] || c.remaining || c.show.has(slot) ||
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
        unsigned leftGuests=0;
        for(int k=1;k<n;++k)
            if(c.people[group[k]].x<e.status.x)leftGuests|=1u<<k;
        for(int k=0;k<n;++k){
            const int j=group[k];
            if(!ports[j].deliver({Effect::Begin,result.id,int(e.id),e.recipe,n,k,e.food,{},leftGuests,result.before})){
                c.meals.cancel(result.id);
                for(int l=0;l<k;++l)ports[group[l]].deliver({Effect::Stop,result.id});
                return;
            }
        }
    }
    void process(int i,const Event& e){
        const int costume=c.people[i].costume;
        if(e.action==Action::Flush)return;
        if(e.action==Action::Presence){
            if(isLeo(costume) && !isLeo(e.status.costume))return;
            c.update(i,e.status);changed=true;
            if(isLeo(e.status.costume))return;
        }
        if(isLeo(costume)){
            // Leo may request or acknowledge only his own hug. In particular,
            // a guest-only desktop still cannot initialize the companion save.
            const bool request=e.action==Action::Play && e.value==int(play::Mode::Hug);
            const bool reply=e.action==Action::Response && c.show.mode==play::Mode::Hug && c.show.has(i);
            if(!started || (!request && !reply))return;
        }
        // Opening only Leo must not count as Emma's first visit, consume
        // today's surprise, or replace her last-seen time on disk.
        if(!started){
            started=true;
            c.start(now,unsigned(GetTickCount64()^GetCurrentProcessId()),fresh);
            if(c.dirty && save()){
                snapshot=std::make_shared<const State>(c.state);
                c.dirty=false;
            }
        }
        switch(e.action){
        case Action::Presence:break;
        case Action::Feed: requestMeal(i,e);break;
        case Action::Swallow:{
            auto r=c.meals.bite(c.state,e.id,c.instance[i],e.value,now.day);
            if(r.accepted)c.dirty=true;
            if(r.completed && r.gain)ports[i].deliver({Effect::Praise,e.id,r.gain,r.up?1:0});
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
        case Action::Focus:
            if(e.value || (c.remaining && e.id==c.session.id)){
                // Ready may have arrived in this batch. A gift not yet sent
                // to the window cannot have been displayed.
                c.focus(i,e.value!=0,e.recipe?e.recipe:25,false,sent.started);changed=true;
            }
            break;
        case Action::Rest:c.focus(i,true,5,true,sent.started);changed=true;break;
        case Action::Antics:
            c.state.allowSlacking=!c.state.allowSlacking;c.dirty=true;
            if(!c.state.allowSlacking)c.backToWork(false);
            break;
        case Action::Pause:case Action::Extend:case Action::Lesson:case Action::Catch:
            if(!c.remaining || c.session.id!=e.id)break;
            if(e.action==Action::Pause)c.session.paused=e.value!=0;
            else if(e.action==Action::Extend)c.extend();
            else if(e.action==Action::Lesson)c.switchLesson(i,e.value);
            else if(c.session.slacker==i)c.backToWork(true);
            changed=true;break;
        case Action::Care:case Action::Social:c.toggle(e.action==Action::Care);break;
        case Action::Play:
            if(int why=c.request(i,play::Mode(e.value),e.ids,e.status))
                ports[i].deliver({Effect::PlayRefused,e.id,why});
            break;
        case Action::Response:c.respond(i,e.id,Reply(e.value),e.ids,e.status);break;
        case Action::ExportData:case Action::ImportData:transfer(i,e);break;
        case Action::Flush:break; // Acknowledge all closing windows together after this batch.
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
            // A window can go away between readiness and delivery. Release
            // the surviving participant without waiting for the next timer.
            if(sent.id && !c.show.id){sendEncounter(sent,Effect::End);sent={};}
            changed=true;
        }else if(sent.handoffMs!=c.show.handoffMs){
            sent=c.show;
            sendEncounter(sent,Effect::Handoff);
        }
        if(c.dirty || !snapshot){
            snapshot=std::make_shared<const State>(c.state);
            if(started && !saveAt)saveAt=now.ms+1000;
            c.dirty=false;changed=true;
        }
        if(changed || c.changedStudy || reader!=c.reader || bool(focus)!=bool(c.remaining)){
            auto v=std::make_shared<View>();
            v->finishing=c.finishedReader>=0;v->session=c.session;c.changedStudy=false;
            v->state=snapshot;v->revision=revision;v->ids=c.instance;v->people=c.people;v->available=available();
            v->reserved=c.meals.reserved();v->playBusy=c.busy();
            v->focusBaseMs=c.state.totalFocusMs;
            v->day=now.day;v->at=now.ms;v->remaining=focus=c.remaining;v->reader=reader=c.reader;
            for(int i=0;i<8;++i)if(c.instance[i])ports[i].publish(v);
            changed=false;
        }
        if(!started)return;
        int speaker=c.hungerSpeaker();
        if(speaker>=0)ports[speaker].deliver({Effect::Hunger});
        if(c.finishedReader>=0){
            ports[c.finishedReader].deliver({Effect::Finished});
            c.finishedReader=-1;
        }
        if((saveAt && saveAt<=now.ms) || now.ms>=checkpoint)save();
        if(!store.backupFailed)backupWarned=false;
        else if(!backupWarned)for(int i=0;i<8;++i)if(!isLeo(c.people[i].costume) &&
            ports[i].deliver({Effect::BackupError})){backupWarned=true;break;}
        auto due=std::min(now.ms+30000,checkpoint);
        if(saveAt)due=std::min(due,saveAt);
        if(c.show.id)due=std::min(due,c.show.until);
        if(c.reader>=0 && !c.session.paused)due=std::min(due,now.ms+c.wakeIn());
        if(timer)KillTimer(nullptr,timer);
        timer=SetTimer(nullptr,0,UINT(std::max<int64_t>(10,due-now.ms)),nullptr);
    }
    void advance(){auto t=clockPoint();changed|=now.day!=t.day;now=t;c.step(t,false);}
public:
    std::array<Port,8> ports;
    bool recovered()const{return store.recovered;}
    bool updateBusy()const{return c.remaining || !c.meals.empty() || c.show.id || c.pendingGift();}
    bool canNotify(unsigned slot)const{return c.instance[slot] && c.people[slot].free;}
    int costume(unsigned slot)const{return c.people[slot].costume;}
    bool cleanSave()const{return !saveAt;}
    bool checkpointUpgrade(){return save();}
    Load open(const std::wstring& root){
        auto result=store.open(root,c.state);
        if(result==Load::Loaded || result==Load::Fresh){
            for(auto& port:ports)port.profile=root;
            now=clockPoint();checkpoint=now.ms+120000;
            fresh=result==Load::Fresh;
        }
        return result;
    }
    void join(unsigned slot,HWND h){
        ports[slot].window=h;
        c.join(slot,++serial,{});
        changed=true;
    }
    void leave(unsigned slot){
        pump();
        if(!isLeo(c.people[slot].costume))c.state.lastSeenUtc=std::max(c.state.lastSeenUtc,now.utc);
        c.leave(slot);ports[slot].window=nullptr;changed=true;publish();
    }
    void pump(){
        advance();
        // Drain one consistent batch, then process in input order. A lower
        // window number must never win the last serving or daily bonus.
        std::array<std::vector<Event>,8> batch;
        {
            std::array<std::unique_lock<std::mutex>,8> locks;
            for(int i=0;i<8;++i)if(c.instance[i]){
                locks[i]=std::unique_lock<std::mutex>(ports[i].lock);
                batch[i].swap(ports[i].incomingEvents);
            }
        }
        size_t next[8]{};
        bool flush=false;
        for(;;){
            int first=-1;
            for(int i=0;i<8;++i)if(next[i]<batch[i].size() &&
                (first<0 || batch[i][next[i]].order<batch[first][next[first]].order))first=i;
            if(first<0)break;
            const auto& event=batch[first][next[first]++];
            flush|=event.action==Action::Flush;
            process(first,event);
        }
        // Only offer automatic activities once user commands have claimed
        // their places. The clock already advanced before the batch.
        c.step(now);
        if(flush){
            finishSave();
            for(auto& events:batch)for(auto& e:events)
                if(e.action==Action::Flush)SetEvent(e.signal.get());
        }
        publish();
    }
    bool close(){
        if(timer){KillTimer(nullptr,timer);timer=0;}
        now=clockPoint();
        return finishSave();
    }
};
}
