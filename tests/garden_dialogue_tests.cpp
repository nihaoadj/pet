#include "../src/garden/dialogue.h"
#include <cassert>
#include <cstdio>

using namespace garden;
using namespace garden::dialogue;

static void readable(const std::wstring& text){
    size_t n=text.find(L'\n');
    assert(!text.empty() && std::min(n,text.size())<=16);
    if(n!=text.npos)assert(text.size()-n-1<=16 && text.find(L'\n',n+1)==text.npos);
}
static void verify(const Turn& t){
    readable(t.text);
    assert(std::wstring(t.first.label)!=t.second.label && std::wstring(t.first.text)!=t.second.text);
    for(const auto& reply:{t.first,t.second}){
        assert(wcslen(reply.label)<=7);
        readable(reply.text);
        for(auto scene:{t.motion,reply.motion})assert(scene!=Scene::Walk && scene!=Scene::Run);
    }
}
int main(){
    companion::State state;
    Context c{state,20000,20,100};
    Conversation voice(17);
    for(int i=0;i<24;++i)verify(timeOfDay(i));
    for(auto& t:topics)verify(t);
    for(auto f:{Feeling::Happy,Feeling::Quiet,Feeling::Tired})verify(checkIn(f));
    for(size_t i=0;i<std::size(treats);++i)verify(duringMeal(Food(i)));
    for(int i=0;i<=study::None;++i){c.lesson=study::Mode(i);verify(duringFocus(c));}
    assert(voice.open(c).text==timeOfDay(c.hour).text);
    voice.answer(Feeling::Tired,c.now,c.day);
    c.now+=44;
    auto check=checkIn(Feeling::Tired).text;
    assert(voice.open(c).text!=check);
    c.now+=1;c.focus=true;c.paused=true;
    assert(voice.open(c).text==duringFocus(c).text);
    assert(voice.open(c).text!=duringFocus(c).text);
    c.paused=false;c.focus=false;
    c.meal=Food::MilkTea;
    assert(voice.open(c).text==duringMeal(c.meal).text);
    assert(voice.open(c).text!=duringMeal(c.meal).text);
    c.meal=Food::Count;
    for(int i=0;i<3;++i){
        c.touch=i;
        auto line=voice.open(c);
        const auto& pool=touch::recall[i];
        assert(std::find(std::begin(pool),std::end(pool),line.text)!=std::end(pool));verify(line);
    }
    c.touch=-1;
    assert(voice.open(c).text==check && voice.open(c).text!=check);
    voice.answer(Feeling::Tired,c.now,c.day);
    c.now+=1201;
    assert(voice.open(c).text!=check);
    voice.answer(Feeling::Tired,c.now,c.day);
    c.now+=50;++c.day;
    assert(voice.open(c).text!=check);
    using companion::Kind;
    state.record(c.day-1,Kind::Meal,1,int(Food::Cake),32);
    state.record(c.day,Kind::Meal,2,int(Food::MilkTea),0); // a legacy sweet
    state.record(c.day,Kind::Touch,2,touch::Hand);
    auto memory=voice.open(c);
    verify(memory);
    assert(memory.text.find(L"昨天")!=memory.text.npos && memory.text.find(L"芒果蛋糕")!=memory.text.npos);
    assert(voice.open(c).text!=memory.text);
    state.record(c.day,Kind::Focus,2,180);
    c.now+=600;
    assert(voice.open(c).text.find(L"180")!=memory.text.npos);
    state.satiety=8;
    c.reserved=true;
    assert(voice.open(c).text.find(L"肚子")==memory.text.npos);
    c.reserved=false;
    auto hungry=voice.open(c);verify(hungry);
    assert(hungry.text.find(L"肚子")!=memory.text.npos && voice.open(c).text!=hungry.text);
    std::array<std::wstring,4> last{};
    for(int i=0;i<1000;++i){
        c.pace=Pace(i%3-1);
        auto next=voice.open(c,true);
        assert(std::find(last.begin(),last.end(),next.text)==last.end());
        last[i%last.size()]=next.text;
    }
    assert(state.xp==0 && state.totalTouches==0 && state.satiety==8 && state.days.size()==2);
    puts("PASS: chat branches, single follow-up, day and timeout, real memories, priorities and variety");
}
