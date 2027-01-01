#pragma once
#include "locomotion.h"
#include "touch.h"

namespace garden {
// A captured hand uses the same Idle scene throughout. Only the pose and
// actual desktop position change, never the autonomous action clock.
struct GuidedStep {
    float phase=0,weight=0,jog=0;
    int direction=1;

    Gait pose() const {
        auto g=gait::sample(false,phase,1,weight);
        if(jog<=0)return g;
        // Both tracks start at heel contact. Blend the ankles before solving
        // the knees, so the shins keep their length on the walk/jog boundary.
        const auto fast=gait::sample(true,phase,gait::jogScale,weight);
        auto mix=[&](float& a,float b){a+=(b-a)*jog;};
        mix(g.angle,fast.angle);
        mix(g.drop,fast.drop);mix(g.bank,fast.bank);
        mix(g.chest,fast.chest*.48f);mix(g.duck,fast.duck*.51f);
        mix(g.turn,fast.turn*.64f);
        for(int i=0;i<2;++i){
            auto& foot=g.foot[i];
            const auto& next=fast.foot[i];
            mix(foot.jointX,next.jointX);mix(foot.jointZ,next.jointZ);
            mix(foot.pitch,next.pitch);mix(foot.clearance,next.clearance);
            foot.pinZ=foot.pitch>0?-8.f:34.f;
            const float tilt=foot.pitch*radians;
            foot.jointY=gait::floorY-gait::ankleHeight*std::cos(tilt)
                       +foot.pinZ*std::sin(tilt)-foot.clearance;
            gait::solveKnee(foot,gait::hipY+g.drop);
        }
        return g;
    }
};

struct HandGuide {
    GuidedStep step{};
    float dwell=0,speed=0,blend=0;
    int intent=0;
    bool walking=false,moved=false;

    // Distances and velocities are in window widths and widths/second.
    // The free hand starts right of centre. Require the pointer to pass
    // the torso before turning left. Vertical arcs alone never move a pet.
    void advance(touch::Gesture& hand,float dt,double dx,double dy,
                 double& x,int size,int left,int right){
        const bool holding=hand.action==touch::Hold;
        const float aim=holding?float(dx/size)+hand.hit.x/canvas:0;
        const int dir=aim<0?-1:1;
        // End within the unturned hand's reach, including across the bib.
        const float rest=dir<0?.04f:.222f;
        const float start=dir<0?.274f:.316f;
        const float gap=std::abs(aim)-rest;
        const double room=dir<0?x-left:right-x;
        const bool pull=holding && room>0 && std::abs(aim)>start && std::abs(dx)>.165*size;
        if(!pull || intent!=dir)dwell=0;
        intent=pull?dir:0;
        if(pull)dwell+=std::min(dt,.05f);
        if(!holding || gap<=0 || dir!=step.direction || room<=0)walking=false;
        if(dwell>=.18f && (dir==step.direction || blend==0)){
            walking=true;step.direction=dir;
        }
        const double before=x;
        // Leave time for the shoulder to lead the first step. Keep the
        // heading through braking, and change sides only with planted feet.
        for(float remaining=dt;remaining>0;){
            float h=std::min(remaining,1/120.f);remaining-=h;
            blend=std::clamp(blend+(walking?h/.25f:-h/.285f),0.f,1.f);
            step.weight=gait::ramp(blend);
            // A quick reversal lets the leading shoe finish its landing.
            // Mouse-up holds the current window position.
            const bool braking=holding && !walking && dir!=step.direction && speed>0;
            if(!walking && !braking){speed=0;continue;}
            const float distance=braking?0.f:std::min(float(room/size),gap)-float(std::abs(x-before)/size);
            if(!braking && distance<=0){walking=false;speed=0;continue;}
            const float walk=float(gait::speed(false));
            const float jog=float(gait::speed(true))*gait::jogScale;
            const float target=walk+(jog-walk)*gait::ramp((distance-.14f)/.55f);
            const float limit=gait::brakingSpeed(target*step.weight,4.f,distance);
            speed+=std::clamp(limit-speed,-(braking?9.f:4.f)*h,3.2f*h);
            const float travel=braking?h*speed:std::min(distance,h*speed);
            const double old=x;
            x=std::clamp(x+step.direction*double(travel)*size,double(left),double(right));
            const float delta=float(std::abs(x-old)/size);
            step.jog=gait::ramp((speed-walk)/(jog-walk));
            const float stride=walk*gait::cycle(false)*(1-step.jog)+jog*gait::cycle(true)*step.jog;
            step.phase+=delta/stride;
            step.phase-=std::floor(step.phase);
            if(!braking && travel>=distance){walking=false;speed=0;}
        }
        moved|=before!=x;
        if(holding)hand.follow(float((dx-(x-before))*canvas/size),float(dy*canvas/size),dt,
                               step.direction*step.weight);
    }
};
}
