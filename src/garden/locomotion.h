#pragma once
#include <algorithm>
#include <cmath>

namespace garden {
// Coordinates in the 192 x 500 costume frame. Y is down. Z is forward
// regardless of travel direction. The camera projects Z onto the desktop.
constexpr float modelScale=1.79f;
constexpr int canvas=980;
constexpr float radians=.01745329252f;

struct Footstep {
    float phase=0,clearance=0,pitch=0;
    float hipX=0,hipZ=-3,kneeX=0,kneeY=0,kneeZ=0;
    float jointX=0,jointY=0,jointZ=0;
    float pinZ=0;
    bool planted=false;
};

struct Gait {
    Footstep foot[2];
    float weight=0,angle=0,drop=0,bank=0,sway=0,pelvisYaw=0;
    float swing=0,trail=0,chest=0,turn=0,duck=0;
    bool run=false,freeHands=false;
};

namespace gait {
inline float ramp(float t) {
    t=std::clamp(t,0.f,1.f);
    return t*t*(3.f-2.f*t);
}
constexpr float floorY=483,hipY=231,ankleHeight=24;
constexpr float thigh=109,calf=123;
// A return of the case hand takes about 24 source frames at 30 fps in
// the frontal runs (12.85–14.1 s and 97.6–99.2 s of the guide).
constexpr float cycle(bool run) {return run?.80f:1.04f;}
constexpr float contact(bool run) {return run?.26f:.605f;}
constexpr float view(bool run) {return run?72.f:64.f;}
constexpr double speed(bool run) {return run?1.64:.36;}
constexpr float chaseScale=.84f;
constexpr float jogScale=.68f;
constexpr double length(bool run) {return run?1.65:3.15;}

// Limit the approach speed by the distance needed to stop at the target.
inline float brakingSpeed(float limit,float accel,float distance) {
    return std::min(limit,std::sqrt(2*accel*std::abs(distance)));
}

// Integrate the speed envelope exactly. Window displacement can be
// evaluated at any two times, including across dropped timer intervals.
inline double travel(bool run,double seconds) {
    constexpr double ease=.21;
    double end=length(run),t=std::clamp(seconds,0.,end);
    double u=std::min(t,end-t)/ease;
    double s=u<1?ease*u*u*u*(1-u*.5):std::min(t,end-t)-ease*.5;
    return speed(run)*(t<end*.5?s:end-ease-s);
}

// Solve in the plane spanned by the hip-to-ankle axis and forward (+Z).
// The knee follows the ankle inward on landing and out on recovery.
inline void solveKnee(Footstep& f,float pelvis) {
    float x=f.jointX-f.hipX,y=f.jointY-pelvis,z=f.jointZ-f.hipZ;
    float xy=std::sqrt(x*x+y*y),dist=std::sqrt(x*x+y*y+z*z);
    float along=(thigh*thigh-calf*calf+dist*dist)/(2*dist);
    float height=std::sqrt(std::max(0.f,thigh*thigh-along*along));
    float k=(along-z*height/xy)/dist;
    f.kneeX=f.hipX+x*k;
    f.kneeY=pelvis+y*k;
    f.kneeZ=f.hipZ+(z*along+xy*height)/dist;
}

struct AnkleKey {float p,z,y,pitch,dz,dy,dp;};

// The toe is still rotating as it leaves the ground. Differentiate the
// pivot transform so the heel keeps its velocity across that boundary.
inline AnkleKey support(float p,float stride,float scale) {
    constexpr float pushStart=.115f,span=contact(true)-pushStart;
    float t=std::clamp((p-pushStart)/span,0.f,1.f);
    float roll=18+18*scale;
    float heel=std::min(1.f,p/.085f);
    float angle=10*(1-ramp(heel))-roll*t*t*(2-t);
    float dp=-60*heel*(1-heel)/.085f-roll*t*(4-3*t)/span;
    float s=std::sin(angle*radians),c=std::cos(angle*radians);
    float pivot=angle>0?-8.f:34.f;
    return {p,stride*(.106f-p)+pivot*(1-c)-ankleHeight*s,
            floorY-ankleHeight*c+pivot*s,angle,
            -stride+(pivot*s-ankleHeight*c)*dp*radians,
            (ankleHeight*s+pivot*c)*dp*radians,dp};
}

// Side views at 18.0–18.4 and 20.6–20.9 s. The heel folds up behind
// the body before the thigh drives through. Keep a little knee flex even
// at maximum reach, so the foot cannot yank the pelvis down in mid-air.
inline AnkleKey flight(float p,float stride,float scale) {
    auto land=support(0,stride,scale);
    land.p=1;
    AnkleKey path[]{
        support(contact(true),stride,scale),
        {.34f, -146,407,-56,-584,-598,-244},
        {.425f,-177,370,-76,-100,-287,-209},
        {.505f,-166,353,-89, 387,-175, -39},
        {.60f, -109,342,-81, 764,   0, 188},
        {.70f,  -37,353,-53, 693, 187, 315},
        {.79f,   25,375,-25, 712, 307, 285},
        // Let the shin unroll while the heel is still descending. The
        // last key absorbs forward speed before the heel strikes, rather
        // than extending the knee and whipping it back at the last frame.
        {.86f,   74.2f,401.1f, -6,592,455,239},
        {.923f,  97.5f,432.7f,  6,107,495,132},
        {.97f,   92.3f,451.2f,9.5f,-347,329,38},
        land
    };
    int i=1;
    while(p>path[i].p)++i;
    auto shorten=[&](AnkleKey k) {
        if(k.p>contact(true) && k.p<1) {
            float lift=.64f+.36f*scale;
            k.z*=scale;k.dz*=scale;
            k.y=459+(k.y-459)*lift;k.dy*=lift;
            k.pitch*=lift;k.dp*=lift;
        }
        return k;
    };
    const auto a=shorten(path[i-1]),b=shorten(path[i]);
    float span=b.p-a.p,t=(p-a.p)/span;
    auto curve=[&](float x,float y,float v,float w) {
        return x+(y-x)*t*t*(3-2*t)+span*t*(1-t)*((1-t)*v-t*w);
    };
    return {p,curve(a.z,b.z,a.dz,b.dz),curve(a.y,b.y,a.dy,b.dy),
            curve(a.pitch,b.pitch,a.dp,b.dp),0,0,0};
}

// A free chase advances by distance, a timed action by age. Both use
// the same ground contacts, toe roll and opposing arm swing.
inline Gait sample(bool run,float phase,float scale,float weight) {
    constexpr float tau=6.28318530718f;
    Gait g;
    g.run=run;
    g.weight=weight;
    const float stance=contact(run);
    const float stride=scale*float(speed(run))*cycle(run)*canvas/(modelScale*std::sin(view(run)*radians));
    g.angle=view(run);
    // The loaded knee yields beneath the pelvis. The head and carried
    // case have separate timing so they don't bounce as a rigid unit.
    float wave=tau*phase;
    float load=std::cos(2*wave-(run?1.37f:1.10f));
    g.drop=run?14.2f+12.f*load:2.3f+3.1f*load;
    g.bank=(run?2.7f:3.5f)*std::sin(wave-.55f);
    g.swing=std::cos(wave+.32f);
    g.trail=std::cos(wave+.02f);
    g.chest=run?56+4.5f*std::sin(2*wave-.64f):6+1.1f*load;
    g.duck=run?18-4.3f*std::cos(2*wave-1.04f):0;
    g.turn=run?-18.f*std::cos(wave+.41f):-5.f*g.swing;
    g.sway=run?-2.6f*std::cos(wave-.37f):0;
    g.pelvisYaw=run?-.41f*g.turn:0;
    for(int i=0;i<2;++i) {
        Footstep& f=g.foot[i];
        float p=phase+.5f*i;
        p-=std::floor(p);
        f.phase=p;
        f.planted=p<stance;
        const float side=i?1.f:-1.f;
        f.jointX=f.hipX=side*15;
        if(run) {
            f.hipX+=g.sway;
            f.hipZ-=side*15*std::sin(g.pelvisYaw*radians);
            float arc=f.planted?0.f:std::sin(.5f*tau*(p-stance)/(1-stance));
            f.jointX=side*(9+10*arc*arc);
            auto ankle=f.planted?support(p,stride,scale):flight(p,stride,scale);
            f.jointY=ankle.y;f.jointZ=ankle.z;f.pitch=ankle.pitch;
            f.pinZ=f.pitch>0?-8.f:34.f;
            f.clearance=floorY-f.jointY-ankleHeight*std::cos(f.pitch*radians)
                        +f.pinZ*std::sin(f.pitch*radians);
            continue;
        }
        float u=std::clamp((p-stance)/(1-stance),0.f,1.f);
        float advance=u*u*u*(10+u*(-15+6*u));
        // Keep a fixed point on the ground for the entire support phase.
        // Roll over the heel first, then push off the toe. The returning
        // heel travels behind the knee before the leg swings forward.
        float heel=12.f*(1-ramp(p/(stance*.31f)));
        float push=21.f*ramp((p/stance-.59f)/.41f);
        float fold=ramp(u/.31f)*(1-ramp((u-.31f)/.50f));
        f.pitch=heel-push+33.f*ramp((u-.28f)/.64f)-10.f*fold;
        float rise=ramp(u/.33f)*(1-ramp((u-.33f)/.67f));
        f.clearance=16.f*rise;
        f.pinZ=u>0?34.f-42.f*ramp((u-.51f)/.34f):(f.pitch>0?-8.f:34.f);
        float angle=f.pitch*radians;
        float height=ankleHeight*std::cos(angle)-f.pinZ*std::sin(angle);
        f.jointY=floorY-height-f.clearance;
        f.jointZ=stride*(stance*.5f-p+advance)+f.pinZ*(1-std::cos(angle))
                 -ankleHeight*std::sin(angle)-10.f*fold;
        // Limit extension by easing the pelvis down, never by moving a
        // planted foot. Both legs will use the same corrected pelvis.
        constexpr float reach=thigh+calf-1.7f;
        float dz=f.jointZ+3;
        float limit=f.jointY-hipY-std::sqrt(std::max(0.f,reach*reach-dz*dz));
        float excess=limit-g.drop;
        g.drop+=.5f*(excess+std::sqrt(excess*excess+3.f));
    }
    for(auto& f:g.foot)solveKnee(f,hipY+g.drop);
    return g;
}

inline Gait pose(bool run,float age,float scale=1.f) {
    const float fade=run?.255f:.31f;
    float t=std::clamp(std::min(age,float(length(run))-age)/fade,0.f,1.f);
    // Zero entry and exit acceleration while the legs turn under the hip.
    float weight=std::clamp(t*t*t*(10+t*(-15+6*t)),0.f,1.f);
    float phase=(age-float(length(run))*.5f)/cycle(run)+(run?.12f:contact(run)*.5f);
    return sample(run,phase,scale,weight);
}
} // namespace gait
} // namespace garden
