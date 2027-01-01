#pragma once
#include "costume.h"
#include <algorithm>
#include <cmath>
#include <initializer_list>

namespace garden::family {
// The clip is 30 fps. The cut to the two characters is at frame 813.
// Lead into the first visible kneel, then hold the final two-shot.
constexpr float first=801, last=990, duration=(last-first)/30.f;
constexpr float field=608, padX=34, padY=34;
// Units in the 608 px reference shot per model unit. Match the desktop
// ratio even when a shot is rendered without desktop windows.
struct View {
    float emma=.86f,leo=emma*leoSize/defaultSize;
    float offsetY=0;
};
inline float frame(float seconds){return first+seconds*30.f;}
inline float seconds(float sourceFrame){return (sourceFrame-first)/30.f;}

struct Key {float at,value;};
// Shape-preserving cubic interpolation. Keep the pinned contacts flat
// and reverse at the extrema, without stopping at each guide frame.
template<class T,class Value>
inline float channel(float t,std::initializer_list<T> keys,Value get){
    const auto* a=keys.begin();
    if(t<=a->at)return get(*a);
    const auto* end=keys.end()-1;
    while(a<end && t>a[1].at)++a;
    if(a==end)return get(*end);
    auto slope=[&](const T* p){return (get(p[1])-get(*p))/(p[1].at-p->at);};
    auto tangent=[&](const T* p){
        if(p==keys.begin() || p==end)return 0.f;
        float left=slope(p-1),right=slope(p);
        return left*right>0?2*left*right/(left+right):0.f;
    };
    float dt=a[1].at-a->at,x=(t-a->at)/dt,u=1-x;
    return get(*a)+(get(a[1])-get(*a))*x*x*(3-2*x)+x*u*dt*(u*tangent(a)-x*tangent(a+1));
}
struct Motion {
    float t;
    bool reverse;
    View view;
    float track(std::initializer_list<Key> keys)const{return channel(t,keys,[](Key k){return k.value;});}
    float ease(float start,float stop)const{return track({{start,0},{stop,1}});}
    float hold(float a,float b,float c,float d)const{return ease(a,b)*(1-ease(c,d));}
    // Original pixels relative to (242,64). The shared floor includes
    // the slight foreshortening of each actor's rear foot in the clip.
    float emmaX,emmaY,emmaZ,leoX,leoY,leoYaw,kneel,close,settle;
    explicit Motion(float age,bool fromRight=false,View camera={}):t(frame(age)),reverse(fromRight),view(camera){
        kneel=track({{803,0},{812,.52f},{817,.80f},{826,1},{850,.94f},{878,.91f},
                     {912,.93f},{943,.94f},{950,.89f},{958,.44f},{966,.09f},{973,0}});
        close=hold(855,876,936,958);
        settle=hold(868,884,939,952);
        leoX=track({{802,373},{818,380},{832,399},{854,401},{875,395},{890,386},
                    {924,385},{949,380},{963,371},{978,373}});
        leoY=246+105*kneel;
        leoYaw=track({{801,-74},{824,-81},{855,-83},{877,-78},{897,-76},{941,-76},
                      {955,-79},{976,-75}});
        emmaX=track({{802,111},{833,109},{841,126},{846,159},{850,194},{854,238},{859,268},
                     {868,277},{874,282},{889,270},{906,267},{937,265},{946,263},{951,250},
                     {957,219},{963,175},{968,144},{977,136},{987,132}});
        emmaY=track({{804,284},{837,284},{844,294},{850,287},{854,282},{863,287},
                     {875,289},{891,299},{918,298},{940,299},{952,301},{959,306},
                     {968,293},{980,284}});
        emmaZ=track({{802,5},{846,5},{858,19},{874,44},{913,45},{939,44},{955,18},{972,4}});
    }
};
}
