#pragma once
#include "costume.h"
#include "menu.h"
#include <algorithm>
#include <bitset>
#include <cstdint>
#include <string>
#include <vector>

namespace garden::companion {
enum class Kind {Meal,Touch,Focus,Reunion,Care,Social,Gift,ReunionGift,Play,Milestone,Theatre};
// Non-cake meals were always written with recipe zero. Distinguish the
// new drink from legacy sweets without renumbering the other seven foods.
constexpr int milkTeaRecipe=1;
struct Entry {
    Kind kind;
    int detail,recipe;
    std::vector<int> costumes;
    unsigned count=1;
};
struct Day {
    int day;
    std::vector<Entry> entries;
};

// Owned by Desktop. Only completed facts and earned progress cross restarts.
struct State {
    std::wstring level=L"1";
    int xp=0,satiety=60,firstDay=0;
    uint64_t drainMs=0,totalMeals=0,totalFocus=0,totalTouches=0;
    uint64_t totalFocusMs=0;
    int milestone=0; // Highest delivered gift, independent of the rolling diary.
    void addFocusTime(uint64_t elapsed){
        totalFocusMs+=std::min(elapsed,UINT64_MAX-totalFocusMs);
    }
    Food favored=Food::Strawberry;
    int recipe=0,favoredRecipe=32;
    std::bitset<125> favorites;
    bool care=true,social=true,allowSlacking=true;
    int lastMinutes=25,focusCarry=0;
    int lastGiftDay=0,careDay=0,careCount=0,touchDay=0,touchCount=0;
    int64_t lastGiftUtc=0,lastSeenUtc=0,lastCareUtc=0,lastSocialUtc=0;
    std::vector<Day> days;

    bool likes(Food item,int mix=0) const {
        return item==favored || (item==Food::Cake && mix==favoredRecipe);
    }
    bool advance(uint64_t activeMs) {
        // Existing saves measure a point in 450000 ticks. Keep the fraction
        // across upgrades and advance three ticks per awake millisecond.
        constexpr uint64_t interval=150000;
        drainMs+=3*(activeMs%interval);
        auto elapsed=activeMs/interval+drainMs/(3*interval);
        int spent=int(std::min<uint64_t>(elapsed,satiety));
        drainMs%=3*interval;
        satiety-=spent;
        return spent!=0;
    }
    bool add(int points) {
        if(points<=0)return false;
        unsigned value=unsigned(xp)+unsigned(points);
        xp=int(value%100);
        unsigned carry=value/100;
        if(!carry)return false;
        for(auto i=level.rbegin();i!=level.rend()&&carry;++i) {
            carry+=*i-L'0';
            *i=wchar_t(L'0'+carry%10);
            carry/=10;
        }
        if(carry)level.insert(0,std::to_wstring(carry));
        return true;
    }
    // Groups repeat occurrences without losing the dish or the set of participants.
    void remember(int date,Entry item) {
        auto it=std::lower_bound(days.begin(),days.end(),date,
            [](const Day& d,int key){return d.day>key;});
        if(it==days.end() || it->day!=date) {
            if(days.size()==30 && it==days.end())return;
            it=days.insert(it,Day{date,{}});
            if(days.size()>30)days.pop_back();
        }
        auto& entries=it->entries;
        auto old=std::find_if(entries.begin(),entries.end(),[&](const Entry& e){
            return e.kind==item.kind && e.detail==item.detail &&
                   e.recipe==item.recipe && e.costumes==item.costumes;
        });
        if(old!=entries.end()) {
            ++old->count;
            std::rotate(entries.begin(),old,old+1);
        } else entries.insert(entries.begin(),std::move(item));
    }
    void record(int date,Kind kind,int costume,int detail=0,int mix=0,int otherCostume=-1) {
        Entry event{kind,detail,mix,{costume}};
        if(otherCostume>=0)event.costumes.push_back(otherCostume);
        remember(date,std::move(event));
    }
    int touch(int date,int part,int costume) {
        if(date>touchDay){touchDay=date;touchCount=0;}
        constexpr int rewards[]{6,3,1};
        int points=date==touchDay&&touchCount<3?rewards[touchCount++]:0;
        ++totalTouches;
        record(date,Kind::Touch,costume,part);
        add(points);
        return points;
    }
    int focus(int date,int costume,int minutes=25) {
        ++totalFocus;
        record(date,Kind::Focus,costume,minutes);
        const int scaled=minutes*18+focusCarry;
        focusCarry=scaled%25;
        add(scaled/25);
        return scaled/25;
    }
};

struct Person {uint64_t instance; int costume;};
enum class Reason {Ok,Busy};
struct Start {uint64_t id=0; Reason reason=Reason::Busy; Appetite before=Appetite::Normal;};
struct Receipt {bool accepted=false,completed=false,up=false; int gain=0;};

// An equal share can contain multiple bites. Keep its denominator fixed even
// when someone leaves, releasing just their unconsumed reservation.
class Meals {
    struct Portion {
        Person person;
        uint64_t seen=0;
        int left;
    };
    struct Meal {
        uint64_t id;
        Food food;
        int recipe,bites,budget,points;
        std::vector<Portion> portions;
        int consumed=0,left=0;
        int credit(int units) const {
            return budget*units/(bites*int(portions.size()));
        }
    };
    std::vector<Meal> current;
    uint64_t next=1;
public:
    int reserved() const {
        int sum=0;
        for(const auto& m:current)sum+=m.credit(m.consumed+m.left)-m.credit(m.consumed);
        return sum;
    }
    bool empty() const {return current.empty();}
    bool busy(uint64_t instance) const {
        for(const auto& m:current)for(const auto& p:m.portions)
            if(p.left && p.person.instance==instance)return true;
        return false;
    }
    bool active(uint64_t id) const {
        return std::any_of(current.begin(),current.end(),[&](const Meal& m){return m.id==id;});
    }
    Start begin(const State& state,Food food,int recipe,int bites,const std::vector<Person>& who) {
        if(who.empty()||who.size()>8||unsigned(food)>=std::size(treats)||
           unsigned(recipe)>=125||bites<1||bites>64)return {};
        for(auto i=who.begin();i!=who.end();++i) {
            if(busy(i->instance)||int(costumeFrom(i->costume))!=i->costume)return {};
            for(auto j=who.begin();j!=i;++j)if(j->instance==i->instance)return {};
        }
        // Reserve only the available nutrition. A full gardener can still
        // join the meal, finish her portion and share the same diary entry.
        const int occupied=state.satiety+reserved();
        const auto value=mealValue(food,state.likes(food,recipe),occupied);
        Meal m{next++,food,food==Food::Cake?recipe:0,bites,value.nutrition,value.affection,{}};
        m.left=bites*int(who.size());
        for(auto p:who)m.portions.push_back({p,0,bites});
        current.push_back(std::move(m));
        return {current.back().id,Reason::Ok,appetite(occupied)};
    }
    Receipt bite(State& state,uint64_t id,uint64_t instance,int index,int date) {
        for(auto i=current.begin();i!=current.end();++i) {
            auto& m=*i;
            if(m.id!=id)continue;
            if(index<1||index>m.bites)return {};
            uint64_t bit=uint64_t(1)<<(index-1);
            for(auto& p:m.portions) {
                if(p.person.instance!=instance||!p.left||(p.seen&bit))continue;
                p.seen|=bit;
                --p.left;
                --m.left;
                state.satiety+=m.credit(m.consumed+1)-m.credit(m.consumed);
                ++m.consumed;
                Receipt result{true};
                if(m.left)return result;
                if(m.consumed==m.bites*int(m.portions.size())) {
                    result.completed=true;
                    result.gain=m.points;
                    result.up=state.add(m.points);
                    ++state.totalMeals;
                    Entry entry{Kind::Meal,int(m.food),m.food==Food::MilkTea?milkTeaRecipe:m.recipe,{}};
                    for(const auto& part:m.portions)entry.costumes.push_back(part.person.costume);
                    state.remember(date,std::move(entry));
                }
                current.erase(i);
                return result;
            }
        }
        return {};
    }
    void leave(uint64_t instance,uint64_t id=0) {
        for(auto& m:current) {
            if(id && m.id!=id)continue;
            for(auto& p:m.portions)if(p.person.instance==instance) {
                m.left-=p.left;
                p.left=0;
            }
        }
        current.erase(std::remove_if(current.begin(),current.end(),
            [](const Meal& m){return !m.left;}),current.end());
    }
    void cancel(uint64_t id) {
        current.erase(std::remove_if(current.begin(),current.end(),
            [&](const Meal& m){return m.id==id;}),current.end());
    }
};
}
