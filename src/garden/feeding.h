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
    constexpr int whole[]{15,2,4,5,9,10,18,24};
    return (whole[int(food)]+people-1)/people;
}
constexpr float retreat=.56f,acceptTime=2.1f;

constexpr float catchTime=.56f, palmX=.494f, palmY=.403f, portion=.092f;
constexpr float cutAt=.82f,servedAt=1.55f;
constexpr int pizzaSlices=6;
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
    unsigned leftGuests=0;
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
    int taken=0,cycle=0;
    bool resting=false,loaded=false;
    float sit=0,serve=0,finish=0;
    float grip=0,progress=0,exchange=0,extend[2]{};
};
inline float passDirection(const Serving& s,int guest){
    return (s.leftGuests&(1u<<guest))?-1.f:1.f;
}
inline float passDelay(const Serving& s,int guest){
    return std::min(.085f,.24f/std::max(1,s.people-2))*(guest-1);
}
inline float passSpan(const Serving& s){
    return servedAt-cutAt-passDelay(s,s.people-1);
}
inline Motion sample(const Serving& s,float age,bool eating,bool leaving) {
    Motion m;
    const float t=eating?age:0;
    const float end=float(duration(s.food,s.people));
    auto ramp=[&](float a,float b){return ease((t-a)/(b-a));};
    const bool sip=s.food==Food::Milk, cake=s.food==Food::Cake, cone=s.food==Food::IceCream;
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
    if(s.people>1 && t<servedAt+.14f){
        // Look towards the hand-off and meet it partway. The host turns
        // back to the centre when guests are waiting on both sides.
        if(s.index){
            const float delay=passDelay(s,s.index);
            m.exchange=-passDirection(s,s.index)*ramp(.29f+delay,.96f+delay)*
                       (1-ramp(1.10f+delay,servedAt+.14f));
        }else{
            const float first=passDirection(s,1),last=passDirection(s,s.people-1);
            m.exchange=(first+(last-first)*ramp(.81f,1.37f))*.64f*
                       ramp(.48f,.95f)*(1-ramp(1.12f,servedAt));
        }
        m.followX+=m.exchange*.68f;
        // The nearer wrist leads the pass. Overlapping passes to the
        // same side should never add up to a longer arm.
        for(int j=s.index?s.index:1;j<(s.index?s.index+1:s.people);++j){
            const float begin=cutAt+passDelay(s,j);
            const float span=passSpan(s);
            const float peak=begin+(s.index?.62f:.32f)*span;
            const float reachOut=ramp(begin-.12f,peak)*(1-ramp(peak,begin+span));
            const int side=passDirection(s,j)*(s.index?-1:1)>0;
            m.extend[side]=std::max(m.extend[side],reachOut);
        }
    }

    // Preserve the speed of the individual gestures at every portion size.
    // Longer meals add more gestures and little breaks, not slower chewing.
    if(cake)m.sit=ramp(.65f,1.59f)*(1-ramp(end-1.05f,end-.08f));
    const int count=bites(s.food,s.people);
    const float intro=cake?1.80f:s.people>1 || s.food==Food::Pizza?servedAt:.65f;
    m.joy=ramp(end-1.10f,end-.6f)*(1-ramp(end-.6f,end));
    m.finish=ramp(end-1.24f,end-.4f);
    if(s.food==Food::MilkTea){
        // One continuous, upright hold. Only the small swallow and the
        // liquid level cycle. A short shared drink still has a full release.
        const float start=intro+.035f*s.index;
        const float from=start+.78f,to=end-1.67f;
        const float q=std::clamp((t-from)/(to-from),0.f,1.f)*count;
        const int i=std::min(int(q),count-1);
        const float u=q-i;
        m.lift=ramp(start,from)*(1-ramp(to,end-.86f));
        m.bite=m.lift;
        m.chew=.52f*ease((u-.54f)/.13f)*(1-ease((u-.67f)/.16f));
        m.cycle=i;
        m.bites=m.taken=i+int(u>=.69f);
        m.progress=q/count;
        m.size=1-m.finish;
        // Once the straw is anchored only breathing and small swallows
        // remain. Avoid switching the render clock twice per sip.
        m.resting=t>from && t<to;
        return m;
    }
    const float span=(end-intro-(cake?1.06f:.75f))/count;
    const int i=std::clamp(int((t-intro)/span),0,count-1);
    const float slack=std::max(0.f,span-1.89f);
    // Fit even an eight-way, 3.6 second snack without skipping the swallow.
    // Vary the wait, not the speed of the lift, for longer meals.
    const float offset=i==0?std::min(.34f,slack)*(.38f+.08f*s.index):i==count-1?.91f*slack:
                       slack*(.12f+.7f*((i*13+s.index*7)%19)/18);
    const float u=(t-intro-i*span-offset)/std::min(1.f,span/1.83f);
    auto phase=[&](float a,float b){return ease((u-a)/(b-a));};
    auto pulse=[&](float a,float peak,float b){return phase(a,peak)*(1-phase(peak,b));};
    m.lift=phase(.01f,.68f)*(1-phase(sip?1.12f:1.03f,sip?1.8f:1.73f));
    if(s.food==Food::Pizza){
        m.grip=phase(.01f,.24f)*(1-phase(1.53f,1.82f));
        m.lift=phase(.11f,.77f)*(1-phase(1.00f,1.66f));
    }
    m.bite=phase(.40f,.73f)*(1-phase(sip?1.04f:cone?.94f:.84f,1.32f));
    m.chew=sip?.55f*pulse(1.03f,1.23f,1.54f):cone?.67f*pulse(.94f,1.25f,1.63f):
           pulse(.80f,1.03f,1.21f)+.66f*pulse(1.24f,1.43f,1.70f);
    const float side=(i+s.index)%2?1.f:-1.f;
    m.tilt=sip?0.f:(s.food==Food::Chicken?14.f:cone?6.f*side:-8.f+side*3)*m.bite+
           2*m.chew+side*3*m.lift;
    m.loaded=u>=.01f && u<.84f;
    m.cycle=i;
    m.bites=i+int(u>=1.46f);
    m.taken=i+int(u>=.84f);
    m.progress=(i+phase(.87f,1.31f))/count;
    m.size=i==count-1?1-phase(.78f,1.12f):1.f;
    m.resting=t>intro && t<end-1.2f && (u<-.08f || u>1.83f);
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
// Each window draws only its end of the pass. Both ends use meal time
// and the desktop layout at admission, even if someone moves afterwards.
inline Flight pass(const Serving& s,int guest,float age){
    const float direction=passDirection(s,guest);
    const float delay=passDelay(s,guest);
    const float span=passSpan(s);
    const float u=ease((age-cutAt-delay)/span);
    const float arc=4*u*(1-u);
    const float height=20.f+6*(guest%3);
    if(!s.index)return {direction*115*u,-height*arc,1-ease((u-.22f)/.56f)};
    return {-direction*115*(1-u),-height*arc,ease((u-.22f)/.56f)};
}
inline Flight flight(const Serving& s,float t) {
    const float u=ease(t/catchTime), v=1-u;
    return {v*s.dropX+u*palmX,v*s.dropY+u*palmY-.21f*u*v,
            v*s.diameter+u*portion};
}
}
}
