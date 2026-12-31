#pragma once
#include "../pet.h"
#include "../drag.h"
#include "locomotion.h"
#include "feeding.h"
#include <array>
#include <iterator>

namespace garden {
enum class Scene {
    Idle, Still, Nod, Puzzled, Beckon, Photo, Forward, Kiss, Call, Mourn, Cheer, Think, Shy, Bow,
    Sparkler, Lantern, Dance, Toolbox, Walk, Run, Jump, Wave, Sleep, Read, Gift,
    Lookout, Carry, Toss, Slide, Land, KittyEntry, WilisBloom, Offer, Eat, Withdraw, Present, Accept
};
enum class Status { Idle, Working, Done };
enum class Pace { Quiet=-1, Normal=0, Lively=1 };
struct Choice { Scene scene; const wchar_t* label; Pace pace=Pace::Normal; };
constexpr Choice choices[]{
    {Scene::Nod,L"同意",Pace::Quiet},{Scene::Puzzled,L"不解",Pace::Quiet},
    {Scene::Beckon,L"快回来"},{Scene::Photo,L"拍照"},{Scene::Forward,L"前进"},{Scene::Kiss,L"飞吻"},
    {Scene::Call,L"呼喊",Pace::Lively},{Scene::Mourn,L"默哀",Pace::Quiet},{Scene::Cheer,L"欢呼",Pace::Lively},
    {Scene::Jump,L"雀跃",Pace::Lively},{Scene::Think,L"思考",Pace::Quiet},{Scene::Shy,L"羞愧",Pace::Quiet},
    {Scene::Bow,L"拜年"},{Scene::Sparkler,L"燃焰火",Pace::Lively},{Scene::Dance,L"起舞",Pace::Lively},
    {Scene::Lantern,L"花灯",Pace::Quiet},{Scene::Toolbox,L"提箱转身"},{Scene::Wave,L"挥手"},
    {Scene::Walk,L"散步"},{Scene::Run,L"小跑",Pace::Lively},{Scene::Read,L"翻看手册",Pace::Quiet},
    {Scene::Gift,L"献花"},{Scene::Lookout,L"擦汗张望",Pace::Lively},
    {Scene::Idle,L"恢复待机"},{Scene::Still,L"定格展示"}
};

inline double duration(Scene s) {
    switch(s) {
    case Scene::Nod: return 1.9;
    case Scene::Puzzled: return 1.95;
    case Scene::Beckon: return 2.16;
    case Scene::Photo: return 2.35;
    case Scene::Forward: return 2.3;
    case Scene::Kiss: return 3.6;
    case Scene::Call: return 3.1;
    case Scene::Mourn: return 4.9;
    case Scene::Think: return 3.4;
    case Scene::Shy: return 3.3;
    case Scene::Bow: return 3.5;
    case Scene::Sparkler: return 4.1;
    case Scene::Lantern: return 5.1;
    case Scene::Toolbox: return 4.3;
    case Scene::Lookout: return 7.1;
    case Scene::Gift: return 3.2;
    case Scene::Read: return 5.8;
    case Scene::Wave: return 2.6;
    case Scene::Cheer: return 3.12;
    case Scene::Walk: return gait::length(false);
    case Scene::Run: return gait::length(true);
    case Scene::Jump: return 1.04;
    case Scene::Land: return .38;
    case Scene::Dance: return 5.6;
    case Scene::KittyEntry: return 5.42;
    case Scene::WilisBloom: return 10.4;
    case Scene::Accept: return feeding::acceptTime;
    case Scene::Withdraw: return feeding::retreat;
    default: return 0;
    }
}
struct Frame {
    Pose pose;
    Scene scene=Scene::Idle;
    bool studying=false;
    float strideScale=1;
    feeding::Serving serving{};
    bool focused=false;
    bool feedingNow() const {return scene==Scene::Offer || scene==Scene::Eat || scene==Scene::Withdraw ||
        scene==Scene::Present || scene==Scene::Accept;}
    feeding::Motion meal() const {
        if(scene==Scene::Present || scene==Scene::Accept)
            return feeding::present(float(pose.age),scene==Scene::Accept,serving.food==Food::Cake);
        return feeding::sample(serving,float(pose.age),scene==Scene::Eat,scene==Scene::Withdraw);
    }
    double lift() const {
        if(feedingNow())return serving.initialLift*serving.previousWeight(float(pose.age));
        auto hop=[&](double start,double end) {
            double t=std::clamp((pose.age-start)/(end-start),0.,1.);
            return 4*t*(1-t);
        };
        if(scene==Scene::Call)return .162*hop(.34,.96)+.068*hop(1.23,1.72)+.093*hop(1.99,2.47);
        if(scene==Scene::Cheer)return .154*hop(.81,1.94);
        if(scene==Scene::Dance)return .054*hop(.16,.68)+.069*hop(1.16,1.79)+.088*hop(4.35,4.96);
        return pose.jumpHeight()*.24;
    }
};

class Garden {
    // Spread the first few companions across the whole activity range.
    // Their temperament follows the saved role, independent of its skin.
    static constexpr int levels[]{4,7,0,5,2,6,1,3};
    int activity;
    unsigned seed;
    std::array<Scene,3> recent{};
    double rest,remaining=0;
    float strideScale=1;
    unsigned lines[3]{};
    double random() {
        seed=1664525u*seed+1013904223u;
        return (seed>>8)/16777216.;
    }
    // Called only at the end of an idle period. A bounded weighted draw
    // keeps every eligible gesture possible without retries or allocations.
    Scene choose() {
        unsigned weights[std::size(choices)]{};
        unsigned total=0;
        for(size_t i=0;i<std::size(choices);++i) {
            const auto& option=choices[i];
            if(option.scene==Scene::Idle || option.scene==Scene::Still ||
               std::find(recent.begin(),recent.end(),option.scene)!=recent.end())continue;
            weights[i]=unsigned(9+(2*activity-7)*int(option.pace));
            total+=weights[i];
        }
        unsigned pick=unsigned(random()*total);
        for(size_t i=0;i<std::size(choices);++i) {
            if(pick<weights[i]) {
                auto s=choices[i].scene;
                return blueFlowers && s==Scene::Dance?Scene::WilisBloom:s;
            }
            pick-=weights[i];
        }
        return Scene::Idle;
    }
    void finish() {
        play(status==Status::Working ? Scene::Read : Scene::Idle);
    }
public:
    Pet pet;
    feeding::Serving serving{};
    bool blueFlowers=false,focused=false;
    Scene scene=Scene::Idle;
    Status status=Status::Idle;
    explicit Garden(unsigned id,unsigned slot=0)
        :activity(levels[slot%std::size(levels)]),seed(id+0x9e3779b9u*slot),pet(seed^0x85ebca6bu) {
        // Offset idle breathing separately from the elapsed action time.
        pet.pose.time=random()*9;
        rest=1.15+.51*(7-activity)+.9*random();
    }
    const wchar_t* temperament() const {
        return activity<=2?L"安静":activity>=5?L"活泼":L"悠闲";
    }
    Frame frame() const { return {pet.pose,scene,(focused || status==Status::Working) && scene==Scene::Read,strideScale,serving,focused}; }
    bool flying() const { return scene==Scene::Toss || scene==Scene::Slide; }
    bool occupied() const { return flying() || scene==Scene::Carry || scene==Scene::Sleep ||
        scene==Scene::Still || scene==Scene::Offer || scene==Scene::Eat || scene==Scene::Withdraw ||
        scene==Scene::Present || scene==Scene::Accept; }
    bool canFeed() const {return !occupied() && scene!=Scene::Jump && scene!=Scene::Land;}
    bool offer() {
        if(!canFeed())return false;
        serving={};
        serving.interrupted=scene!=Scene::Idle;
        serving.initialLift=float(frame().lift());
        play(Scene::Offer);
        return true;
    }
    void select(Food food) {
        if(scene!=Scene::Offer || unsigned(food)>=std::size(treats))return;
        serving.food=food;
        serving.selected=true;
    }
    void withdraw() {
        if(scene!=Scene::Offer)return;
        serving.lead=float(pet.pose.age);
        play(Scene::Withdraw);
    }
    bool feed(float x,float y,float diameter,bool click=false) {
        if(scene!=Scene::Offer || !serving.selected)return false;
        if(!click && !feeding::hit(x,y)){withdraw();return false;}
        serving.lead=float(pet.pose.age);
        serving.dropX=x;serving.dropY=y;
        serving.diameter=diameter;
        play(Scene::Eat);
        return true;
    }
    void play(Scene next) {
        strideScale=1;
        scene=next;
        // Manual gestures are always honored, but the automatic picker
        // remembers them too. Landing and sleeping never evict a gesture.
        auto remembered=next==Scene::WilisBloom?Scene::Dance:next;
        if(remembered>=Scene::Nod && remembered<=Scene::Lookout && remembered!=Scene::Sleep && remembered!=recent[0])
            recent={remembered,recent[0],recent[1]};
        Action action=Action::Idle;
        switch (next) {
        case Scene::Idle: rest=(10.5-activity)*(.72+.56*random()); break;
        case Scene::Jump: action=Action::Jump; break;
        case Scene::Walk: action=Action::Walk; break;
        case Scene::Run: action=Action::Run; break;
        case Scene::Sleep: action=Action::Sleep; break;
        case Scene::Carry: action=Action::Carry; break;
        case Scene::Land: action=Action::Land; break;
        default: break;
        }
        pet.start(action);
    }
    void perform(Scene next,const Area& a,int size) {
        play(next);
        if (next==Scene::Run || next==Scene::Walk) {
            pet.perform(pet.pose.action,a,size);
            const bool run=next==Scene::Run;
            double needed=size*gait::travel(run,duration(next));
            double left=pet.x-a.left,right=a.right-size-pet.x;
            if(std::min(left,right)<needed)pet.pose.facing=left>right?-1:1;
            double room=pet.pose.facing<0?left:right;
            strideScale=float(std::clamp(room/needed,0.,1.));
        }
    }
    void release(Velocity v,int size) {
        pet.release(v.x,v.y,size);
        scene=pet.pose.action==Action::Toss ? Scene::Toss : Scene::Land;
    }
    const wchar_t* say() {
        static constexpr const wchar_t* idle[]{
            L"给你留了朵小雏菊。",L"今天也要晒晒太阳呀。",L"猜猜哪颗种子先醒？",L"听，叶子在沙沙响。",
            L"草莓熟啦，分你一半！",L"那只蝴蝶又来啦。",L"要一起去浇水吗？"};
        static constexpr const wchar_t* work[]{
            L"开工啦，我来记笔记。",L"小苗正在悄悄长大。",L"等一等，花还没开呢。",L"这一页我来守着。",L"让灵感多晒会儿太阳。"};
        static constexpr const wchar_t* done[]{
            L"完成啦，送你一束花！",L"可以摘果子啦！",L"辛苦啦，歇一会儿吧。",L"看，花开啦！",L"这一页写好啦。"};
        const wchar_t* const* list=status==Status::Working ? work : status==Status::Done ? done : idle;
        const unsigned count=status==Status::Idle ? unsigned(std::size(idle)) : unsigned(std::size(work));
        auto& last=lines[int(status)];
        last=(last+1+unsigned(random()*(count-1)))%count;
        return list[last];
    }
    void notify(Status next) {
        status=next;
        remaining=next==Status::Working ? 1800 : next==Status::Done ? 5 : 0;
        if (!occupied()) play(next==Status::Working?Scene::Read:next==Status::Done?Scene::Gift:Scene::Idle);
    }
    int rate() const {
        if (flying() || scene==Scene::Carry || scene==Scene::Jump) return Pet::motionFps;
        if (scene==Scene::Idle) return 30;
        if (scene==Scene::Sleep && pet.pose.age>.6) return 12;
        if (scene==Scene::Read && pet.pose.age>1. && (focused || status==Status::Working)) return 30;
        if (scene==Scene::Eat && frame().meal().resting) return 30;
        if (scene==Scene::Offer && pet.pose.age>.6 && !serving.selected) return 30;
        if (scene==Scene::Present && pet.pose.age>1.5) return 30;
        if (scene==Scene::Still) return 0;
        return 120;
    }
    void tick(double dt,const Area& a,int size,double dx,double dy) {
        dt=std::clamp(dt,0.,.2);
        if (remaining>0 && (remaining-=dt)<=0) notify(Status::Idle);
        if(scene==Scene::Offer)serving.track(float(dx),float(dy),float(dt));
        if(scene==Scene::Walk||scene==Scene::Run) {
            bool run=scene==Scene::Run;
            double age=pet.pose.age;
            pet.advancePose(dt,dx,dy);
            double step=gait::travel(run,pet.pose.age)-gait::travel(run,age);
            pet.x+=pet.pose.facing*size*step*strideScale;
            pet.constrain(a,size);
            if(pet.pose.age>=duration(scene))finish();
            return;
        }
        bool roam=pet.roam;
        pet.roam=false;
        pet.tick(dt,a,size,dx,dy);
        pet.roam=roam;
        if (flying() || scene==Scene::Jump || scene==Scene::Land) {
            if (pet.pose.action==Action::Slide) scene=Scene::Slide;
            else if (pet.pose.action==Action::Land) scene=Scene::Land;
            else if (pet.pose.action==Action::Idle) finish();
            return;
        }
        if (scene==Scene::Idle && roam && status==Status::Idle && pet.pose.age>=rest) {
            perform(choose(),a,size);
        } else if(scene==Scene::Eat) {
            if(pet.pose.age>=feeding::duration(serving.food,serving.people))finish();
        } else if (duration(scene)>0 && pet.pose.age>=duration(scene) && !frame().studying) {
            finish();
        }
    }
};
}

