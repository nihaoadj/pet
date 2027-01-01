#pragma once
#include "../pet.h"
#include "../drag.h"
#include "locomotion.h"
#include "feeding.h"
#include "study.h"
#include "touch.h"
#include "guide.h"
#include "play_types.h"
#include <array>
#include <iterator>

namespace garden {
enum class Scene {
    Idle, Still, Nod, Puzzled, Beckon, Photo, Forward, Kiss, Call, Mourn, Cheer, Think, Shy, Bow,
    Sparkler, Lantern, Dance, Toolbox, Walk, Run, Jump, Wave, Sleep, Read, Gift,
    Lookout, Carry, Toss, Slide, Land, KittyEntry, WilisBloom, Offer, Eat, Withdraw, Present, Accept, Retract, Stretch, Yawn,
    ChuqingEntry, ChuqingBreeze, ChuqingChase, IdolEntry, IdolBloom,
    NymphEntry, NymphSwing, NymphWard, TulipEntry
};
constexpr bool nymphGesture(Scene s) {return s==Scene::NymphSwing || s==Scene::NymphWard;}
constexpr bool nymphScene(Scene s) {return s==Scene::NymphEntry || nymphGesture(s);}
constexpr bool idolScene(Scene s) {
    return s==Scene::IdolEntry || s==Scene::IdolBloom;
}
constexpr bool chuqingGesture(Scene s) {
    return s==Scene::ChuqingBreeze || s==Scene::ChuqingChase;
}
constexpr bool costumeScene(Scene s) {
    return s==Scene::KittyEntry || s==Scene::WilisBloom || s==Scene::ChuqingEntry || chuqingGesture(s) ||
           idolScene(s) || nymphScene(s) || s==Scene::TulipEntry;
}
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

constexpr int personalityCount=16;
static_assert(choices[personalityCount-1].scene==Scene::Lantern && choices[personalityCount].scene==Scene::Toolbox);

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
    case Scene::KittyEntry: return 9.42;
    case Scene::WilisBloom: return 10.4;
    case Scene::NymphEntry: return 8.6;
    case Scene::NymphSwing: return 18.8;
    case Scene::NymphWard: return 5.8;
    case Scene::TulipEntry: return 15.0;
    case Scene::ChuqingEntry: return 17.6;
    case Scene::ChuqingBreeze: return 5.8;
    case Scene::ChuqingChase: return 17.6;
    case Scene::IdolEntry: return 13.6;
    case Scene::IdolBloom: return 19.2;
    case Scene::Stretch: return 3.12;
    case Scene::Yawn: return 3.6;
    case Scene::Retract: return .92;
    case Scene::Accept: return feeding::acceptTime;
    case Scene::Withdraw: return feeding::retreat;
    default: return 0;
    }
}
enum class RestPose { Standing, Seated, Desk };
constexpr double settleTime(RestPose p){
    return p==RestPose::Desk?2.55:p==RestPose::Seated?1.64:.93;
}
struct Frame {
    Pose pose;
    Scene scene=Scene::Idle;
    bool studying=false;
    float strideScale=1;
    feeding::Serving serving{};
    bool focused=false,live=false;
    study::Pose studyPose{};
    RestPose restPose=RestPose::Standing;
    touch::Sample reaction{};
    play::Pose playPose{};
    GuidedStep guided{};
    bool feedingNow() const {return scene==Scene::Offer || scene==Scene::Eat || scene==Scene::Withdraw ||
        scene==Scene::Present || scene==Scene::Accept || scene==Scene::Retract;}
    feeding::Motion meal() const {
        if(scene==Scene::Retract){
            auto m=feeding::present(1.5f,false,false);
            m.serve=1-feeding::ease(float(pose.age)/.58f);
            m.size=m.amount=m.hold=m.reach=1-feeding::ease(float(pose.age)/float(duration(scene)));
            return m;
        }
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
    bool leo=false;
    std::array<Scene,3> recent{};
    double rest,remaining=0;
    RestPose restPose=RestPose::Standing;
    bool rested=false,waking=false,restRequested=false;
    float strideScale=1;
    unsigned lines[3]{};
    double random() {
        seed=1664525u*seed+1013904223u;
        return (seed>>8)/16777216.;
    }
    // Called only at the end of an idle period. A bounded weighted draw
    // keeps every eligible gesture possible without retries or allocations.
    Scene choose() {
        // Leo has a much longer idle performance. Do not interrupt it with
        // Emma's emotes, props or entrances, even with auto activity enabled.
        if(leo)return recent[0]==Scene::Nod?Scene::Walk:
            recent[0]==Scene::Walk?Scene::Nod:random()<.65?Scene::Nod:Scene::Walk;
        // Reserve full entrances for a skin change or explicit replay.
        const Scene gestures[]{nymph?Scene::NymphWard:Scene::ChuqingBreeze,
                               nymph?Scene::NymphSwing:Scene::ChuqingChase};
        constexpr unsigned gestureWeights[]{4,2};
        unsigned weights[std::size(choices)+std::size(gestures)]{};
        auto recentScene=[&](Scene s){return std::find(recent.begin(),recent.end(),s)!=recent.end();};
        unsigned total=0;
        for(size_t i=0;i<std::size(choices);++i) {
            const auto& option=choices[i];
            if(option.scene==Scene::Idle || option.scene==Scene::Still || recentScene(option.scene))continue;
            weights[i]=unsigned(9+(2*activity-7)*int(option.pace));
            total+=weights[i];
        }
        if(chuqing || nymph)for(size_t i=0;i<std::size(gestures);++i) {
            if(recentScene(gestures[i]))continue;
            weights[std::size(choices)+i]=gestureWeights[i];
            total+=gestureWeights[i];
        }
        unsigned pick=unsigned(random()*total);
        for(size_t i=0;i<std::size(weights);++i) {
            if(pick<weights[i]) {
                if(i>=std::size(choices))return gestures[i-std::size(choices)];
                auto s=choices[i].scene;
                return blueFlowers && s==Scene::Dance?Scene::WilisBloom:s;
            }
            pick-=weights[i];
        }
        return Scene::Idle;
    }
    void finish() {
        play(restRequested?Scene::Sleep:status==Status::Working?Scene::Read:Scene::Idle);
    }
public:
    Pet pet;
    feeding::Serving serving{};
    bool blueFlowers=false,chuqing=false,nymph=false,focused=false;
    study::Player student;
    bool groupStudy=false;
    Scene scene=Scene::Idle;
    Status status=Status::Idle;
    explicit Garden(unsigned id,unsigned slot=0)
        :activity(levels[slot%std::size(levels)]),seed(id+0x9e3779b9u*slot),pet(seed^0x85ebca6bu) {
        // Offset idle breathing separately from the elapsed action time.
        pet.pose.time=random()*9;
        rest=1.15+.51*(7-activity)+.9*random();
    }
    void useLeo(){leo=true;play(Scene::Idle);}
    bool isLeo() const {return leo;}
    Pace pace() const {return activity<=2?Pace::Quiet:activity>=5?Pace::Lively:Pace::Normal;}
    const wchar_t* temperament() const {
        return pace()==Pace::Quiet?L"安静":pace()==Pace::Lively?L"活泼":L"悠闲";
    }
    Frame frame() const { return {pet.pose,scene,(focused || status==Status::Working) && scene==Scene::Read,strideScale,serving,focused,false,student.p,restPose}; }
    // Carry, toss and landing temporarily own the pose, not the wake state.
    bool asleep()const{return restRequested || scene==Scene::Sleep;}
    void toggleRest(){
        if(restRequested && scene!=Scene::Sleep){restRequested=false;return;}
        if(scene==Scene::Sleep){
            pet.pose.age=std::min(pet.pose.age,settleTime(restPose));
            restRequested=false;waking=true;
            return;
        }
        int pick=int(random()*(rested?2:3));
        if(rested && pick>=int(restPose))++pick;
        restPose=RestPose(pick);rested=true;restRequested=true;
        play(Scene::Sleep);
    }
    bool flying() const { return scene==Scene::Toss || scene==Scene::Slide; }
    bool occupied() const { return flying() || scene==Scene::Carry || asleep() ||
        scene==Scene::Still || scene==Scene::Offer || scene==Scene::Eat || scene==Scene::Withdraw ||
        scene==Scene::Present || scene==Scene::Accept || scene==Scene::Retract; }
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
        if(restRequested && next!=Scene::Sleep && next!=Scene::Carry)return;
        waking=false;
        strideScale=1;
        scene=next;
        // Manual gestures are always honored, but the automatic picker
        // remembers them too. Landing and sleeping never evict a gesture.
        auto remembered=next==Scene::WilisBloom?Scene::Dance:next;
        if((chuqingGesture(remembered) || nymphGesture(remembered) || (remembered>=Scene::Nod && remembered<=Scene::Lookout &&
           remembered!=Scene::Sleep)) && remembered!=recent[0])
            recent={remembered,recent[0],recent[1]};
        Action action=Action::Idle;
        switch (next) {
        case Scene::Idle: rest=leo?24+16*random():(10.5-activity)*(.72+.56*random()); break;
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
    // A deliberate tap draws only from the two menu tabs. Keep the draw
    // independent of automatic timing but share the last three performances.
    Scene centerAction(unsigned roll) const {
        const bool daily=(roll&1)!=0;
        const size_t first=daily?personalityCount:0;
        const size_t last=daily?std::size(choices):personalityCount;
        Scene pool[std::size(choices)]{};
        unsigned count=0;
        for(size_t j=first;j<last;++j){
            const Scene s=choices[j].scene;
            if(s==Scene::Idle || s==Scene::Still)continue;
            // A tap never moves the target out from under the next click.
            if(s==Scene::Walk || s==Scene::Run)continue;
            if(std::find(recent.begin(),recent.end(),s)!=recent.end())continue;
            pool[count++]=s;
        }
        return count?pool[(roll>>1)%count]:Scene::Wave;
    }
    void perform(Scene next,const Area& a,int size) {
        if(restRequested)return;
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
    void notify(Status next,double validFor=1800) {
        status=next;
        remaining=next==Status::Working ? validFor : next==Status::Done ? std::min(5.,validFor) : 0;
        if (!occupied()) play(next==Status::Working?Scene::Read:next==Status::Done?Scene::Gift:Scene::Idle);
    }
    int rate() const {
        if (flying() || scene==Scene::Carry || scene==Scene::Jump) return Pet::motionFps;
        if (scene==Scene::Idle) return 30;
        if(scene==Scene::Sleep)return waking || pet.pose.age<settleTime(restPose)?60:12;
        if(scene==Scene::Read && focused && student.p.active){
            const auto& p=student.p;
            if(pet.pose.age<1 || p.open<1 || p.finish>0 || p.startle>0 || (p.sit>0 && p.sit<1))return 60;
            if(p.paused && !student.diary)return 12;
            if(groupStudy && p.mode!=study::Book && p.mode!=study::Cards)return 30;
            return p.fast()?60:30;
        }
        if (scene==Scene::Read && pet.pose.age>1. && (focused || status==Status::Working)) return 30;
        if (scene==Scene::Eat && frame().meal().resting) return 30;
        if (scene==Scene::Offer && pet.pose.age>.6 && !serving.selected) return 30;
        if (scene==Scene::Present && pet.pose.age>1.5) return 30;
        if (scene==Scene::Still) return 0;
        return 120;
    }
    void tick(double dt,const Area& a,int size,double dx,double dy) {
        dt=std::clamp(dt,0.,.2);
        if(focused && scene==Scene::Read)student.tick(float(dt));
        if (remaining>0 && (remaining-=dt)<=0) notify(Status::Idle);
        if(scene==Scene::Sleep){
            double age=pet.pose.age;
            pet.advancePose(dt,dx,dy);
            // Run the same joint track backwards, including a mid-reach wake.
            double pace=restPose==RestPose::Standing?1.42:1.12+.54*std::clamp((age-1.)/.45,0.,1.);
            pet.pose.age=waking?age-pace*dt:std::min(age+dt,settleTime(restPose));
            if(waking && pet.pose.age<=0)finish();
            return;
        }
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

