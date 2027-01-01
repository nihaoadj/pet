#pragma once
#include "choreography.h"
#include <vector>

namespace garden {
// The choreography uses 1.79 units per pixel of the 192 x 500 video crop.
// The belt is (399,453), +Y points down. Angles are in degrees.
struct V {
    float x=0,y=0;
    V operator+(V q) const {return {x+q.x,y+q.y};}
    V operator-(V q) const {return {x-q.x,y-q.y};}
    V operator*(float k) const {return {x*k,y*k};}
    float length() const {return std::hypot(x,y);}
    float angle() const {return std::atan2(y,x)*57.29577951f;}
    V turn(float deg) const {
        float c=std::cos(deg*.01745329252f),s=std::sin(deg*.01745329252f);
        return {c*x-s*y,s*x+c*y};
    }
};
inline float smooth(float v){v=std::clamp(v,0.f,1.f);return v*v*(3-2*v);}
namespace sitting {
constexpr float length=92.f,angle=1.3f,lift=11.f;
constexpr float stoolTop=323-lift;
inline const float fullDrop=length*(1-std::cos(angle))-lift;
// Take up the bend early so the torso doesn't accelerate into the stool.
inline float flex(float w){return angle*w*(1+.36f*(1-w));}
inline float drop(float w){return fullDrop*(1-std::cos(flex(w)))/(1-std::cos(angle));}
inline float reach(float w){return length*std::sin(flex(w));}
inline float lean(float w){return 4*w*(1-w);}
}
inline V mix(V a,V b,float t){return a+(b-a)*t;}
inline float blend(float a,float b,float t){return a+(b-a)*t;}

inline V rodDirection(Scene s,float age) {
    if(s==Scene::Sparkler)return V{-63,-54}.turn(34*std::cos(4.65f*age));
    float across=smooth((age-1.1f)/.7f)*smooth((3.46f-age)/.7f);
    return {-90+108*across,30};
}

// One key per two guide frames. Both arms share the foot-contact clock
// but have different arcs: the loaded hand crosses the bib, the free
// elbow leads on the return. Pitch is measured forward from vertical.
struct Swing {
    float upper,fore,palm;
    float elbowOut,wristOut; // distances outwards from the shoulder
    float boxPitch=0,boxYaw=0;
};
inline Swing runSwing(int side,float phase) {
    constexpr Swing loaded[]{
        {-67,-18,-13, 12, 20,-42,-27},
        {-58, -8, -8, 14, 23,-38,-32},
        {-32, 14,  4, 16, 32,-25,-47},
        {  2, 43, 27, 15, 25,  0,-65},
        { 27, 80, 59, 11,  4, 39,-72},
        { 38,104, 86,  7,-12, 79,-64},
        { 30,116,104,  6,-15,108,-58},
        { 11,108,100, 10,-10,118,-58},
        {-13, 83, 70, 15,  6, 91,-66},
        {-40, 48, 31, 17, 31, 37,-69},
        {-61, 12,  4, 14, 33, -5,-51},
        {-70,-12,-10, 12, 21,-32,-34}
    };
    constexpr Swing free[]{
        { 24,108, 81,  8,-13},
        { 10, 96, 71, 11, -6},
        {-14, 71, 49, 15, 10},
        {-39, 41, 20, 18, 24},
        {-60, 10, -2, 16, 23},
        {-77,-10, -9, 11, 15},
        {-81,-22,-21,  9, 12},
        {-66,-15,-22, 12, 16},
        {-40, 14,  1, 16, 24},
        {-10, 48, 26, 17, 20},
        { 14, 82, 54, 13,  3},
        { 26,104, 75,  8, -9}
    };
    constexpr int count=int(std::size(loaded));
    static_assert(count==std::size(free));
    const Swing* keys=side?free:loaded;
    float pos=phase*count;
    int j=int(pos)%count;
    // Periodic cubic B-spline. A reversal no longer introduces a sudden
    // acceleration at a sampled pose, including across the cycle seam.
    float t=pos-std::floor(pos),u=1-t;
    float prev=u*u*u,here=4-6*t*t+3*t*t*t;
    float next=4-6*u*u+3*u*u*u,after=t*t*t;
    auto at=[&](float Swing::*m) {
        return (prev*(keys[(j+count-1)%count].*m)+here*(keys[j].*m)+
                next*(keys[(j+1)%count].*m)+after*(keys[(j+2)%count].*m))/6;
    };
    return {at(&Swing::upper),at(&Swing::fore),at(&Swing::palm),
            at(&Swing::elbowOut),at(&Swing::wristOut),at(&Swing::boxPitch),at(&Swing::boxYaw)};
}

struct Arm {
    V shoulder,elbow,wrist,fingers;
};
struct Leg {
    V knee,ankle;
    float foot;
};
constexpr Arm neutralArm(V shoulder,actions::Reach hand,float side) {
    return {shoulder,{399+side*hand.ex,hand.ey},{399+side*hand.wx,hand.wy},{399+side*hand.fx,hand.fy}};
}
constexpr Arm home[2]{neutralArm({346,321},actions::caseHand,-1),
                     neutralArm({452,333},actions::freeHand,1)};
constexpr Leg stance[2]{{{363,666},{359,824},0},{{424,675},{434,810},0}};
#include "study_sketch.inl"
#include "study_pose.inl"
// Model units. The top is viewed slightly from above. All contact points
// sample the same plane, including the near and far edges of the wood.
constexpr float restSurface(float z){return 248.f-sitting::lift+.24f*(z-90);}
struct RestTrack {
    float lap=0,table=0,fold=0,reach=0,settle=0,asleep=0;
};
struct Rig {
    RestTrack nap{};
    DeskPose desk{};
    Arm arm[2];
    Leg leg[2];
    Gait gait;
    V belt{399,453},chin{};
    float twist=0,skirt=0,tilt=0,nod=0,amount=0,breath=0;
    float shine=0,yaw=0,caseScale=0,seat=0,lowering=0;
    float reach=0,liftCase=0,leanBack=0,heelKick=0,look=0;
};

inline Rig solve(const Frame& f) {
    const bool guided=f.scene==Scene::Idle && f.guided.weight>0;
    Scene s=guided?Scene::Walk:f.scene;
    const Pose p=s==Scene::Still?Pose{}:f.pose;
    const float a=float(s==Scene::Sleep?std::min(p.age,settleTime(f.restPose)):std::fmod(p.age,7200.));
    const float t=float(std::fmod(p.time,7200.));
    const float length=float(duration(s));
    auto from=[&](float at,float span) {return smooth((a-at)/span);};
    auto arc=[&](float start,float end) {
        float v=std::clamp((a-start)/(end-start),0.f,1.f);
        return std::sin(3.14159265f*v);
    };
    const bool walk=s==Scene::Walk,run=s==Scene::Run,travel=walk||run;
    const bool lift=s==Scene::Jump,fall=s==Scene::Toss,held=s==Scene::Carry;
    const float fade=travel?.29f:lift?.2f:.43f;
    float amount=from(0,fade);
    if(length>0 && !f.studying) amount*=smooth((length-a)/fade);
    if (fall || s==Scene::Slide) amount=1;
    if (s==Scene::Idle || s==Scene::Still || s==Scene::Land) amount=0;
    if(s==Scene::Sleep)amount=from(0,.83f);
    if(f.feedingNow())amount=f.meal().amount;
    auto studyPose=f.studyPose;
    if(s==Scene::Read && (!f.focused || !studyPose.active)){
        studyPose={};studyPose.time=a;
        float age=f.studying?std::fmod(a,35.f):a;
        studyPose.page=std::clamp((age-(f.studying?26.f:2.f))/1.2f,0.f,1.f);
    }
    if(s==Scene::Read)amount*=1-smooth(studyPose.finish);
    const float beat=std::sin(a*6.2f);
    const float breeze=std::sin(t*2.31f);
    Rig r;
    if(travel) {
        r.gait=guided?f.guided.pose():gait::pose(run,a,f.strideScale);
        amount=r.gait.weight;
    }
    r.amount=amount;
    actions::Key key{};
    const bool keyed=actions::pose(s,a,key);
    r.breath=breeze*2.2f;
    r.caseScale=s==Scene::Idle || s==Scene::Still || s==Scene::Toolbox || s==Scene::Lookout || travel || s==Scene::Sleep ?
        1.f:1-smooth(amount*1.9f);
    const float restWeight=1-amount;
    r.yaw=1.5f*breeze+float(p.gazeX)*2.f-13.f*restWeight;
    float head=0,torso=0,y=0,x=0,bow=0,hem=0;
    // A bent elbow is projected toward the viewer by shortening the arm
    // in the picture plane. Wrist and glove always share a joint.
    struct Gesture {float upper=9,fore=13,palm=2,depth=1;};
    Gesture hand[2];
    auto both=[&](Gesture g){hand[0]=hand[1]=g;};
    float kneeRaise[2]{},legSwing[2]{},footTurn[2]{};
    if(keyed) {
        x=key.hipX;y=key.hipY;torso=key.lean;head=key.head-key.lean;bow=key.pitch;hem=key.skirt;
        for(int i=0;i<2;++i){
            auto foot=i?key.r:key.l;
            kneeRaise[i]=foot.rise;legSwing[i]=foot.dx;footTurn[i]=foot.angle;
        }
        if(s==Scene::Kiss){r.shine=arc(1.55f,3.02f);r.yaw+=18*arc(1,3);}
        if(s==Scene::Think)r.yaw+=33*amount;
        if(s==Scene::Shy)r.yaw+=16*amount;
        if(s==Scene::Dance)r.yaw+=43*std::sin(3.23f*a)*amount;
        if(s==Scene::Lantern)r.yaw-=26*arc(2.1f,4.7f);
        if(s==Scene::Cheer)r.yaw-=32*arc(.79f,2.7f);
        if(s==Scene::Lookout) {
            float left=from(2.46f,1.12f)*(1-from(4.06f,.56f));
            float right=from(4.22f,.53f)*(1-from(5.07f,.55f));
            r.yaw+=amount*(-12.f+26*arc(.6f,2.12f)-29*left+49*right);
            r.look=amount*(-32*left+36*right-3*arc(.61f,1.92f));
        }
    } else switch(s) {
    case Scene::Sparkler: {
        float circle=a*4.65f;
        hand[0]={42+26*std::sin(circle),88+43*std::cos(circle),103+28*std::cos(circle),.9f};
        hand[1]={29,21,5,1};torso=-6;head=-8;hem=6*std::sin(circle);r.shine=1;break;
    }
    case Scene::Toolbox: {
        // Outfit preview, 0.7–3.5 s: dip, swing the toolbox, turn on
        // the planted foot, lift the free boot and settle back to idle.
        const float open=arc(.62f,1.30f),returning=arc(2.62f,3.03f);
        r.reach=from(1.01f,.315f)*(1-from(1.70f,.29f));
        r.liftCase=from(1.26f,.31f)*(1-from(1.73f,.18f));
        r.leanBack=from(2.06f,.23f)*(1-from(2.54f,.29f));
        r.heelKick=from(2.04f,.24f)*(1-from(2.56f,.26f));
        // Pause in profile during the lift, then gather the arms before
        // the rear view. Keep the yaw unwrapped through the last step.
        r.yaw+=84*from(.94f,.42f)-22*open+100*from(1.65f,.31f)
              +69*from(2.06f,.26f)+107*from(2.54f,.38f)+43*arc(2.86f,3.36f);
        hand[0]={12+29*open+18*returning,15+30*open+18*returning,8+32*open,1};
        hand[1]={18+39*open+32*returning,15+25*open+64*returning,9+49*open+98*returning,.96f};
        kneeRaise[1]=99*from(.96f,.39f)*(1-from(1.73f,.32f));
        kneeRaise[0]=129*r.heelKick;
        legSwing[0]=-27*returning;
        x=-16*arc(.58f,2.04f)+9*r.leanBack;
        y=28*arc(.51f,1.11f)-10*r.reach+19*arc(1.78f,2.18f);
        bow=.26f*open-.69f*r.liftCase-.31f*r.leanBack;
        head=6*breeze;torso=6-12*r.reach-7*r.leanBack;hem=5*breeze;
        break;
    }
    case Scene::Wave:
        hand[1]={68+5*beat,145+19*std::sin(12*a),161+25*std::sin(12*a-.35f),.96f};
        head=-12;torso=4;hem=-3;break;
    case Scene::Offer: case Scene::Eat: case Scene::Withdraw: case Scene::Present: case Scene::Accept: case Scene::Retract: {
        const auto m=f.meal();
        r.yaw+=amount*(8*m.followX-3*m.joy);
        r.look=amount*(12*m.followX+4*m.joy);
        x=7*m.followX;
        y=5*m.reach+3*m.bite+1.3f*m.chew-5*m.joy;
        torso=2*m.followX-1.6f*m.joy;
        head=3*m.followX-3*m.lift+1.3f*m.chew+9*m.joy;
        bow=.27f*m.followY+.31f*m.reach-.22f*m.lift+.15f*m.bite+
            .058f*m.chew-.23f*m.joy;
        if(f.serving.food==Food::Milk)bow-=.22f*m.bite;
        if(f.serving.food==Food::MilkTea)head+=3*m.lift;
        if(s==Scene::Present || s==Scene::Accept || s==Scene::Retract) {
            bow=.46f*(1-m.serve)-.11f*m.joy;
            head=6*m.serve+3*m.joy;
        } else {
            r.seat=m.sit;
            // Small independent weight shifts between bites.
            x+=2.5f*breeze*amount;
            head+=1.7f*std::sin(1.24f*t)*amount;
            if(f.serving.food==Food::IceCream)head+=m.chew*3.4f;
        }
        break;
    }
    case Scene::Read: case Scene::Gift:
        bow=s==Scene::Read?.75f:.12f;
        both({12,-103,-90,.75f});
        head=-11;
        if(s==Scene::Read){
            r.desk=studyGeometry(studyPose,amount,r.breath);
            bow=r.desk.bow;head=r.desk.tilt+.62f*breeze;
            r.look+=r.desk.look*amount;
        }
        break;
    case Scene::Stretch: {
        // Rise from the book, open the elbows, then let the wrists trail.
        for(int i=0;i<2;++i) {
            const float delay=i*.12f;
            const float open=from(.28f+delay,.94f)*(1-from(1.81f+delay,.93f));
            const float reach=from(.44f+delay,.96f)*(1-from(1.95f+delay,.86f));
            hand[i]={16+97*open,32+101*reach,29+109*reach,.96f};
        }
        const float inhale=arc(.32f,2.81f);
        bow=-.26f*inhale;head=6*inhale;torso=-4*inhale;y=-6*inhale;
        break;
    }
    case Scene::Yawn: {
        const float cover=from(.16f,.71f)*(1-from(2.12f,.84f));
        hand[1]={7+13*cover,12-153*cover,8-161*cover,.94f};
        head=-9*cover;bow=.46f*arc(1.6f,3.5f)-.21f*cover;
        y=7*arc(1.69f,3.5f);torso=3*cover;
        break;
    }
    case Scene::Sleep: {
        float inhale=std::sin(t*1.52f);
        r.breath=blend(r.breath,1.46f*inhale,amount);
        r.nap.asleep=from(float(settleTime(f.restPose))-.32f,.32f);
        if(f.restPose==RestPose::Standing){
            bow=.83f+.06f*inhale;head=15;torso=-3;y=8+2*inhale;break;
        }
        r.caseScale=1-from(.04f,.4f);
        r.seat=from(.09f,.89f);
        if(f.restPose==RestPose::Seated){
            r.nap.lap=from(.21f,.97f);
            bow=.85f*from(.56f,.93f)+.06f*inhale;
            head=-21*from(.58f,1.02f);torso=-6*r.seat;
            r.look=-22*r.seat;
            break;
        }
        auto& n=r.nap;
        n.table=from(.58f,.68f);
        n.reach=from(.14f,.96f);
        n.settle=from(1.08f,.64f);
        n.fold=.42f*from(.34f,1.09f)+.58f*from(1.35f,.98f);
        // The chest follows the arms. The head turns before it settles.
        bow=.54f*from(.22f,1.04f)+1.08f*from(1.47f,.95f)+.012f*inhale;
        head=-17*from(1.18f,1.12f);torso=-3*n.fold;
        r.look=27*from(.74f,1.27f);
        break;
    }
    case Scene::Walk: case Scene::Run: {
        const auto& g=r.gait;
        const int facing=guided?f.guided.direction:p.facing;
        r.yaw=(1.5f*breeze+float(p.gazeX)*2.f-13.f)*restWeight+facing*g.angle*amount;
        r.look=amount*(.22f*g.turn-(run?12.f:9.f)*facing);
        torso=g.bank;head=-.7f*g.bank;hem=-.6f*g.bank;
        x=g.sway*modelScale;y=g.drop*modelScale;
        bow=run?.61f+.07f*std::sin(g.foot[0].phase*12.56637f-.82f):.024f+.045f*g.trail;
        break;
    }
    case Scene::Land: r.belt.y+=31*arc(0,.25f)-4*arc(.19f,.38f);break;
    case Scene::Carry:case Scene::Toss:case Scene::Slide:
        both({held?25.f:61.f,held?30.f:92.f,held?24.f:94.f,.87f});
        torso=float(p.lean)*12;head=-torso*.44f;hem=-torso*.87f;
        legSwing[0]=-33+25*beat;legSwing[1]=31+25*beat;
        kneeRaise[1]=fall?56.f:19.f;kneeRaise[0]=held?23.f:12.f;
        y=s==Scene::Slide?26.f:0;break;
    default:break;
    }
    if(s==Scene::Read && f.focused){
        const float standing=smooth(studyPose.standing);
        r.seat=studyPose.sit>=0?smooth(studyPose.sit):
            feeding::ease((a-.12f)/.88f)*amount*(1-standing);
        r.yaw-=32*standing*amount;r.look-=12*standing*amount;
        if(studyPose.mode==study::Computer){
            r.yaw=blend(r.yaw,0,r.desk.fold);
            r.look=blend(r.look,r.desk.look,r.desk.fold);
        }
    }
    if(r.seat>0) {
        // The legs bend forward around the hip as the torso lowers. Both
        // soles stay at their normal height throughout the transition.
        r.lowering=sitting::drop(r.seat)*modelScale;
        r.belt.y+=r.lowering;
        // Move the shoulders over the knees before contact / lift-off.
        const float shift=sitting::lean(r.seat);
        r.leanBack-=.66f*shift;
        bow+=.22f*shift;
        head-=3.6f*shift;
        r.yaw-=13*r.seat;
        r.look+=8*r.seat;
        if(r.nap.fold>0){
            r.yaw*=1-r.nap.reach;
            r.look-=8*r.seat;
        }
    }
    const float follow=keyed?1.f:amount;
    r.belt=r.belt+V{x,y}*follow+V{7,0}*restWeight;
    // Lower the free shoulder. Keep head tilt independent of shoulder roll,
    // and preserve the exposed neck in both idle and the end of each track.
    r.twist=torso*follow+3.f*restWeight+.50f*breeze;
    r.tilt=(head+torso)*follow+(float(p.gazeX)*1.4f-2.f)*restWeight+.36f*breeze;
    r.nod=bow*follow+float(p.gazeY)*.043f*restWeight;
    r.skirt=hem*follow+1.9f*restWeight+.53f*std::sin(t*2.31f-.75f);
    auto upper=[&](V v){return r.belt+(v-V{399,453}).turn(r.twist)+V{0,r.breath};};
    r.chin=upper({399-18*restWeight,278})+V{0,6*r.nod+r.gait.duck*r.gait.weight*modelScale};
    if(r.nap.fold>0){
        float angle=1.042f*r.nap.fold;
        r.leanBack=-std::sin(angle)*4.52f;
        r.chin.y+=175*(1-std::cos(angle));
        r.chin.x-=9*r.nap.fold;
        r.twist*=1-.8f*r.nap.fold;
    }
    for(int i=0;i<2;++i){
        const float dir=i?1.f:-1.f;
        auto& b=r.arm[i];const auto& rest=home[i];
        b.shoulder=upper(rest.shoulder)-V{8*restWeight,0};
        if(amount==0 || s==Scene::Sleep || travel || f.feedingNow()) {
            b.elbow=upper(rest.elbow);
            b.wrist=upper(rest.wrist);
            b.fingers=upper(rest.fingers);
        } else if(keyed) {
            auto m=i?key.right:key.left;
            auto joint=[&](float dx,float py){return upper({399+dir*dx,py});};
            b.elbow=joint(m.ex,m.ey);
            b.wrist=joint(m.wx,m.wy);
            b.fingers=joint(m.fx,m.fy);
        } else {
            Gesture h=hand[i];
            auto axis=[&](float angle,float len) {return V{0,len}.turn(r.twist-dir*angle);};
            auto reach=[&](V restSegment,V target) {
                V segment=mix(restSegment.turn(r.twist),target,amount);
                // Bend outwards in transit. An almost vertical folded
                // forearm cannot rotate all the way through the torso.
                const float length=blend(restSegment.length(),target.length(),amount);
                segment.x+=dir*length*.2f*std::sin(amount*3.14159265f);
                if(segment.length()>length)segment=segment*(length/segment.length());
                return segment;
            };
            b.elbow=b.shoulder+mix((rest.elbow-rest.shoulder).turn(r.twist),axis(h.upper,120),amount);
            b.wrist=b.elbow+reach(rest.wrist-rest.elbow,axis(h.fore,106*h.depth));
            b.fingers=b.wrist+reach(rest.fingers-rest.wrist,axis(h.palm,58));
        }
        const float sway=std::sin(t*1.93f+i*1.2f)*restWeight;
        b.wrist.x+=1.6f*sway;
        b.fingers.x+=3.2f*sway;
        auto& leg=r.leg[i];
        V delta{legSwing[i],-kneeRaise[i]};
        // Keep the projected knee inside the rotating hem. Only the
        // exposed shin may swing out of the apron silhouette.
        const V hemCenter=r.belt+V{-6,259}.turn(r.skirt);
        leg.knee={std::clamp(stance[i].knee.x+follow*(x+delta.x*.42f),
                           hemCenter.x-56,hemCenter.x+56),
                  stance[i].knee.y+follow*(y*.63f+delta.y*.47f)};
        leg.ankle=stance[i].ankle+delta*follow;
        const float shin=(leg.ankle-leg.knee).angle()-(stance[i].ankle-stance[i].knee).angle();
        const float ground=smooth(-delta.y*follow/24);
        // Roll the boot with a raised shin, but keep a planted sole flat.
        leg.foot=blend(0,shin*.52f+footTurn[i]*follow*.19f,ground);
        leg.knee.y+=r.lowering;
        leg.ankle.y+=r.lowering;
        leg.ankle.x-=r.seat*(i?2.f:10.f);
    }
    if(f.scene==Scene::Idle) {
        // Keep the ground contact separate from the small weight shift.
        const auto& h=f.reaction;
        const float followHand=guided?1-amount:1;
        const V drift=V{h[touch::Lean],h[touch::Dip]}*followHand;
        r.belt=r.belt+drift*.56f;
        r.chin=r.chin+drift+V{0,8*h[touch::Pitch]};
        r.nod+=h[touch::Pitch];r.look+=h[touch::Look]*followHand;
        r.tilt+=h[touch::Roll]*followHand;r.twist+=drift.x*.11f;
        r.skirt-=drift.x*.08f;
        for(int i=0;i<2;++i) {
            auto& arm=r.arm[i];
            arm.shoulder=arm.shoulder+drift;
            arm.elbow=arm.elbow+drift*.77f;
            arm.wrist=arm.wrist+drift*.54f;
            arm.fingers=arm.fingers+drift*.48f;
            auto& l=r.leg[i];
            const float footLift=h[i?touch::RightFoot:touch::LeftFoot];
            const float step=footLift>0?h[touch::FootSwing]*(i?1.f:-1.f):0;
            l.knee=l.knee+drift*.28f+V{step*.28f,-footLift*.44f};
            l.ankle=l.ankle+V{step,-footLift};
            l.foot+=footLift*.37f;
        }
    }
    return r;
}
}
