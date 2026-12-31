#pragma once
#include "window.h"
#include "roster.h"
#include "update_package.h"
#include <string_view>

namespace garden::updates {
// Only named, self-contained animations are eligible. Feeding, sleep,
// focus, drag and locomotion must not alter the desktop during a greeting.
struct Demo {
    Feature kind=Feature::General;
    int costume=-1;
    Scene scene=Scene::Idle;
    constexpr bool enabled()const{return scene!=Scene::Idle;}
};
constexpr Demo resolve(std::string_view tag){
    if(tag.substr(0,5)=="skin:"){
        auto name=tag.substr(5);
#define GARDEN_VISITOR(id) if(name==#id)return {Feature::Skin,int(Costume::id),Scene::Wave}
        GARDEN_VISITOR(Classic);GARDEN_VISITOR(Idol);GARDEN_VISITOR(Nymph);
        GARDEN_VISITOR(Kitty);GARDEN_VISITOR(Wilis);GARDEN_VISITOR(Chuqing);GARDEN_VISITOR(Tulip);
#undef GARDEN_VISITOR
    }
    if(tag.substr(0,7)=="action:"){
        auto name=tag.substr(7);
#define GARDEN_GESTURE(id) if(name==#id)return {Feature::Action,-1,Scene::id}
        GARDEN_GESTURE(Nod);GARDEN_GESTURE(Puzzled);GARDEN_GESTURE(Beckon);
        GARDEN_GESTURE(Photo);GARDEN_GESTURE(Forward);GARDEN_GESTURE(Kiss);
        GARDEN_GESTURE(Call);GARDEN_GESTURE(Mourn);GARDEN_GESTURE(Cheer);
        GARDEN_GESTURE(Think);GARDEN_GESTURE(Shy);GARDEN_GESTURE(Bow);
        GARDEN_GESTURE(Sparkler);GARDEN_GESTURE(Lantern);GARDEN_GESTURE(Dance);
        GARDEN_GESTURE(Toolbox);GARDEN_GESTURE(Wave);GARDEN_GESTURE(Read);
        GARDEN_GESTURE(Gift);GARDEN_GESTURE(Lookout);GARDEN_GESTURE(Stretch);GARDEN_GESTURE(Yawn);
#undef GARDEN_GESTURE
#define GARDEN_SPECIAL(id,skin) if(name==#id)return {Feature::Action,int(Costume::skin),Scene::id}
        GARDEN_SPECIAL(IdolBloom,Idol);GARDEN_SPECIAL(NymphSwing,Nymph);GARDEN_SPECIAL(NymphWard,Nymph);
        GARDEN_SPECIAL(ChuqingBreeze,Chuqing);GARDEN_SPECIAL(ChuqingChase,Chuqing);
        GARDEN_SPECIAL(WilisBloom,Wilis);GARDEN_SPECIAL(KittyEntry,Kitty);GARDEN_SPECIAL(TulipEntry,Tulip);
        GARDEN_SPECIAL(IdolEntry,Idol);GARDEN_SPECIAL(NymphEntry,Nymph);GARDEN_SPECIAL(ChuqingEntry,Chuqing);
#undef GARDEN_SPECIAL
    }
    return {};
}
static_assert(std::string_view(GARDEN_SHOWCASE)=="general" || resolve(GARDEN_SHOWCASE).enabled(),
              "Unknown -Showcase name. Check src/garden/showcase.h");

// A short-lived, click-through drawing surface using the host's frame clock.
// It has no roster slot, preferences, message pump, timer or companion port.
class Visitor {
    HWND window=nullptr;
    Surface surface;
    Garden guest{0x5eed};
    POINT pos{};
    int size=0;
    double age=0,end=0;
    Scene motion=Scene::Idle;
    static double ease(double t){
        t=std::clamp(t,0.,1.);return t*t*(3-2*t);
    }
public:
    ~Visitor(){if(window && IsWindow(window))DestroyWindow(window);}
    RECT rect()const{return {pos.x,pos.y,pos.x+size,pos.y+size};}
    int rate()const{return age<.35 || age>end-.5?60:guest.rate();}
    UINT timeout()const{return UINT((end+1)*1000);}
    void replay(){age=.35;guest.play(motion);}
    bool open(HWND owner,const Area& work,int pixels,Demo demo,const std::array<RECT,8>& occupied){
        RECT host{};
        if(!surface.artist.ready() || !GetWindowRect(owner,&host) || demo.costume<0)return false;
        size=pixels;
        pos=Roster::beside(host,work,size,occupied);
        auto bounds=rect();
        RECT intersection{};
        if(IntersectRect(&intersection,&host,&bounds) && intersection.right-intersection.left>size/3)return false;
        for(auto& other:occupied)if(IntersectRect(&intersection,&other,&bounds) &&
            intersection.right-intersection.left>size/3 && intersection.bottom-intersection.top>size/3)return false;
        window=CreateWindowExW(WS_EX_NOACTIVATE|WS_EX_TOOLWINDOW|WS_EX_TRANSPARENT|WS_EX_LAYERED,
            L"STATIC",L"Gardener.UpdateVisitor",WS_POPUP,pos.x,pos.y,size,size,owner,nullptr,GetModuleHandleW(nullptr),nullptr);
        if(!window)return false;
        auto skin=costumeFrom(demo.costume);
        surface.artist.pixelStyle(true);surface.artist.costume(skin);
        guest.pet.x=pos.x;guest.pet.y=pos.y;guest.pet.roam=false;
        guest.blueFlowers=skin==Costume::Wilis;guest.nymph=skin==Costume::Nymph;guest.chuqing=skin==Costume::Chuqing;
        motion=demo.scene;
        guest.play(motion);
        end=std::max(6.0,duration(demo.scene)+.85);
        if(!tick(0,work,255))return false;
        ShowWindow(window,SW_SHOWNOACTIVATE);
        return true;
    }
    bool tick(double dt,const Area& work,BYTE alpha){
        age+=dt;
        if(age>=end)return false;
        guest.tick(dt,work,size,0,0);
        auto f=guest.frame();f.live=true;
        double opacity=ease(age/.35)*ease((end-age)/.5);
        return surface.draw(window,size,pos,f,0,0,BYTE(std::max(1.,alpha*opacity)));
    }
};
}
