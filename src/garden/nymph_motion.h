#pragma once
#include "chuqing_motion.h"

// Film seconds, not frame numbers. Keep the head bearing unwrapped across
// the fast turn at 12.0 s. The hand columns locate the centre of each grip
// in belt space, before rotation into the camera.
namespace garden::summer {
using drizzle::Track;
using drizzle::lerp;
using drizzle::ramp;
using drizzle::window;

struct Key {
    float t,body,head,tilt,nod,lean;
    P wreath,free;
};
constexpr P carry{-84,0,52},loose{82,42,20};
constexpr Key entry[]{
    {5.20f,116,113,-6, 3, 6,{-62, 10, 70},{100,-56,66}},
    {5.55f,151,135,-4, 0, 3,{-85,  7, 43},{113,-27,41}},
    {5.98f,185,171, 3,-3,-4,{-93, -8, 37},{112,-13, 2}},
    {6.42f,163,142, 4,-5,-2,{-82, -4, 41},{101, -5,18}},
    {6.82f,145,113, 1,-2, 1,{-65, -6, 60},{ 79,  5,30}},
    {7.10f,138,102,-2, 1, 4,{-52,-13, 59},{ 80, -9,39}},
    {7.38f,106, 75,-4, 8, 5,{-59, -9, 63},{ 73, 11, 1}},
    {7.76f, 48, 19,-7,15, 1,{-67,-12, 71},{ 82, 22, 4}},
    {8.08f, -9,-13,-4, 5,-3,{-84, -5, 42},{ 94, 17,15}},
    {8.40f,-17, -3, 2, 1,-1,{-96,  3, 45},{ 76, 29,29}},
    {8.78f,  5, 30, 4,-3, 4,{-72, -4, 68},{ 93,-11,37}},
    {9.16f, 20, 38,-4,-7, 5,{-48, -7, 78},{ 97,-78,50}},
    {9.42f, 17, 27, 3,-4, 1,{-44, -8, 71},{102,-61,38}},
    {9.74f, -9,-21, 6, 1,-4,{-67,  2, 69},{ 57,-39,76}},
    {10.08f,-54,-67,2,12,-5,{-58, -5, 78},{-15,-26,91}},
    {10.45f,-62,-57,0,16,-1,{-53,-10, 74},{ -6,-53,88}},
    {10.86f,-58,-52,-4, 8, 3,{-49,-12,70},{ 12,-78,84}},
    {11.36f,-44,-28,-7, 4, 4,{-61,-13,69},{ -9,-58,83}},
    {11.78f,-14, -5,-3, 1, 1,{-75,-17,60},{ 14,-50,74}},
    {12.00f,  4, 24, 6,-3,-5,{-43,-26,78},{ 61,-53,65}},
    {12.13f, 93,128, 3,-7,-4,{-60,-16,68},{ 94,-35,48}},
    {12.24f,202,236, 0,-4, 2,{-74,-19,43},{138,-43,12}},
    {12.37f,301,326,-4,-2, 4,{-91,-34,48},{124,-23,11}},
    {12.55f,367,361,-6,-1, 1,{-98,-47,48},{114,-14,33}},
    {12.79f,355,346,-3, 3,-2,{-92,-41,56},{107, -8,28}},
    {13.13f,351,357, 2, 0, 2,{-86,-19,54},{ 93, 17,21}},
    {13.8f,347,360,-2,0,3,carry,loose}
};

// The source cuts between a full swing and a portrait. Keep the pendulum
// running across those cuts and guide the ring into the second hand.
constexpr Key swing[]{
    {12.5f,-13,  0,-2, 0, 3,carry,loose},
    {13.1f, 23,  9, 4, 5,-4,{-76, 15,  7},{ 71,-14,18}},
    {13.7f, 42, 22,-4,-7,-6,{-73, 33,-10},{ 77,-25,22}},
    {14.4f, 25, -6, 5,-1, 7,{-74, 31,  4},{ 82,-12,25}},
    {15.02f,13, -7, 6, 8, 8,{-87, 20, 34},{ 77, -5,24}},
    {15.63f, 5,  0,-9,-4,-2,{-61,-37,109},{ 76,-15,20}},
    {16.08f, 8,  6,-4, 0,-5,{-39,-50, 94},{ 71,-24,19}},
    {16.60f,41, 23, 5, 7, 5,{-34, -3, 61},{ 67,-17,18}},
    {16.94f,47, 13, 4, 3, 5,{-69, 25,  8},{ 75,-20,21}},
    {17.56f,61, 59,-7,-10,-7,{-81,34,-17},{ 77,-26,23}},
    {18.07f,43, 46,-1,-4,-3,{-76, 31,  2},{ 77,-19,25}},
    {18.64f,36, 64, 6,-7, 5,{-69,  7, 32},{ 72,-22,29}},
    {19.04f,25, 57, 3,-4, 4,{-36,  5, 54},{ 71,-35,37}},
    {19.53f,21, 49,-3,-8, 3,{-55,-14, 71},{119,-74,50}},
    {19.89f,17, 39,-5, 3,-2,{-23,-25, 87},{ 89,-55,72}},
    {20.31f, 8, 12,-8,11,-1,{-20,-30, 68},{ 63,-44,66}},
    {20.83f,13, 34, 0,-3, 3,{-34,-64, 46},{ 65,-41,64}},
    {21.47f,25, 58, 8,-8, 4,{-13,-83, 54},{ 63,-46,68}},
    {21.95f,16, 17, 6, 2,-1,{ -8,-96, 57},{ 62,-49,65}},
    {22.32f, 7,  0,-5, 1,-4,{-26,-62, 52},{ 61,-43,64}},
    {22.89f,13,  8,-7, 7, 0,{-12,-41, 61},{ 57,-42,68}},
    {23.53f,22, 34, 5,21, 7,{ -4,-10, 72},{ 63,-31,69}},
    {24.16f,17, 19,-6,13, 4,{-33, -7, 84},{ 68,-19,73}},
    {24.74f,23, 32, 1, 5, 3,{-42,  0, 72},{ 72,-23,59}},
    {25.24f,33, 56, 5,-4, 2,{-48,  7, 54},{ 72,  4,38}},
    {25.88f,35, 62, 8,-6, 1,{ -5,-85, 50},{ 66, 16,25}},
    {26.36f,42, 64, 1,-9,-4,{  4,-94, 52},{ 71, 15,17}},
    {26.98f,26, 34,-9,-4,-4,{ -6,-86, 51},{ 69, 17,16}},
    {27.56f,12,  4,-6,10, 6,{-11,-77, 53},{ 69, 18,17}},
    {28.10f,19, 26, 3, 8, 7,{-36,-25, 61},{ 71,  8,35}},
    {28.52f,37, 43, 6,12, 6,{-74, 31,  5},{ 69, -4,48}},
    {28.94f,22, 14,-3,-5,-4,{-81, 17,-13},{101, -9,43}},
    {29.27f, 7, -6,-6,-8,-6,{-94,-18, 28},{120,-37,34}},
    {29.67f, 0,-24, 2, 1, 3,{-87,-34, 44},{ 85,-15,57}},
    {30.05f, 8,  6, 3, 6, 4,{  2,-53, 65},{ 41,-24,65}},
    {30.36f,14, 18,-5, 4,-1,{  3,-50, 67},{ 36,-25,68}},
    {30.75f, 0,  3,-6, 0, 0,{-56,-21, 68},{ 59, -3,47}},
    {31.3f,-13,  0,-2, 0, 3,carry,loose}
};
constexpr Key ward[]{
    {0,-13,0,-2,0,3,carry,loose},
    {.5f,-24,-41,-7,10,-5,{-92,10,37},{49,2,54}},
    {1.09f, 3,19, 6,-6, 5,{-77,-3,47},{11,-59,58}},
    {1.48f,32,64, 7,-13,5,{-68,8,41},{92,-84,63}},
    {1.94f,55,71, 2,-7, 3,{-58,18,31},{108,-37,31}},
    {2.55f,86,91,-4, 3,-4,{-68,31,23},{81,19,14}},
    {3.33f,139,160,0,0,-2,{-62,38,19},{74,38,15}},
    {3.91f,169,139,5,-3,4,{-64,32,30},{81,21,21}},
    {4.55f,103,65,-3,-3,-3,{-77,19,39},{96,6,38}},
    {5.12f,11,-11,-6,5,-4,{-89,-8,46},{85,13,35}},
    {5.8f,-13,0,-2,0,3,carry,loose}
};

inline void pose(const Frame& f,Rig& r,NymphMotion& s) {
    Frame still=f;still.scene=Scene::Idle;
    r=solve(still);
    const float age=float(f.pose.age),end=float(duration(f.scene));
    if(age>=end)return;
    const bool opening=f.scene==Scene::NymphEntry,ride=f.scene==Scene::NymphSwing;
    const float t=age+(opening?5.20f:ride?12.50f:0.f);
    const float w=opening?1-ramp(t,13,13.8f):window(age,0,ride?.67f:.42f,end-.63f,end);
    s.scene=f.scene;s.weight=w;s.t=t;s.age=age;
    if(w==0)return;
    auto sample=[&](float at){return opening?Track<Key>(entry,at):ride?Track<Key>(swing,at):Track<Key>(ward,at);};
    auto now=sample(t);
    float turn=now(&Key::body);
    const float sweep=sample(t-.148f)(&Key::body)-turn;
    s.lag=w*std::clamp(.57f*sweep,-58.f,42.f);
    s.palm[0]=now(&Key::wreath);s.palm[1]=now(&Key::free);
    s.tip[0]={-3,18,6};s.tip[1]={16,9,6};
    float lift=0,lean=0;
    if(opening){
        s.zoom=1-w*(.082f+.095f*window(t,5.24f,5.91f,6.75f,8.5f));
        s.slide=-130*(1-ramp(t,5.12f,6.26f))-28*window(t,5.1f,6.1f,7.11f,8.43f);
        s.flare=.65f*window(t,5,5.57f,5.95f,6.62f)+window(t,11.87f,12.31f,12.43f,12.98f);
        lift=8*window(t,5.1f,5.6f,7.16f,7.85f)+15*window(t,10.05f,10.72f,11.72f,12.04f)
             +18*window(t,12,12.26f,12.5f,12.93f);
        s.hoop=1;
        float offer=window(t,8.45f,9.1f,9.52f,9.96f);
        s.tip[1]=lerp({18,11,5},{17,-7,5},offer);
        s.tip[1]=lerp(s.tip[1],{-17,2,8},window(t,9.62f,10.15f,11.84f,12.16f));
        s.tip[0]=lerp(s.tip[0],{-16,5,9},window(t,12.18f,12.67f,12.97f,13.65f));
    } else if(ride){
        s.seat=window(t,12.63f,13.42f,28.46f,29.3f);
        const float pumping=1-.86f*ramp(t,17.6f,20.4f);
        s.pendulum=s.seat*std::cos(1.59f*(t-13.68f))*pumping;
        s.trailing=.19f*std::sin(1.59f*(t-13.68f))*pumping;
        s.kick=s.seat*(.5f*pumping+.5f*s.pendulum+.08f);
        float lap=window(t,24.44f,25.38f,28.22f,29.06f);
        s.palm[1]=lerp(s.palm[1],{94,-21,62},lap);
        s.zoom=1-w*(.16f-.092f*window(t,14.53f,15.68f,16,16.62f)
                           -.075f*window(t,18.43f,20.52f,27.62f,28.65f));
        s.slide=-21*s.seat+57*s.pendulum-39*window(t,17.94f,18.83f,19.46f,20.15f);
        s.drop=(49-16*s.pendulum*s.pendulum)*s.seat;
        lean=.65f*s.pendulum-.53f*window(t,14.6f,15.44f,15.71f,16.74f)
            -.42f*window(t,27.86f,28.54f,28.62f,29.14f);
        lift=27*window(t,28.41f,29.16f,29.25f,29.66f);
        s.flare=.32f*window(t,28.6f,29.29f,29.5f,30.13f);
        s.hoop=1-window(t,12.54f,13.17f,18.1f,18.9f);
        s.grasp=window(t,19.32f,19.62f,30.16f,30.42f);
        s.tip[0]=lerp({-7,15,5},{-9,-1,18},window(t,14.92f,15.54f,15.78f,16.47f));
        float kiss=window(t,20.49f,21.25f,22.01f,22.49f)+window(t,25.22f,25.83f,27.6f,28.1f);
        s.tip[0]=lerp(s.tip[0],{5,-16,-8},kiss);
        s.tip[1]=lerp({9,-8,12},{5,16,10},s.grasp);
    } else {
        s.zoom=1-.16f*window(t,.19f,1.22f,4.49f,5.6f);
        s.hoop=1;
        s.tip[1]=lerp(s.tip[1],{9,-12,10},window(t,.41f,1.1f,1.56f,2.01f));
    }
    s.drop-=lift;
    s.drop-=16*(1-s.zoom);
    // Resolve the end of the full turn in its last revolution so the
    // transition to the breathing loop never winds the dancer backwards.
    r.yaw=blend(r.yaw+(opening && t>12.45f?360.f:0.f),turn,w);
    r.twist=blend(r.twist,now(&Key::lean)+.22f*r.breath,w);
    r.tilt=blend(r.tilt,now(&Key::tilt),w);
    r.look=w*(now(&Key::head)-turn);
    r.nod=blend(r.nod,now(&Key::nod)/32,w);
    r.skirt=blend(r.skirt,-.46f*r.twist+.65f*r.breath,w);
    r.leanBack=lean;
    r.belt.x=blend(r.belt.x,399.f,w);
    r.amount=w;
    r.chin=mix(r.chin,r.belt+V{0,-175+r.breath+4*r.nod}.turn(r.twist),w);
    // The ring is rendered from the receiving palm during the exchange.
    r.caseScale=blend(1,s.hoop*(ride?1-window(t,12.65f,13.16f,30.12f,30.39f):1),w);
}

// Shared by the knee solver and the fabric resting on the thigh.
inline Rotation swingThigh(float kick){return Rotation(73+15*kick);}

// Keep each support fixed in view space as the hips pass over it. When
// pointing the foot, pivot the shoe at the ball, not at the top of the calf.
struct Step {float t,x,z,height,pitch,bearing;};
constexpr Step left[]{
    {5.2f, 20,  5,21,26,154},{5.6f, 14,4,0,12,170},{6.02f,17, 4,0,10,179},
    {6.32f, 5, 8,15,36,165},{6.68f,1,5,0,19,132},{7.15f,1,5,0,36,132},
    {7.46f,-8,26,14,30,78},{7.93f,-13,10,0,7,-12},{9.51f,-13,10,0,7,-12},
    {9.88f,-25,12,13,22,-40},{10.22f,-10,7,0,9,-57},{11.87f,-10,7,0,9,-57},
    {12.12f,7,9,16,29,75},{12.28f,15,4,11,38,186},{12.47f,-7,12,6,33,338},
    {12.68f,-15,9,0,8,351},{13.8f,-15,9,0,0,351}
};
constexpr Step right[]{
    {5.2f,-22,-8,0,7,150},{5.64f,-38,-9,37,37,181},{6.02f,-9,-7,17,29,192},
    {6.38f,-7,-4,0,16,163},{6.77f,-7,-4,0,16,163},{7.1f,11,-6,13,31,110},
    {7.53f,15,-8,0,8,65},{7.89f,16,-9,11,21,29},{8.38f,28,-10,0,2,13},
    {9.68f,28,-10,0,2,13},{10.15f,10,-6,0,11,-23},{10.58f,13,-4,8,19,-30},
    {11.14f,-8,21,29,37,-31},{11.54f,-5,17,21,28,-23},{11.95f,11,-8,0,10,6},
    {12.12f,12,-6,4,22,118},{12.23f,-37,-26,25,31,226},{12.32f,-56,-4,19,19,270},
    {12.42f,-40,23,14,16,303},{12.67f,9,12,0,21,359},
    {13.29f,24,-9,0,3,371},{13.8f,28,-11,0,0,372}
};
inline void leg(const NymphMotion& s,const Rig& r,int i,P hip,P& knee,P& ankle,float& toes,float& turnout) {
    if(s.weight<=0)return;
    const float t=s.t,d=i?1.f:-1.f;
    const bool opening=s.scene==Scene::NymphEntry,ride=s.scene==Scene::NymphSwing;
    float lift=0,angle=0,heading=d*11,x=i?25.f:-15.f,z=-9*d;
    if(opening){
        auto step=i?Track<Step>(right,t):Track<Step>(left,t);
        x=step(&Step::x);z=step(&Step::z);lift=std::max(0.f,step(&Step::height));
        angle=step(&Step::pitch);heading=step(&Step::bearing);
    } else if(ride) {
        float point=window(t,28.48f,29.16f,29.29f,29.85f);
        x+=(i?36:-4)*point;angle+=27*point;lift=i?17*point:0;
    } else {
        float a=window(t,i?1.55f:2.12f,i?2.24f:2.74f,i?4.07f:3.63f,i?4.74f:4.32f);
        float b=window(t,i?2.85f:3.24f,i?3.43f:3.88f,i?3.72f:4.31f,i?4.38f:5.02f);
        heading+=85*a+73*b;
        x+=d*(-14*a-22*b);
        z+=d*(-13*a+21*b);
        lift=4*(a*(1-a)+b*(1-b))*23;
        angle=.87f*lift;
    }
    const float turn=std::remainder(heading-r.yaw,360.f);
    auto roll=Rotation(-angle);
    auto offset=roll.pitch(Rotation(turn).yaw({0,64,22}));
    P joint=P{95,208,0}+Rotation(-r.yaw).yaw({x,265-lift,-d*7+z})-offset;
    P shin=joint+roll.pitch({0,41,0})-hip;
    P guide=P{0,0,1}-shin.normal()*shin.normal().z;
    float bend=std::sqrt(std::max(0.f,219.f*219.f-shin.dot(shin)))*.36f;
    P cap=hip+shin*.46f+guide.normal()*(7+bend);
    if(s.seat>0){
        // Fold the thighs over the bough. The trailing leg starts its
        // downswing later, keeping both the knee and the instep visible.
        float settle=window(t,18.15f,19.94f,28.23f,29.1f);
        float rock=std::sin(2.1f*t+.68f*d);
        float lower=4+63*s.kick-(1.8f+8.8f*s.kick)*d;
        lower+=settle*((6.7f+2.1f*rock)*d+2.6f*rock);
        // Ease from a hanging foot to a pointed instep at the apex.
        // The model's last 41 units of calf belong to the shoe mesh.
        float point=23+44*s.kick+16*s.trailing+settle*3.3f*std::sin(2.1f*t+.68f*d-.6f);
        Rotation calf(lower);
        // Leave space for two calves and a narrow gap at the ankle,
        // including when the view is straight down the thighs.
        P bent=hip+swingThigh(s.kick).pitch({-d,96,0});
        P foot=bent+calf.pitch({-d+settle*1.9f*rock,80,2});
        cap=lerp(cap,bent,s.seat);
        joint=lerp(joint,foot,s.seat);
        angle=blend(angle,point-lower,s.seat);
    }
    knee=lerp(knee,cap,s.weight);
    ankle=lerp(ankle,joint,s.weight);
    toes=blend(toes,angle,s.weight);
    turnout=blend(turnout,blend(turn,6*d,s.seat),s.weight);
}

// Two-link inverse kinematics with an outward elbow pole. Keep the fingers
// fixed to the hoop even when the shoulder retreats in the opposite direction.
inline void arm(const NymphMotion& s,const Rig& r,int i,P belt,P& shoulder,P& elbow,P& wrist,P& fingers) {
    if(s.weight<=0)return;
    const float d=i?1.f:-1.f;
    P root=belt+Rotation(r.twist).roll({30*d,-73+r.breath/modelScale,1-17*r.leanBack});
    P palm=belt+s.palm[i],delta=s.tip[i];
    P target=palm-delta*.745f;
    P axis=(target-root).normal();
    float length=(target-root).length();
    constexpr float upper=56,fore=54;
    // A soft limit avoids a snap to a locked elbow at full extension.
    float extra=std::max(0.f,length-100);
    length=std::max(9.f,std::min(100.f,length)+extra/(1+extra/9.9f));
    target=root+axis*length;
    P pole={d*.42f,1,-.86f};
    P direction=(pole-axis*axis.dot(pole)).normal();
    float reach=(length*length+upper*upper-fore*fore)/(2*length);
    P bend=root+axis*reach+direction*std::sqrt(std::max(0.f,upper*upper-reach*reach));
    shoulder=lerp(shoulder,root,s.weight);elbow=lerp(elbow,bend,s.weight);
    wrist=lerp(wrist,target,s.weight);fingers=lerp(fingers,target+delta,s.weight);
}
} // namespace garden::summer
