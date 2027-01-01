#pragma once
#include "play.h"

namespace garden::play {
// One choreography, sampled on both UI threads from the same awake clock.
// Geometry here is in desktop pixels, including negative monitor origins.
struct Actor {Point center;float size;int costume;};
struct Stage {
    Actor actor[2]{};
    Point mark[2]{},grip[2]{};
    int role=0,level=0,recipe=-1;
    bool shown=false,gripped=false;
    float facing=1,until=8;
    Point token{};
    float alpha=0;
    void setup(Actor a,Actor b,bool second,Point tl,Point br){
        actor[0]=a;actor[1]=b;role=second;
        facing=a.center.x<=b.center.x?1.f:-1.f;
        float low=tl.x,high=br.x;
        float base=std::max(a.center.y+a.size*.5f,b.center.y+b.size*.5f);
        for(int i:{0,1}){
            const float s=actor[i].size,d=facing*sign(i)*.19f*s;
            low=std::max(low,tl.x+s*.5f-d);high=std::min(high,br.x-s*.5f-d);
        }
        const float x=std::clamp((a.center.x+b.center.x)*.5f,low,std::max(low,high));
        float commonY=std::clamp(base-.555f*std::max(a.size,b.size),tl.y+.445f*std::max(a.size,b.size),
                                 std::max(tl.y+.445f*std::max(a.size,b.size),br.y-.555f*std::max(a.size,b.size)));
        for(int i:{0,1}){
            auto& who=actor[i];
            mark[i]={x+facing*sign(i)*.19f*who.size,commonY+.055f*who.size};
        }
    }
    static float sideOf(float direction){return direction>0?.69f:.31f;}
    static Point flowerHand(bool receiver,float d,float t,float after){
        float offer=span(t,receiver?2.3f:1.72f,receiver?3.34f:2.9f);
        float withdraw=span(after,receiver?.52f:.08f,receiver?1.64f:.98f);
        Point rest{.5f+d*.092f,.508f},chest{.5f+d*.06f,.381f};
        return mix(mix(rest,{sideOf(d),.445f},offer),receiver?chest:rest,withdraw);
    }
    void gift(Round& r,float t){
        Pose& p=r.pose;
        until=6.8f;
        float open=span(t,.41f,1.5f);
        p.weight=span(t,0,.64f)*(1-span(t,5.94f,until));
        p.nod=.36f*std::sin(open*3.14f)+.38f*span(t,3.8f,4.8f);
        p.smile=.84f*open;
        p.tilt=.23f*std::sin(t*1.74f);
        p.prop=level==1?Prop::Letter:level==2?Prop::Wreath:level==3?Prop::Drawing:Prop::Album;
        p.appear=open*(1-span(t,5.55f,6.48f));p.detail=recipe;
        for(int i:{0,1}){
            p.hand[i]={.5f+sign(i)*(.061f+.059f*open),.561f-.096f*open};
            p.close[i]=.44f;
        }
        r.finished=t>=until;
    }
    void sample(Round& r,float t,float after){
        Pose& p=r.pose;p={};
        r.elapsed=t;
        if(r.mode==Mode::Gift){gift(r,t);return;}
        bool second=role!=0;
        auto& me=actor[role];
        float d=second?-facing:facing;
        int inside=d>0;
        float arrive=span(t,.23f,1.98f);
        float leave=span(t,6.4f,8.f);
        if(r.mode==Mode::Flower)leave=span(after,2.71f,4.41f);
        float u=arrive*(1-leave);
        p.weight=span(t,0,.52f)*(1-ease(leave));
        auto old=r.offset;
        Point dest=mark[role];
        if(r.mode==Mode::Portrait){
            // Extra elbow room while showing the finished picture.
            dest.x-=d*me.size*.06f;
        }
        r.offset=(dest-me.center)*(u/me.size);
        if(r.mode==Mode::Butterfly)r.offset.x+=u*.09f*std::sin((t-2.1f)*2.f);
        p.gaze=d*.85f;
        p.smile=.28f+.53f*span(t,3.2f,5.2f);
        p.tilt=d*(.19f+.21f*std::sin(t*2));
        int outside=1-inside;
        p.hand[outside].y=.52f;
        if(r.mode==Mode::Portrait){
            if(!second){
                float up=span(t,1.25f,2.08f),flip=span(t,4.35f,4.98f);
                p.prop=t<4.35f?Prop::Sketch:Prop::Portrait;
                p.detail=actor[1].costume;
                p.appear=(t<4.35f?up*(1-span(t,4.03f,4.35f)):flip)*(1-span(t,6.14f,6.75f));
                float look=span(t,2.2f,2.68f)-span(t,2.95f,3.4f)+span(t,3.69f,4.11f)-span(t,4.18f,4.55f);
                p.nod=.72f*look;p.gaze*=1-look;
                p.hand[0]={.38f+.018f*look*std::sin(t*22),.475f+.014f*look*std::sin(t*14)};
                p.hand[1]={.62f,.465f};p.close[0]=p.close[1]=.52f;
            }else{
                float pose=span(t,1.45f,2.28f)*(1-span(t,4.8f,5.51f));
                p.hand[inside]=mix(p.hand[inside],{.5f+.098f*d,.301f},pose);
                p.hand[outside]=mix(p.hand[outside],{.50f-.089f*d,.513f},pose);
                p.tilt+=pose*d*.46f;
                p.nod=.47f*(span(t,4.9f,5.32f)-span(t,5.6f,6.12f));
            }
        }else if(r.mode==Mode::Flower){
            p.hand[inside]=flowerHand(second,d,t,after);
            p.close[inside]=second?span(t,3.11f,3.45f):1-span(after,.05f,.58f);
            p.nod=.4f*span(t,2.14f,3.44f)*(1-span(after,0,1.28f))+
                  (second?.53f:0)*(span(after,1.57f,1.97f)-span(after,2.11f,2.58f));
            alpha=span(t,.73f,1.2f)*(1-span(after,2.47f,3.07f));
            if(!second){
                if(after<0)token=r.palms.hand[inside];
                else{
                    Point reach=flowerHand(true,-d,t,after)-Point{sideOf(-d),.445f};
                    Point locked=mix(grip[0],grip[1],span(after,0,.33f))+reach*actor[1].size;
                    token=(locked-me.center)*(1/me.size)+Point{.5f,.5f};
                }
            }
        }else{
            float pass=span(t,1.23f,5.07f),land=span(t,4.2f,5.36f);
            float look=span(t,second?3.17f:1.98f,second?4.9f:3.71f);
            p.gaze=facing*(look*1.8f-.82f);
            p.nod=-.48f*std::sin(3.14f*look);
            p.hand[inside]=mix(p.hand[inside],{.5f+d*.169f,.342f},second?land:std::sin(look*3.14f));
            if(!second){
                auto& b=actor[1];
                Point end=mark[1]+Point{-.169f*facing+.09f*std::sin((t-2.1f)*2),-.158f}*b.size;
                Point path=mix(mark[0],end,pass);
                token=(path-me.center)*(1/me.size)+Point{.5f,.5f};
                token.y-=(.14f+.143f*std::sin(t*2.45f)+.075f)*(1-land)+.04f;
                alpha=span(t,1.3f,1.84f)*(1-span(t,6.1f,6.54f));
            }
        }
        if(actor[0].costume==actor[1].costume && t<1.72f)
            p.tilt=.45f*std::sin(t*3.65f);
        if(t>0)r.gait(r.offset.x-old.x,std::max(.004f,t-r.age));
        r.age=t;
        r.finished=leave>=1;
    }
};
}
