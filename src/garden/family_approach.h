#pragma once
#include "family.h"
#include "locomotion.h"
#include "../pet.h"

namespace garden::family {
// Physical pixels throughout. The two desktop squares may be at different
// zoom levels. Only the shared shot uses the scale of the daughter's pet.
struct Square {
    int x=0,y=0,size=0;
    float center()const{return x+size*.5f;}
    int bottom()const{return y+size;}
};

struct Step {
    Square box;
    View view;
    int native=0,stage=0;
    float time=0,pose=0,turn=0,jog=0,stride=0,motion=0;
    bool release=false,mirror=false;
};

struct Approach {
    Square start,leo,beside,mark,stage;
    View view;
    bool mirror=false;
    float distance=0,travel=0,arrival=0;
    static constexpr float turnIn=.26f,enter=.46f,leave=.39f,finish=leave+.31f;
    // Overlap the kneel and open palms with the last strides. At most
    // the first 30 frames run early, leaving the beckon for her arrival.
    float lead()const{return std::min(1.f,travel*1.35f);}
    float end()const{return arrival+duration-lead();}
    float length()const{return end()+finish;}
    bool together(float t)const{return t>=arrival && t<end();}
    float motion(float t)const{
        // Ease into the invitation, then meet the shared shot at 1x.
        // The slope stays positive even on the shortest running route.
        float early=std::min(.34f,.42f*lead())*gait::ramp((arrival-t)/.72f);
        return std::clamp(t-arrival+lead()+early,0.f,duration);
    }

    Approach(const Area& area,Square child,Square father):start(child),leo(father){
        auto round=[](float v){return int(std::lround(v));};
        // Size the transparent surface around the actors, never zoom
        // them to fill it. The two window widths have independent DPI
        // rounding, so preserve both when their zoom settings match.
        constexpr float units=field*modelScale/canvas;
        int desired=round(start.size*units/view.emma);
        int w=std::min({desired,area.right-area.left,area.bottom-area.top});
        if(w==desired){
            constexpr float ratio=float(leoSize)/defaultSize;
            float expected=start.size*ratio;
            // Each rounded window width can be off by half a pixel.
            float fatherWidth=std::abs(leo.size-expected)<=.5f*(1+ratio)?float(leo.size):expected;
            view={start.size*units/w,fatherWidth*units/w};
        }
        float center=leo.center();
        float gap=.32f*leo.size+.23f*start.size;
        float room=gap+start.size*.5f;
        float left=center-area.left,right=area.right-center;
        mirror=start.center()>center;
        // Keep the side she is already on unless that would leave her
        // behind him or outside the work area after the release.
        if((mirror?right:left)<room && (mirror?left:right)>(mirror?right:left))
            mirror=!mirror;
        int direction=mirror?1:-1;
        auto bounded=[&](float x,float y,int size){
            return Square{std::clamp(round(x),area.left,std::max(area.left,area.right-size)),
                          area.limitY(round(y),size),size};
        };
        beside=bounded(center+direction*gap-start.size*.5f,float(leo.bottom()-start.size),start.size);
        // Match the shared camera's hip and planted soles, including the
        // transparent margin inside each desktop window.
        const Motion open(0);
        float anchor=(padX+open.leoX)/field;
        // Match the bottom of the planted boot (ankle + 25). When the
        // window hits the taskbar, use its transparent lower margin.
        constexpr float sole=(453+(481+25-229)*modelScale)/canvas;
        float ground=leo.y+sole*leo.size;
        float foot=padY+508+25*view.leo;
        stage=bounded(center-(mirror?1-anchor:anchor)*w,ground-foot*w/field,w);
        view.offsetY=std::clamp((ground-stage.y)*field/w-foot,0.f,20.f);
        float target=(padX+open.emmaX)/field;
        mark=bounded(stage.x+(mirror?1-target:target)*w-start.size*.5f,
                     stage.y+(foot+view.offsetY)*w/field-.96f*start.size,start.size);
        distance=std::hypot(float(mark.x-start.x),float(mark.y-start.y))/start.size;
        bool nearLeo=std::abs(start.center()-center)<=gap+.18f*start.size &&
                     std::abs(start.bottom()-leo.bottom())<.28f*start.size;
        if(!nearLeo && distance>=.28f)travel=std::clamp(.22f+distance/1.79f,.50f,6.f);
        arrival=travel+turnIn+enter;
    }

    // Integrate a linear acceleration, cruise and braking profile. Use
    // distance, not wall time, for the foot cycle even on a slow frame.
    float progress(float t)const{
        if(!travel)return gait::ramp((t-.13f)/(arrival-.13f));
        const float ramp=.22f;
        float u=std::clamp(t-.13f,0.f,travel),edge=std::min(u,travel-u);
        float portion=(edge<ramp?edge*edge/(2*ramp):edge-ramp*.5f)/(travel-ramp);
        return u<travel*.5f?portion:1-portion;
    }

    Step sample(float t,bool parent)const{
        Step s;
        s.view=view;
        s.release=t>=end();
        float remain=s.release?t-end():arrival-t;
        s.motion=motion(t);
        s.time=std::max(0.f,t);
        s.native=parent?leo.size:start.size;
        s.stage=stage.size;
        float q=progress(t);
        float x=float(leo.x),y=float(leo.y);
        if(!parent){
            x=s.release?float(beside.x):start.x+(mark.x-start.x)*q;
            y=s.release?float(beside.y):start.y+(mark.y-start.y)*q;
            if(travel>0 && !s.release){
                s.jog=gait::ramp((t-.055f)/.29f)*gait::ramp((travel+.21f-t)/.30f)*
                      std::min(1.f,distance/.65f);
                constexpr float stride=float(gait::speed(true))*gait::cycle(true)*gait::jogScale;
                // Bound the cadence on ultrawide displays with tiny pets.
                float cycles=std::min(distance/stride,(travel-.22f)*2.4f);
                s.stride=std::fmod(cycles*q,1.f);
            }
        }
        // First turn and put away the props, then blend the joints and
        // camera into the first/last authored pose. No image crossfade.
        s.pose=1-gait::ramp(remain/(s.release?leave:enter));
        s.turn=s.release?1-gait::ramp((remain-leave)/(finish-leave)):gait::ramp(t/turnIn);
        if(parent && !s.release){
            // Turn as soon as she sets off. On a long crossing, keep
            // breathing in her direction until she is within reach.
            float turnTime=turnIn+std::min(.18f,.15f*travel);
            float startPose=std::max(turnTime,arrival-lead()-.64f);
            s.turn=gait::ramp(t/turnTime);
            s.pose=gait::ramp((t-startPose)/enter);
        }
        s.mirror=mirror && s.pose>0;
        if(mirror && (!parent || !s.mirror))s.turn=-s.turn;
        int size=s.pose>0?std::max(s.stage,s.native):s.native;
        auto offset=[&](float a,int b){
            float from=a+(s.native-size)*.5f,to=b+(s.stage-size)*.5f;
            return int(std::lround(from+(to-from)*s.pose));
        };
        s.box={offset(x,stage.x),offset(y,stage.y),size};
        return s;
    }
};

template<class T>
inline void reflect(T* pixels,int width){
    for(int i=0;i<width;++i,pixels+=width)std::reverse(pixels,pixels+width);
}
}
