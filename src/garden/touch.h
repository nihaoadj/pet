#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

namespace garden::touch {
// Keep 0..2 stable: these are also the journal and reward identifiers.
enum Part : int { Miss=-1, Head, Cheek, Hand, Gift, Coat, Shoe, Prop };
struct Hit {
    Part part=Miss;
    int side=1;
    float x=0,y=0; // pressed point relative to the resting belt, in canvas units
    bool canHold() const {return part>=Head && part<=Hand;}
    // The clothing edge keeps its own response. A visible hand or prop
    // already won the material hit test, even in front of the waist.
    bool center() const {return part==Coat && std::abs(x)<=52 && y>=-160 && y<=207;}
    bool interactive() const {return part!=Miss && part!=Gift;}
};
enum Action : int {
    Nod, Tilt, Shake, Dodge, Glance, Peek, Invite, Wave, Beckon,
    Tidy, Bow, Stretch, Tuck, Tap, Shift, Lift, Inspect, Show,
    Stroke, Nuzzle, Hold, Clap, Loaded, Press, Rest
};
constexpr int tapCount=18;
constexpr double threshold=.5;
constexpr float inviteTime=2.65f;
// The desktop already divides its animation clock on high-refresh displays.
// Pose reuse is only needed for fast translations, never for a held palm.
constexpr int skipPoses(int hz,bool translation){
    return translation?std::max(0,(hz+47)/96-1):0;
}
constexpr int group(Part part){return part>Gift?int(part)-1:int(part);}
// Only test the drag threshold while the press is undecided. A completed
// hold owns this press until mouse-up, even if its animation is interrupted.
inline bool startDrag(int dx,int dy,int width,int height,int size,bool pendingHold,bool locked){
    if(locked)return false;
    const int slack=pendingHold?std::clamp(int(std::round(size*.036f)),5,10):0;
    return std::abs(dx)>=std::max(width,slack) || std::abs(dy)>=std::max(height,slack);
}
inline float ease(float t){
    t=std::clamp(t,0.f,1.f);return t*t*(3-2*t);
}
enum Channel {
    Roll, Pitch, Look, Lean, Dip, Raise, WaveAngle, Spread, Push, Reach, Curl,
    Bib, Bag, Outward, LeftFoot, RightFoot, FootSwing, Clasp, AimX, AimY, Count
};
using Sample=std::array<float,Count>;
inline Sample mix(const Sample& a,const Sample& b,float w){
    Sample out{};
    for(int i=0;i<Count;++i)out[i]=a[i]+(b[i]-a[i])*w;
    return out;
}
// The elbow leads the wrist. The neck follows the torso on the way back.
// All envelopes use real time, including a release between two display ticks.
inline Sample perform(Action action,int side,float t,float x=0,float y=0){
    Sample r{};
    const float d=float(side);
    auto arc=[&](float start,float rise,float hold,float fall){
        const float p=t-start;
        return ease(p/rise)*(1-ease((p-rise-hold)/fall));
    };
    const float a=arc(0,.24f,.09f,.53f),b=arc(.075f,.33f,.10f,.54f);
    const float c=arc(.08f,.41f,.26f,.61f);
    auto head=[&](float roll,float pitch,float look){r[Roll]=roll;r[Pitch]=pitch;r[Look]=look;};
    auto body=[&](float lean,float drop){r[Lean]=lean;r[Dip]=drop;};
    switch(action){
    case Nod:
        head(-2*d*b,.31f*a-.052f*arc(.4f,.17f,0,.28f),4*d*b);body(0,5*b);break;
    case Tilt:
        head(11*d*c,-.08f*b,8*d*b);body(7*d*b,0);break;
    case Shake:
        head(3*d*b,.08f*b,13*d*std::sin(10*t)*c);body(-4*d*b,1*b);break;
    case Dodge:
        head(-9*d*a,.10f*b,-8*d*a+10*d*arc(.38f,.23f,.03f,.47f));body(-12*d*a,4*b);break;
    case Glance:
        head(-3*d*c,-.04f*b,18*d*b);body(-3*d*a,0);break;
    case Peek:
        head(7*d*b,-.14f*c,10*d*c);body(12*d*c,5*a-2*b);break;
    case Invite:{
        const float w=arc(0,.5f,inviteTime-.5f,.61f);
        r[Raise]=w;r[Spread]=arc(.15f,.36f,inviteTime-.51f,.41f);
        r[WaveAngle]=w*(5+3*std::sin(4*t));head(-4*w,-.065f*w,7*w);body(4*w,-3*w);break;
    }
    case Wave:
        r[Raise]=c;r[Spread]=c;r[WaveAngle]=31*std::sin(14*t)*c;head(-6*b,-.05f*b,4*c);body(5*b,0);break;
    case Beckon:
        r[Reach]=c;r[Curl]=c*(.56f-.41f*std::cos(14*t));head(6*b,.13f*b,6*c);body(6*b,3*b);break;
    case Tidy:
        r[Bib]=c;head(4*c,.35f*b,4*c);body(0,3*b);break;
    case Bow:
        head(-3*c,.40f*b,0);body(-4*b,17*a);r[Bib]=.82f*b;break;
    case Stretch:
        head(-6*b,-.19f*c,-6*c);body(0,-7*c);r[Outward]=c;r[Spread]=b;break;
    case Tuck: case Tap: case Shift:{
        const bool step=action==Tuck,second=action==Tap;
        float u=step?arc(.10f,.21f,.09f,.38f):second?
            arc(.09f,.15f,0,.18f)+arc(.45f,.15f,0,.18f):c;
        r[side<0?LeftFoot:RightFoot]=u*(step?32:second?13:7);
        r[FootSwing]=u*(step?-13:second?4:24);body(-d*(step?15.f:second?8.f:20.f)*b,6*a);
        head(6*d*c,.25f*b,10*d*b);break;
    }
    case Lift: case Inspect: case Show:
        r[Bag]=action==Lift?a:action==Inspect?.62f*c:.92f*c;
        r[Outward]=action==Show?c:0;
        head(action==Inspect?-10*c:4*b,action==Inspect?.34f*c:.08f*a,-(action==Show?5:16)*b);
        body(action==Inspect?-8*b:5*b,3*b);break;
    case Stroke:{
        const float sway=std::sin(4.7f*t),breath=std::sin(3.1f*t);
        // Fade the idle nuzzle as the user takes the lead. A neck turn
        // follows a horizontal stroke and a nod follows vertical movement.
        const float rest=1-.74f*std::abs(x);
        head((3*d+4.8f*sway)*rest+13*x,.09f+.063f*breath+.18f*y,14*x+sway*2*rest);
        body(12*x+3*rest*std::sin(4.7f*t-.51f),2.5f+2*breath+6*y);break;
    }
    case Nuzzle:
        head(d*(7+1.7f*std::sin(4*t))+x*6,-.05f+.09f*y,9*d+8*x);
        body(7*d+x*6,2*std::sin(3*t)+4*y);break;
    case Hold:
        r[Clasp]=1;r[AimX]=x;r[AimY]=y;r[Curl]=.86f+.09f*std::sin(3.2f*t);
        head(4*d,.06f+.035f*std::sin(3*t),8*d);body(4*d,1.8f*std::sin(3*t));break;
    case Loaded:
        r[Bag]=.2f+.04f*std::sin(3*t)-.16f*y;
        head(-5+x*5,.12f+.07f*y,-9+6*x);body(-4+x*7,1.7f*std::sin(3*t)+4*y);break;
    case Clap:{
        const float w=1-ease((t-.32f)/.57f);
        r[Raise]=w;r[Spread]=w;r[Push]=arc(0,.13f,0,.23f)-.42f*arc(.16f,.15f,0,.25f);
        r[WaveAngle]=w*(5-12*r[Push]);head(-5*w,-.12f*a,7*w);
        body(4*w+5*r[Push],-3*w-8*arc(.05f,.19f,.02f,.32f));break;
    }
    case Press:
        head(1.9f*d,.04f,2*d);body(0,1);break;
    case Rest:break;
    }
    return r;
}

// Small, per-window sequence. Neither the daily ledger nor the autonomous
// animation RNG is used for cosmetic reactions.
struct Sequence {
    uint32_t seed=0;
    int last[6]{-1,-1,-1,-1,-1,-1},prior[6]{-1,-1,-1,-1,-1,-1};
    uint32_t next(){
        seed=1664525u*seed+1013904223u;
        return seed>>8;
    }
    Action tap(Part part){
        int k=group(part);
        int n=(k==2 && last[k]<0)?0:int(next()%3);
        while(n==last[k] || n==prior[k])n=(n+1)%3;
        prior[k]=last[k];last[k]=n;
        return Action(3*k+n);
    }
};

struct Gesture {
    Action action=Rest;
    Hit hit{};
    Sample from{};
    double started=0,acceptedAt=0;
    float fade=0,dx=0,dy=0,vx=0,vy=0;
    bool offered=false;
    bool active() const {return action!=Rest || fade>0;}
    bool continuous() const {return action==Stroke || action==Nuzzle || action==Hold || action==Loaded;}
    bool accepts(Hit target,double now) const {
        return action==Invite && target.part==Hand && target.side>0 &&
               now-started>=.39 && now-started<inviteTime;
    }
    Sample sample(double now) const {
        if(!active())return {};
        // A click just before timeout latches the palm until release.
        const float t=float(std::max(0.,(offered?acceptedAt:now)-started));
        const bool hand=action==Hold;
        auto target=perform(action,hit.side,t,hand?hit.x+dx:dx,hand?hit.y+dy:dy);
        if(hand){
            const float pull=std::tanh(dx/120),lift=std::tanh(dy/155);
            target[Lean]+=14*pull;target[Dip]+=6*lift;
            target[Roll]+=5*pull;target[Look]+=8*pull;target[Pitch]+=.13f*lift;
        }
        if(fade>0 && t<fade)return mix(from,target,ease(t/fade));
        return target;
    }
    void change(Action to,Hit target,double now,float ramp){
        from=sample(now);offered=false;hit=target;action=to;started=now;fade=ramp;dx=dy=vx=vy=0;
    }
    void begin(Hit target,double now){
        if(accepts(target,now)){
            offered=true;acceptedAt=now;hit=target;
        }else change(Press,target,now,.14f);
    }
    void hold(Hit target,double now){
        Action to=target.part==Hand?(target.side>0?Hold:Loaded):target.part==Cheek?Nuzzle:Stroke;
        change(to,target,now,.32f);
    }
    // Pointer deltas are in canvas units, independent of zoom and DPI.
    // Bound the input before filtering so even a jump across monitors
    // cannot build up travel to be repaid when the pointer returns.
    void follow(float x,float y,float dt,float heading=0){
        const bool hand=action==Hold;
        if(hand){
            // Turn the shoulder before reaching across the body. Leave
            // some flex in the elbow even at the longest walking stride.
            const float left=-42.f+165*std::min(0.f,heading);
            const float right=304.f-78*std::max(0.f,heading);
            x=std::clamp(x,left-hit.x,right-hit.x);
            y=std::clamp(y,-222.f-hit.y,162.f-hit.y);
        }else{
            x=std::tanh(x/92.f);y=std::tanh(y/112.f);
        }
        // Critically damped response. Limit the approach speed together
        // on both axes so a large diagonal sweep retains its direction.
        const float step=std::clamp(dt,0.f,.05f),omega=hand?32.f:26.f;
        const float decay=std::exp(-omega*step);
        float ex=x-dx,ey=y-dy;
        const float limit=hand?118.f:.87f;
        const float scale=limit/std::max(limit,std::hypot(ex,ey));
        auto advance=[&](float& p,float& v,float distance){
            const float delta=distance*scale;
            const float impulse=(v-omega*delta)*step;
            p+=delta+(impulse-delta)*decay;
            v=(v-omega*impulse)*decay;
        };
        advance(dx,vx,ex);advance(dy,vy,ey);
    }
    void end(double now){
        if(active())change(Rest,hit,now,.39f);
    }
    void tick(double now){
        if(!active() || continuous() || action==Press || offered)return;
        float span=action==Invite?inviteTime+.61f:action==Rest?fade:1.38f;
        if(now-started>=span)*this={};
    }
};
}
