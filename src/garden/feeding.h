#pragma once
#include <algorithm>
#include <cmath>
#include <iterator>

#include "menu.h"
namespace garden {
namespace feeding {
constexpr double duration(Food food,int people=1) {
    // Every portion still includes the complete catch and release.
    return std::max(3.6,double(treats[int(food)].seconds)/people);
}
constexpr int bites(Food food,int people=1) {
    constexpr int whole[]{1,2,4,5,9,10,18,24};
    return (whole[int(food)]+people-1)/people;
}
constexpr float retreat=.56f,acceptTime=2.1f;

constexpr float catchTime=.56f, palmX=.494f, palmY=.403f, portion=.092f;
inline float ease(float x) {
    x=std::clamp(x,0.f,1.f);
    return x*x*x*(10+x*(6*x-15));
}
// The transparent window is much wider than the character. Allow a
// little extra room for the hands, hat and small desktop sizes.
inline bool hit(float x,float y) {
    return y>=.025f && y<=.99f && std::abs(x-.5f)<(y<.7f?.21f:.15f);
}
struct Follow {
    float value=0,velocity=0;
    // Exact critically damped step for a stationary target. Keep velocity
    // through changes of direction and use seconds, independent of Hz.
    void track(float target,float dt) {
        constexpr float k=18;
        const float delta=value-target, b=velocity+k*delta, decay=std::exp(-k*dt);
        value=target+(delta+b*dt)*decay;
        velocity=(velocity-k*b*dt)*decay;
    }
};
struct Serving {
    Food food=Food::Strawberry;
    int recipe=0,people=1,index=0;
    bool highlight=false;
    float resumeAge=-1;
    Follow x,y,nearby;
    float lead=0,dropX=.5f,dropY=.43f,diameter=.15f;
    bool selected=false,external=false;
    bool interrupted=false;
    float initialLift=0;
    float previousWeight(float age) const {
        if(resumeAge>=0)return 1-ease((age-resumeAge)/.32f);
        return interrupted?1-ease((lead+age)/.5f):0.f;
    }
    void track(float dx,float dy,float dt) {
        x.track(std::clamp(dx*2.6f,-1.f,1.f),dt);
        y.track(std::clamp((dy+.28f)*1.65f,-1.f,1.f),dt);
        float distance=std::hypot(dx,dy+.12f);
        nearby.track(selected?1-ease((distance-.19f)/.49f):0.f,dt);
    }
};
// All the tracks use one continuous clock. "lead" carries the exact
// preparation through button-up, even for a click lasting one frame.
struct Motion {
    float amount=0,followX=0,followY=0,reach=0,hold=0,lift=0,bite=0,chew=0,joy=0,tilt=0,size=0;
    int bites=0; // swallowed, never derived from the count of rendered frames
    int taken=0;
    bool resting=false,loaded=false;
    float sit=0,serve=0,finish=0;
};
inline Motion sample(const Serving& s,float age,bool eating,bool leaving) {
    Motion m;
    const float t=eating?age:0;
    const float end=float(duration(s.food,s.people));
    auto ramp=[&](float a,float b){return ease((t-a)/(b-a));};
    const bool sip=s.food==Food::Milk, cake=s.food==Food::Cake;
    const float fade=leaving?1-ease(age/retreat):1-ramp(end-.74f,end);
    m.amount=ease((age+s.lead)/.49f)*fade;
    const float receive=ramp(0,catchTime);
    m.hold=receive*(1-ramp(end-1,end-.25f));
    const float look=1-ramp(.035f,.7f);
    const float tail=(eating||leaving)?age*std::exp(-18*age):0.f;
    auto coast=[&](Follow axis){return axis.value+axis.velocity*tail;};
    m.followX=coast(s.x)*look;m.followY=coast(s.y)*look;
    float reach=m.amount*(.40f+.46f*coast(s.nearby)*(1-ramp(.59f,1.35f)));
    m.reach=reach+(1-reach)*m.hold;
    if(!eating)return m;

    // Preserve the speed of the individual gestures at every portion size.
    // Longer meals add more gestures and little breaks, not slower chewing.
    if(cake)m.sit=ramp(.65f,1.59f)*(1-ramp(end-1.05f,end-.08f));
    const int count=bites(s.food,s.people);
    const float intro=cake?1.80f:s.food==Food::Pizza?1.55f:.65f;
    const float span=(end-intro-(cake?1.06f:.75f))/count;
    const int i=std::clamp(int((t-intro)/span),0,count-1);
    const float slack=std::max(0.f,span-1.89f);
    const float offset=slack*(.12f+.7f*((i*13+s.index*7)%19)/18);
    const float u=t-intro-i*span-offset;
    auto phase=[&](float a,float b){return ease((u-a)/(b-a));};
    auto pulse=[&](float a,float peak,float b){return phase(a,peak)*(1-phase(peak,b));};
    m.lift=phase(.01f,.68f)*(1-phase(1.03f,1.73f));
    m.bite=phase(.46f,.74f)*(1-phase(sip?1.04f:.84f,1.32f));
    m.chew=(sip?.42f:1.f)*(pulse(.80f,1.03f,1.21f)+.66f*pulse(1.24f,1.43f,1.70f));
    m.joy=ramp(end-1.10f,end-.6f)*(1-ramp(end-.6f,end));
    m.tilt=(sip?-25.f:-7.f)*m.bite+3*m.chew;
    m.loaded=u>=.01f && u<.84f;
    m.bites=i+int(u>=1.46f);
    m.taken=i+int(u>=.84f);
    m.size=(1-.16f*float(i)/count)*(1-(i==count-1?1.f:.16f/count)*phase(.77f,1.10f));
    m.resting=t>intro && t<end-1.2f && (u<-.08f || u>1.83f);
    m.finish=ramp(end-1.24f,end-.4f);
    return m;
}

// A gift has no swallow points. Her hands travel out towards the viewer,
// stay there as long as needed, and return only after the user responds.
inline Motion present(float age,bool accepted,bool cake) {
    Motion m;
    const float start=accepted?1:ease(age/.74f);
    const float release=accepted?ease((age-1.25f)/.85f):0;
    m.amount=m.hold=m.reach=start*(1-release);
    m.serve=accepted?1:ease((age-.85f)/.65f);
    m.lift=accepted?ease(age/.66f)*(1-ease((age-.85f)/.55f)):
           cake?ease(age/.48f)*(1-ease((age-.72f)/.45f)):0;
    m.size=start*(1-(accepted&&!cake?ease((age-.27f)/.42f):release));
    m.taken=int(accepted && age>.19f);
    m.joy=accepted?ease((age-.48f)/.62f)*(1-ease((age-1.31f)/.74f)):0;
    m.finish=accepted?ease(age/.94f):0;
    return m;
}
struct Flight { float x,y,width; };
inline Flight flight(const Serving& s,float t) {
    const float u=ease(t/catchTime), v=1-u;
    return {v*s.dropX+u*palmX,v*s.dropY+u*palmY-.21f*u*v,
            v*s.diameter+u*portion};
}
}
}
