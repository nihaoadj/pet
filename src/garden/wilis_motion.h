#pragma once
#include "model.h"

// Times are relative to 42.0 s in the updated costume video. Poses are
// expressed in the rotating torso frame. Positive Y is down.
namespace garden::tide {
inline float ramp(float t,float a,float b) {
    float u=std::clamp((t-a)/(b-a),0.f,1.f);
    return u*u*u*(10+u*(6*u-15));
}
inline float weight(float t){return ramp(t,0,.68f)*(1-ramp(t,9.15f,10.4f));}
struct Step {
    float time,hip,tilt,turn,nod;
    P left,right;
    // Unwrapped finger angles, measured from down. Keep their tangents
    // through the upward sweep and the return to the heart.
    float l,r;
};
constexpr Step dance[]{
    {0,0,0,0,0, {-40,95,10},{40,95,10},18,-36},
    {.39f,1,-4,8,-.17f, {-62,70,34},{44,89,1},30,-16},
    {.83f,8,-7,28,-.26f, {-87,31,52},{40,86,-9},77,-15},
    {1.09f,10,-3,34,-.30f, {-67,-1,77},{50,59,21},117,-29},
    {1.53f,13,4,36,-.49f, {-9,-65,76},{57,9,51},165,-89},
    {1.98f,13,6,32,-.57f, {0,-103,32},{61,-13,62},189,-106},
    {2.37f,13,8,23,-.54f, {16,-101,31},{59,-36,61},199,-120},
    {2.69f,11,8,13,-.41f, {36,-78,52},{11,-56,68},198,-161},
    {3.02f,9,4,7,-.12f, {33,-42,60},{-22,-38,64},191,-178},
    {3.35f,8,2,4,.12f, {30,-4,56},{-20,-6,62},193,-190},
    {3.85f,6,0,2,.31f, {27,18,53},{-24,15,62},199,-196},
    {4.22f,5,-1,1,.29f, {24,22,60},{-26,23,58},195,-201},
    {4.66f,3,-4,-4,.15f, {11,9,68},{5,38,44},244,-265},
    {5.0f,-4,-5,-8,-.11f, {-9,-68,68},{42,13,53},218,-328},
    {5.35f,-12,1,-12,-.35f, {-17,-105,19},{70,9,44},175,-397},
    {5.71f,-16,5,-8,-.44f, {-73,-69,34},{87,-5,35},135,-456},
    {6.03f,-19,7,-3,-.33f, {-91,-49,40},{78,-18,46},117,-469},
    {6.31f,-21,8,11,-.13f, {-59,-26,77},{57,-11,44},131,-493},
    {6.68f,-19,10,26,.17f, {8,-8,64},{37,16,22},187,-473},
    {7.14f,-18,9,30,.42f, {28,18,46},{45,43,38},211,-451},
    {7.76f,-15,7,27,.48f, {30,24,40},{46,49,35},204,-442},
    {8.06f,-11,4,23,.35f, {30,15,40},{43,55,41},210,-421},
    {8.36f,-7,1,13,.12f, {1,-15,57},{35,66,31},178,-405},
    {8.74f,-3,-3,3,-.06f, {-62,32,59},{36,84,22},104,-387},
    {9.18f,1,-2,-4,-.05f, {-64,66,39},{34,85,15},71,-385},
    {9.68f,0,1,-2,.02f, {-48,85,22},{35,90,11},34,-389},
    {10.4f,0,0,0,0, {-40,95,10},{40,95,10},18,-396}
};

// Fit one natural cubic to each channel. The tridiagonal solve runs
// once, shared by all roles. Acceleration is continuous at every knot.
inline constexpr int count=int(std::size(dance));
using Spline=std::array<Step,count>;
template<class T> inline void solveChannel(Spline& curvature,T Step::*member) {
    float c[count]{};
    for(int i=1;i<count-1;++i) {
        float a=dance[i].time-dance[i-1].time,b=dance[i+1].time-dance[i].time;
        float inv=1/(2*(a+b)-a*c[i-1]);
        c[i]=b*inv;
        auto prev=(dance[i].*member-dance[i-1].*member)*(1/a);
        auto next=(dance[i+1].*member-dance[i].*member)*(1/b);
        curvature[i].*member=((next-prev)*6-curvature[i-1].*member*a)*inv;
    }
    for(int i=count-2;i>0;--i)
        curvature[i].*member=curvature[i].*member-curvature[i+1].*member*c[i];
}
inline Spline coefficients() {
    Spline result{};
    for(auto m:{&Step::hip,&Step::tilt,&Step::turn,&Step::nod,&Step::l,&Step::r})
        solveChannel(result,m);
    solveChannel(result,&Step::left);solveChannel(result,&Step::right);
    return result;
}
inline Step sample(float t) {
    static const Spline second=coefficients();
    constexpr int n=count;
    int i=0;
    while(i+2<n && dance[i+1].time<t)++i;
    float h=dance[i+1].time-dance[i].time,v=std::clamp((t-dance[i].time)/h,0.f,1.f),u=1-v;
    auto curve=[&](auto key) {
        return dance[i].*key*u+dance[i+1].*key*v+
               (second[i].*key*(u*u*u-u)+second[i+1].*key*(v*v*v-v))*(h*h/6);
    };
    return {t,curve(&Step::hip),curve(&Step::tilt),curve(&Step::turn),curve(&Step::nod),
            curve(&Step::left),curve(&Step::right),curve(&Step::l),curve(&Step::r)};
}
inline float pulse(float t,float a,float b) {
    float x=std::clamp((t-a)/(b-a),0.f,1.f);
    return 64*x*x*x*(1-x)*(1-x)*(1-x);
}
inline float crossing(float t) {return ramp(t,5.14f,5.87f)-ramp(t,8.22f,9.04f);}
inline void plant(const Rig& r,int i,float t,float raise,P pivot,P& knee,P& ankle) {
    // Turn the waist over the planted foot, in world space.
    float w=weight(t),cross=i?crossing(t):0;
    ankle.z+=cross*35;
    ankle=pivot+Rotation(-r.yaw*w).yaw(ankle-pivot);
    knee.z+=w*(.7f*raise+6.f)+cross*20;
    knee=pivot+Rotation(-r.yaw*w*.62f).yaw(knee-pivot);
}
inline Rig pose(const Frame& f,Rig r,float t) {
    if(f.scene==Scene::WilisBloom){auto idle=f;idle.scene=Scene::Idle;r=solve(idle);}
    float rest=1-r.amount;
    float clock=f.scene==Scene::Still?0:float(std::fmod(f.pose.time,7200.));
    r.yaw+=rest*8;
    r.twist-=1.8f*rest;
    r.chin.x+=4*rest;
    float breath=std::sin(2.31f*clock-.52f);
    r.chin.y+=1.28f*rest*breath;
    r.tilt+=rest*(1.53f*std::sin(1.38f*clock)+.56f*breath);
    r.look+=rest*2.68f*std::sin(1.38f*clock+.19f);
    if(f.scene==Scene::Toolbox) {
        // Follow the raised bag with the eyes before lifting the chin.
        // The profile at 131.5 s has a nearly vertical upper lip.
        r.nod+=r.reach*(.275f+.13f*r.liftCase);
    }
    if(r.gait.weight>0) {
        // The neck damps the double vertical impulse of each stride.
        float wave=r.gait.foot[0].phase*6.2831853f;
        float k=r.gait.weight*(r.gait.run?1.f:.42f);
        r.chin.y-=k*(5.4f*std::cos(2*wave-1.37f)+1.48f*std::sin(2*wave-.25f));
        r.tilt+=k*2.13f*std::sin(wave-1.15f);
        r.nod-=k*.042f*std::cos(2*wave-.47f);
    }
    if(t<0 || t>=float(duration(Scene::WilisBloom)))return r;
    Step q=sample(t),lead=sample(t+.11f),lag=sample(t-.16f);
    float k=weight(t);
    float high=pulse(t,.8f,2.98f)+pulse(t,4.72f,6.26f);
    float dip=pulse(t,2.97f,4.96f)+pulse(t,6.25f,8.84f);
    r.belt.x+=lead.hip*k;
    r.belt.y+=k*(8*dip-6*high+3.2f*pulse(t,4.35f,5.33f));
    r.twist=blend(r.twist,-.325f*q.hip+1.76f*breath+1.5f*dip,k);
    r.yaw=blend(r.yaw,q.turn,k);
    r.skirt=blend(r.skirt,-.53f*r.twist+.34f*(lag.turn-q.turn),k);
    r.chin=mix(r.chin,r.belt+V{-10+.16f*lead.turn,-175+r.breath+5*lead.nod}.turn(r.twist),k);
    r.tilt=blend(r.tilt,.79f*lead.tilt+.21f*q.tilt,k);
    r.nod=blend(r.nod,lead.nod,k);
    r.look=blend(r.look,lead.turn-q.turn-.38f*lead.turn-4+1.7f*breath,k);
    r.caseScale=1-ramp(t,0,.5f)+ramp(t,9.55f,10.4f);
    // First the free heel opens, then the right foot crosses in front.
    // Lift during transfer only, with a planted pause between steps.
    float open=ramp(t,.44f,1.15f)-ramp(t,4.63f,5.24f);
    float cross=crossing(t);
    float left=pulse(t,.41f,1.21f)+pulse(t,4.54f,5.31f);
    float right=pulse(t,5.06f,5.94f)+pulse(t,8.14f,9.09f);
    r.leg[0].ankle=r.leg[0].ankle+V{-31*open,-18*left};
    r.leg[0].knee=r.leg[0].knee+V{-16*open+6*left+q.hip*.36f,-8*left+4*dip};
    r.leg[1].ankle=r.leg[1].ankle+V{-32*cross,-24*right+10*cross};
    r.leg[1].knee=r.leg[1].knee+V{-18*cross+9*right+q.hip*.37f,-12*right+6*dip};
    return r;
}

inline void arms(const Rig& r,int i,float t,float clock,P waist,
                 P& shoulder,P& elbow,P& wrist,P& fingers) {
    float rest=1-r.amount,d=i?1.f:-1.f;
    float breeze=std::sin(2.31f*clock-.59f),wave=std::sin(1.38f*clock-.71f);
    P anchor=waist+Rotation(r.twist).roll({d*29-4,-70+r.breath/modelScale,3});
    shoulder=shoulder+(anchor-shoulder)*rest;
    P mid=shoulder+P{d*(14+1.6f*wave),52+breeze,1+1.1f*breeze};
    P hand=mid+(i?P{23+1.8f*wave,44+breeze,13+wave}:P{-27-wave,42-breeze,15});
    P tips=hand+(i?P{20,19+2*breeze,3}:P{-9,23,8});
    elbow=elbow+(mid-elbow)*rest;
    wrist=wrist+(hand-wrist)*rest;
    fingers=fingers+(tips-fingers)*rest;
    if(t>=0) {
        auto q=sample(t),follow=sample(t-.07f);
        float k=weight(t);
        P reach=i?q.right:q.left;
        float lift=ramp(-reach.y,-10,90);
        shoulder=shoulder+P{-d*2*lift,-6*lift,2.2f*lift}*k;
        // Give the last centimetre of extension a soft limit. An abrupt
        // clamp at full reach used to snap the elbow on both high notes.
        float len=reach.length();
        float gap=110.7f-len;
        float distance=110.7f-.5f*(gap+std::sqrt(gap*gap+32));
        P axis=reach.normal();
        // The pole stays clear of the reach axis as the wrists
        // converge at 3.08 s. Crossing it reverses the elbow plane.
        P pole{d*(.75f+.21f*lift),1.04f-.69f*lift,-.19f};
        P guide=(pole-axis*axis.dot(pole)).normal();
        float along=(distance*distance+58*58-54*54)/(2*distance);
        P joint=axis*along+guide*std::sqrt(std::max(0.f,58*58-along*along));
        P target=axis*distance;
        float angle=i?follow.r:follow.l;
        P palm=Rotation(angle).roll({0,25,4+5*std::sin(t*2.2f-.4f*i)});
        // Blend each direction separately so the palms retain volume
        // during the handoff to the resting flower grip.
        auto bone=[&](P a,P b) {
            return (a+(b-a)*k).normal()*blend(a.length(),b.length(),k);
        };
        P base=elbow-shoulder,fore=wrist-elbow,tip=fingers-wrist;
        elbow=shoulder+bone(base,joint);
        wrist=elbow+bone(fore,target-joint);
        fingers=wrist+bone(tip,palm);
    } else if(r.gait.weight>0) {
        float w=r.gait.weight,phase=r.gait.foot[0].phase;
        float spread=w*(i?7.f:17.f);
        P upper=elbow-shoulder,lower=wrist-elbow,handAxis=fingers-wrist;
        if(r.gait.run) {
            auto now=runSwing(i,phase);
            auto fore=runSwing(i,phase+.975f);
            auto palm=runSwing(i,phase+.941f);
            lower=Rotation((fore.fore-now.fore)*w).pitch(lower);
            handAxis=Rotation((palm.palm-now.palm)*w).pitch(handAxis);
        }
        auto open=[&](P p,float dx){return (p+P{d*dx,0,0}).normal()*p.length();};
        elbow=shoulder+open(upper,spread*.55f);
        wrist=elbow+open(lower,spread*.45f);
        fingers=wrist+handAxis;
    }
}
} // namespace garden::tide
