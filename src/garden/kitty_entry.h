#pragma once
#include "motion.h"

namespace garden::welcome {
// Age zero corresponds to 6.00 s of the portrait video. Key times are
// offsets from 10.00 s, just after the second turn of the brass key.
constexpr float lead=4;
inline float weight(float age) {return 1-smooth((age-lead-4.54f)/.88f);}
inline float pulse(float t,float a,float b) {return smooth((t-a)/(b-a));}
inline float winding(float t){
    return pulse(t,-2.37f,-1.74f)+pulse(t,-1.18f,-.48f);
}
inline float grip(float t){
    return pulse(t,-2.58f,-2.34f)-pulse(t,-1.74f,-1.40f)
          +pulse(t,-1.39f,-1.14f)-pulse(t,-.48f,-.10f);
}
inline float squeeze(float t){
    return pulse(t,-3.66f,-3.30f)-pulse(t,-3.30f,-2.96f);
}
inline float blink(float age) {
    // The buttons flatten briefly at the upward glance at 8.76 s.
    return pulse(age,2.66f,2.76f)-pulse(age,2.76f,2.87f);
}
inline float delight(float age) {
    float t=age-lead;
    return weight(age)*(.90f*squeeze(t)+.68f*pulse(t,-1.78f,-1.43f)-.68f*pulse(t,-1.43f,-1.03f)
            +pulse(t,-.5f,-.04f)-pulse(t,.48f,.95f)
            +pulse(t,1.62f,2.1f)-pulse(t,3.03f,3.68f)+.83f*pulse(t,3.7f,4.31f));
}

// Interpolate timing in seconds, with a common tangent on both sides of
// a key. Reverse direction at a peak without overshooting the measured pose.
template<class Key,size_t N> struct Span {
    const Key (&keys)[N];
    size_t i=0;
    float h,u;
    Span(const Key (&track)[N],float t):keys(track) {
        while(i+2<N && keys[i+1].time<t)++i;
        h=keys[i+1].time-keys[i].time;
        u=std::clamp((t-keys[i].time)/h,0.f,1.f);
    }
    float operator()(float Key::*field) const {
        auto rate=[&](size_t j){
            return (keys[j+1].*field-keys[j].*field)/(keys[j+1].time-keys[j].time);
        };
        auto tangent=[&](size_t j){
            if(j==0 || j+1==N)return 0.f;
            float a=rate(j-1),b=rate(j);
            return a*b<=0?0.f:2*a*b/(a+b);
        };
        float l=1-u;
        return blend(keys[i].*field,keys[i+1].*field,u*u*(3-2*u))
             + h*u*l*(l*tangent(i)-u*tangent(i+1));
    }
};

// Screen-facing angles are measured independently. From 12.5 to 13.5 s
// the eyes follow the toy around the right shoe, cross the front of the
// face, then disappear briefly as she looks back over her shoulder.
struct Look {float time,yaw,down,bank;};
inline Look gaze(float t) {
    constexpr static Look keys[]{
        {-4,-38,15,-18},{-3.81f,-34,13,-16},{-3.54f,-12,1,-9},
        {-3.33f,4,4,-12},{-3.05f,11,3,-14},{-2.79f,7,2,-11},
        {-2.48f,-8,6,-5},{-2.13f,-21,9,2},{-1.85f,-16,7,2},
        {-1.45f,4,2,-10},{-1.24f,2,4,-9},{-.93f,-17,8,1},
        {-.69f,-20,9,3},{-.43f,-10,6,-2},{-.16f,6,3,-10},
        {0,10,2,-12},{.34f,13,1,-10},{.74f,9,6,-10.5f},
        {.94f,7,4,-11},{1.19f,-3,-6,-6},{1.37f,-8,-5,-2},
        {1.57f,-14,1,4},{1.81f,-22,12,8},{1.98f,-12,17,8},
        {2.14f,3,19,7},{2.39f,25,17,6},{2.54f,29,15,5},
        {2.72f,20,14,3},{2.89f,-4,12,-1},{3.12f,-50,13,-3},
        {3.34f,-88,17,-2},{3.53f,-98,18,1},{3.72f,-89,17,2},
        {3.91f,-59,12,1},{4.12f,-29,7,-5},{4.36f,-6,5,-9},
        {4.58f,8,6,-6},{4.85f,14,4,1},{5.13f,2,0,2},{5.42f,0,0,0}
    };
    Span sample(keys,t-lead);
    return {t,sample(&Look::yaw),sample(&Look::down),sample(&Look::bank)};
}

inline float hairLag(float t) {
    // Analytic delay makes the braids independent of frame delivery.
    return .19f*(gaze(t-.092f).yaw-gaze(t).yaw)*weight(t);
}

struct Toy {float x,y,z,yaw,roll,pitch,size;};
constexpr float impact=1.732f;
inline float stride(float t){return (t-1.973f)*22.3f;}
inline float running(float t){return pulse(t,1.86f,2.12f)*(1-pulse(t,4.63f,4.96f));}

inline Toy path(float age) {
    float t=age-lead;
    // The supporting hand follows this curve until the toy is lifted.
    // Release onto a ballistic arc with a single apex and no pause.
    constexpr float top=1.248f;
    constexpr float base=407;
    if(t<impact) {
        struct Cradle {float time,x,y,z,yaw,bank,tilt;};
        static constexpr Cradle lift[]{
            {-4,-147,405,57,75,0,4},{-3.90f,-132,363,61,71,-7,3},
            {-3.67f,-71,174,67,70,-11,2},{-3.48f,-18,114,75,74,-5,2},
            {-3.35f,16,125,80,85,29,1},{-3.15f,46,161,81,96,81,5},
            {-2.90f,43,154,81,94,78,4},{-2.53f,41,156,80,94,77,5},
            {-2.11f,37,159,78,99,73,6},{-1.75f,39,156,81,96,75,6},
            {-1.42f,46,151,81,93,79,4},{-1.18f,42,155,80,94,78,4},
            {-.82f,37,159,78,99,73,6},{-.48f,39,156,81,96,75,6},
            {0,43,155,83,94,78,4},{.35f,44,153,84,96,77,5},
            {.76f,42,157,84,95,80,5},{.91f,36,147,86,90,67,4},
            {1.09f,17,96,92,69,31,0},{top,0,68,99,57,11,-5},
            {1.44f,-21,0,110,40,18,-3},{1.625f,-58,0,119,14,7,1},
            {impact,-70,0,124,7,-4,2}
        };
        Span step(lift,t);
        float fall=(t-top)/(impact-top);
        float y=t<top?step(&Cradle::y):68+(base-68)*fall*fall;
        float nest=pulse(t,-3.50f,-3.13f)*(1-pulse(t,.84f,1.16f));
        return {step(&Cradle::x),y,step(&Cradle::z)-15*nest,step(&Cradle::yaw),
                step(&Cradle::bank),step(&Cradle::tilt),.83f+.17f*pulse(t,-4,-3.54f)};
    }
    // Phase is unwrapped. The toy turns its face just before the body
    // rounds a bend. The last approach shows the right-facing profile.
    struct Arc {float time,angle,heading,pitch;};
    static constexpr Arc arc[]{
        {impact,-40,7,2},{1.88f,-40,17,-8},{2.02f,-31,43,-18},
        {2.22f,-5,94,-4},{2.44f,29,117,10},{2.77f,81,152,7},
        {2.99f,116,190,5},{3.24f,152,230,7},{3.47f,185,268,4},
        {3.69f,220,307,4},{3.94f,259,342,7},{4.12f,286,375,9},
        {4.27f,311,416,11},{4.51f,346,451,6},{4.82f,386,482,2},
        {5.04f,396,525,0},{5.22f,396,546,-5}
    };
    Span run(arc,t);
    float phase=run(&Arc::angle)*radians,move=running(t);
    float front=(1+std::cos(phase))*.5f;
    float approach=pulse(t,1.88f,2.16f);
    float reach=blend(1,front,approach);
    float scale=.84f+.16f*reach;
    float foot=stride(t);
    float hop=5.2f*std::sin(foot)*std::sin(foot)*move;
    float bounce=(t-impact)*31;
    float settle=8.7f*std::sin(bounce)*std::exp(-.34f*bounce);
    float size=scale*(1-pulse(t,4.86f,5.19f));
    float down=base-41*(1-reach)-hop+settle+(scale-size)*73;
    float roll=-4*(1-move)+4.4f*std::sin(foot)*move;
    float x=blend(-70,109*std::sin(phase),pulse(t,1.82f,1.98f));
    return {x,down,reach*248-124,run(&Arc::heading),roll,run(&Arc::pitch),size};
}

// A turn also occurs outside the entrance. At the raised wrist the
// suitcase pose is almost in profile. Let the eyes find the hand before
// the torso catches up and carry the weight through the rear view.
inline Rig gesture(const Frame& f,Rig r) {
    float t=float(f.pose.age);
    if(f.scene==Scene::Toolbox) {
        struct Pivot {float time,waist,face,down,bank;};
        static constexpr Pivot keys[]{
            {0,0,0,0,0},{.56f,-1,-5,0,0},{.88f,-15,-9,6,-3},
            {1.04f,-2,17,4,-6},{1.31f,63,79,-7,-3},{1.50f,82,87,-17,1},
            {1.64f,87,96,-17,3},{1.92f,169,190,0,-4},{2.12f,215,231,3,-6},
            {2.34f,249,260,-4,-1},{2.49f,262,281,-6,2},{2.83f,347,367,1,6},
            {3.08f,382,391,5,2},{3.27f,374,364,3,-3},{3.58f,360,358,-1,-2},
            {3.92f,360,360,0,0}
        };
        Span turn(keys,t);
        float k=r.amount;
        r.yaw=turn(&Pivot::waist)+1.5f*std::sin(float(f.pose.time)*2.31f)-13*(1-k);
        r.look=k*(turn(&Pivot::face)-turn(&Pivot::waist));
        r.nod=blend(r.nod,turn(&Pivot::down)/28,k);
        r.tilt=blend(r.tilt,turn(&Pivot::bank)+r.twist*.28f,k);
    } else if(f.scene==Scene::Lookout || f.scene==Scene::Dance) {
        // Anticipate an about-face without changing the gesture timing.
        Frame ahead=f;
        ahead.pose.age+=.085;
        ahead.pose.time+=.085;
        Rig next=solve(ahead);
        r.look+=.64f*r.amount*((next.yaw+next.look)-(r.yaw+r.look));
    } else return r;
    r.chin.x+=.188f*r.look;
    for(int i=0;i<2;++i)r.arm[i].shoulder.y+=(i?1.f:-1.f)*.095f*r.look;
    return r;
}

inline Rig pose(const Frame& f,float age) {
    float t=age-lead;
    auto idle=f;
    idle.scene=Scene::Idle;
    Rig r=solve(idle);
    struct Torso {float time,hip,drop,bank,yaw,hem;};
    // Root and shoulders catch up a few frames after each glance. Keep
    // the waist over the planted foot, even on the largest head turn.
    static constexpr Torso track[]{
        {-4,11,7,-14,-15,6},{-3.79f,8,9,-10,-14,7},
        {-3.49f,-1,-5,4,-4,3},{-3.19f,-15,9,9,7,-5},
        {-2.81f,-19,4,8,8,-3},{-2.21f,-15,5,5,3,-2},
        {-1.98f,-13,6,3,0,0},{-1.48f,-18,2,9,7,-5},
        {-.86f,-14,6,4,1,-1},{-.35f,-17,3,6,4,-3},
        {0,-19,3,8,8,-4},{.45f,-17,4,9,7,-3},{.85f,-16,7,7,8,-2},
        {1.26f,-9,-7,-5,-7,1},{1.51f,-3,-1,-3,-8,3},
        {1.84f,1,6,2,-12,5},{2.04f,-1,4,6,-8,4},
        {2.43f,-4,2,10,6,-3},{2.65f,-6,2,8,10,-4},
        {2.96f,-3,1,1,5,-2},{3.26f,6,4,-4,-20,3},
        {3.54f,10,7,-6,-34,6},{3.78f,7,5,-6,-28,4},
        {4.12f,-6,3,-3,-12,-2},{4.41f,-14,1,1,-5,-3},
        {4.81f,-7,3,5,1,1},{5.15f,0,1,4,-8,3},{5.42f,0,0,3,-13,2}
    };
    Span body(track,t);
    float k=weight(age);
    Look eyes=gaze(age);
    r.belt.x+=k*body(&Torso::hip);
    r.belt.y+=k*body(&Torso::drop);
    r.twist=blend(r.twist,body(&Torso::bank),k);
    r.yaw=blend(r.yaw,body(&Torso::yaw),k);
    r.skirt=blend(r.skirt,body(&Torso::hem),k);
    V neck={-8+eyes.yaw*.09f,-174+r.breath+.39f*eyes.down};
    r.chin=mix(r.chin,r.belt+neck.turn(r.twist),k);
    for(int i=0;i<2;++i) {
        float raise=(i?1.f:-1.f)*(eyes.yaw-body(&Torso::yaw))*.082f*k;
        r.arm[i].shoulder=r.belt+(home[i].shoulder-V{399,453}).turn(r.twist)+V{-8,r.breath+raise};
    }
    r.tilt=blend(r.tilt,eyes.bank,k);
    r.look=k*(eyes.yaw-body(&Torso::yaw));
    r.nod=blend(r.nod,eyes.down/28,k);
    r.caseScale=pulse(t,4.98f,5.42f);
    return r;
}
}
