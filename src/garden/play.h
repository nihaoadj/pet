#pragma once
#include "play_types.h"
#include "locomotion.h"
#include "../drag.h"
#include <cmath>
#include <algorithm>
#include <cstdint>

namespace garden::play {
inline Point operator+(Point a,Point b){return {a.x+b.x,a.y+b.y};}
inline Point operator-(Point a,Point b){return {a.x-b.x,a.y-b.y};}
inline Point operator*(Point a,float f){return {a.x*f,a.y*f};}
inline Point mix(Point a,Point b,float t){return a+(b-a)*t;}
inline float dot(Point a,Point b){return a.x*b.x+a.y*b.y;}
inline float length(Point a){return std::sqrt(dot(a,a));}
inline float unit(float v){return std::clamp(v,0.f,1.f);}
inline float ease(float v){v=unit(v);return v*v*(3-2*v);}
inline float span(float t,float a,float b){return ease((t-a)/(b-a));}
inline float sign(int side){return side?1.f:-1.f;}
inline bool intersects(Point a,Point b,Point c,Point d,float radius){
    Point start=a-c,delta=(b-d)-start;
    float f=unit(-dot(start,delta)/std::max(.000001f,dot(delta,delta)));
    return length(start+delta*f)<=radius;
}
inline bool throughRim(Point a,Point b,Point c,Point d){
    Point p=a-c,q=b-d;
    return p.y<0 && q.y>=0 && b.y>a.y && std::abs(mix(p,q,-p.y/(q.y-p.y)).x)<.115f;
}
struct Bounds {float left=0,right=1,top=0;};
struct Petal {
    Point pos{},last{};
    float phase=0,speed=0;
    bool active=false,gold=false;
};
enum class Phase { Prepare,Ready,Drag,Flight,Pickup,Return,Drop,Collect,Reveal,Finale };
constexpr float radius=.036f;
constexpr float pickupReach=.208f; // leave a ball's width beyond the forward knee
constexpr float chaseSpeed=float(gait::speed(true))*1.20f,homeSpeed=1.04f;
constexpr float ringRadius=.083f,ballHit=.055f,throwTime=1.04f;
// Seconds relative to crossing the centre. A visible overlap is required too.
constexpr float catchEarly=.100f,catchLate=.085f;
constexpr float ballWait=6.f,offerTime=.32f;

// All world positions are relative to the initial pet square. Only the
// transient offset moves, never the saved origin. Renderer supplies palms.
struct Round {
    Mode mode=Mode::None;
    Phase phase=Phase::Prepare;
    Pose pose{};
    Bounds bounds;
    Palms palms{};
    Point offset{},ball{},velocity{},ring{},grab{},goal{},previousBall{};
    DragMotion drag;
    std::array<Petal,8> drops{};
    unsigned seed=0;
    float lean=0;
    float elapsed=0,age=0,playTime=0,stepSpeed=0,steps=0,fall=0,next=0;
    float gather=0,gripDepth=0,thrownAt=0;
    int held=-1,count=0,answer=-1,chosen=-1,misses=0,streak=0,side=0,petals=0,gold=0,spawned=0;
    bool begun=false,finished=false,caught=false,falling=false,picked=false;
    bool missed=false,retrieving=false;
    const wchar_t* line=nullptr;
    Point exitFrom{};
    unsigned random(){return (seed=1664525u*seed+1013904223u)>>8;}
    void change(Phase to){phase=to;age=0;}
    void start(Mode m,unsigned key,Bounds area){
        *this=Round{};mode=m;seed=key;bounds=area;
    }
    Point rim()const{return (palms.hand[0]+palms.hand[1])*.5f;}
    bool hint()const{return misses>=2;}
    bool captured()const{return held>=0;}
    bool interactive()const{return phase==Phase::Ready || phase==Phase::Collect;}
    // Input and painting both sample the most recently presented flight.
    // Ignore unrelated clicks. A click on either target spends this attempt.
    bool catchable()const{
        return mode==Mode::Ball && phase==Phase::Return && !missed &&
               age>=throwTime-catchEarly && age<=throwTime+catchLate &&
               length(ball-ring)<=radius+ringRadius;
    }
    bool catchAt(Point p){
        if(mode!=Mode::Ball || phase!=Phase::Return || missed ||
           (length(p-ball)>ballHit && length(p-ring)>ringRadius))return false;
        if(!catchable()){
            missed=true;
            line=age<throwTime?L"早了一点，下次等绿圈！":L"差一点，下次早些哦！";
            return false;
        }
        ++count;caught=true;
        grab=ball;line=L"接得真稳！";change(Phase::Reveal);
        return true;
    }
    int hit(Point p)const{
        if(!interactive())return -1;
        if(mode==Mode::Ball)return length(p-palms.hand[pose.side])<.061f?pose.side:-1;
        if(mode==Mode::Petals){
            Point diff=p-rim();
            return std::abs(diff.x)<.148f && diff.y>-.077f && diff.y<.105f?0:-1;
        }
        for(int i:{0,1})if(length(p-palms.hand[i])<.074f)return i;
        return -1;
    }
    bool press(Point p,double at){
        if(captured())return false;
        held=hit(p);
        if(held<0)return false;
        if(mode==Mode::Ball){
            ball=palms.hand[held];grab=p-ball;drag.begin(p.x,p.y,at);
            begun=true;pose.prop=Prop::None;change(Phase::Drag);
        }else if(mode==Mode::Petals){
            grab=p-rim();goal=rim();
        }
        return true;
    }
    void move(Point p,double at){
        if(!captured())return;
        if(mode==Mode::Ball){
            drag.sample(p.x,p.y,at);
            ball={std::clamp(p.x-grab.x,bounds.left+radius,bounds.right-radius),
                  std::clamp(p.y-grab.y,bounds.top+radius,.90f)};
        }else if(mode==Mode::Petals){
            if(phase==Phase::Ready && std::abs(p.x-grab.x-rim().x)>.008f){
                change(Phase::Collect);falling=true;begun=true;
            }
            goal.x=std::clamp(p.x-grab.x,bounds.left+.39f,bounds.right-.39f);
        }
    }
    void release(Point p,double at){
        if(!captured())return;
        move(p,at);
        const int hand=held;held=-1;
        if(mode==Mode::Hands && hand==hit(p)){
            chosen=hand;
            begun=true;change(Phase::Reveal);
            if(hand==answer){++streak;misses=0;line=streak>=2?L"又猜到了！":L"对啦，给你！";}
            else {++misses;streak=0;line=L"咦？这只手是空的。";}
        }else if(mode==Mode::Ball){
            auto v=drag.velocity();
            float speed=float(std::hypot(v.x,v.y));
            float scale=speed>.001f?4.7f*std::tanh(speed/4.7f)/speed:0;
            velocity={float(v.x)*scale,float(v.y)*scale};
            picked=caught=missed=retrieving=false;
            thrownAt=elapsed;
            gather=stepSpeed=0;change(Phase::Flight);
        }
    }
    void finish(){
        if(phase==Phase::Finale)return;
        held=-1;falling=false;exitFrom=offset;change(Phase::Finale);
    }
    void walkTo(float target,float dt){
        // In a corner the edge of the transparent square may extend
        // beyond the work area. Keep the body and reaching palm visible.
        float margin=mode==Mode::Ball?.292f:0;
        target=std::clamp(target,bounds.left-margin,std::max(bounds.left-margin,bounds.right-1+margin));
        float dx=target-offset.x;
        float speed=std::clamp(dx*6,-1.65f,1.65f);
        const float accel=mode==Mode::Ball?(retrieving?4.f:9.6f):8.f;
        if(mode==Mode::Ball){
            // Brake over the remaining stopping distance and settle at the
            // grip point. Don't keep shuffling while reaching for the ball.
            const float limit=retrieving?homeSpeed:chaseSpeed;
            speed=std::copysign(gait::brakingSpeed(limit,accel,dx),dx);
        }
        stepSpeed+=std::clamp(speed-stepSpeed,-dt*accel,dt*accel);
        const float delta=std::clamp(stepSpeed*dt,std::min(dx,0.f),std::max(0.f,dx));
        offset.x+=delta;
        if(mode==Mode::Ball && delta==dx)stepSpeed=0;
    }
    void gait(float dx,float dt){
        if(dt<=0)return;
        pose.chase=mode==Mode::Ball;
        pose.jog=pose.chase && (retrieving || phase==Phase::Finale);
        const float speed=pose.chase?(pose.jog?homeSpeed:chaseSpeed):1.5f;
        // Distance sets the foot phase. Raising the chase speed raises
        // cadence without stretching either leg or sliding the planted foot.
        const float scale=pose.jog?gait::jogScale:gait::chaseScale;
        const float stride=pose.chase?float(gait::speed(true))*gait::cycle(true)*scale:1.1f;
        steps+=std::abs(dx)/stride;
        pose.stride=steps-std::floor(steps);
        pose.walk=std::clamp(dx/(dt*speed),-1.f,1.f);
    }
    void hands(){
        if(phase==Phase::Prepare){
            float hide=span(age,.57f,1.09f)-span(age,1.32f,1.89f);
            float close=span(age,.42f,.81f);
            if(age>=.8f && answer<0)answer=int(random()&1);
            for(int i:{0,1}){
                pose.hand[i]=mix({.5f+sign(i)*.157f,.438f},{.5f+sign(i)*.045f,.57f},hide);
                pose.close[i]=i?1:close;
            }
            pose.behind=hide;pose.tilt=.4f*hide;pose.nod=.32f*hide;
            if(close<1){pose.prop=Prop::Strawberry;pose.appear=(1-close)*span(age,0,.24f);}
            if(age>=1.9f){change(Phase::Ready);line=L"草莓在哪只手里？";}
        }else{
            float reveal=phase==Phase::Reveal?age:0.f;
            for(int i:{0,1}){
                float delay=i==chosen?0.f:.54f;
                float open=span(reveal,delay,delay+.32f);
                pose.hand[i]={.5f+sign(i)*(.157f+.013f*open),.438f-.034f*open};
                pose.close[i]=1-open;
                if(i==answer && open>0){
                    pose.prop=Prop::Strawberry;pose.appear=open;pose.side=i;
                    pose.appear*=1-span(reveal,1.29f,1.57f);
                }
            }
            pose.gaze=sign(answer)*(hint() && phase==Phase::Ready?.72f*std::abs(std::sin(age*3)):.48f*pose.appear*(reveal>0));
            pose.smile=span(reveal,0,.32f)*(streak>1?1.f:.66f);
            if(phase==Phase::Reveal && age>=1.58f){
                ++count;
                if(count==3)finish();
                else {change(Phase::Prepare);answer=chosen=-1;}
            }
        }
    }
    void bounce(float dt){
        velocity.y+=6.f*dt;
        ball=ball+velocity*dt;
        if(ball.x<bounds.left+radius || ball.x>bounds.right-radius){
            ball.x=std::clamp(ball.x,bounds.left+radius,bounds.right-radius);
            velocity.x*=-.66f;
        }
        if(ball.y<bounds.top+radius){ball.y=bounds.top+radius;velocity.y=std::abs(velocity.y)*.62f;}
        if(ball.y>.912f){
            ball.y=.912f;
            if(velocity.y>.44f){velocity.y*=-.48f;velocity.x*=.75f;}
            else {
                velocity.y=0;velocity.x*=std::exp(-5*dt);
                if(std::abs(velocity.x)<.008f)velocity.x=0;
            }
        }
    }
    void fallFor(float seconds){
        for(float left=std::min(.2f,seconds);left>0;){
            const float sub=std::min(left,1.f/120);
            bounce(sub);left-=sub;
        }
    }
    void pick(bool ground){
        picked=ground;gripDepth=pose.bend;
        // Keep the reach target through the grasp. Feeding the solved
        // palm back to the reach limiter would shorten the arm twice.
        grab=ground?pose.hand[side]:ball-offset;
        change(Phase::Pickup);velocity={};
    }
    static constexpr float homeDelay=.28f,homeRamp=.32f,homeFade=.34f;
    static float homeTravel(float x){
        return std::max(.68f,std::abs(x)/homeSpeed+homeRamp);
    }
    float timeToHome()const{return homeDelay+homeTravel(offset.x)+homeFade;}
    void toss(float dt,float previousSpeed){
        if(phase==Phase::Prepare && age>=.72f){
            change(Phase::Ready);
            if(count==0)line=L"拖动掌心的球，松手抛给我！";
        }
        if(phase==Phase::Ready || phase==Phase::Prepare){
            const int i=retrieving?side:0;
            const float d=sign(i);
            pose.side=i;pose.prop=Prop::Ball;
            pose.hand[i]=mix({.50f+d*.079f,.484f},{.50f+d*.16f,.45f},retrieving?span(age,0,offerTime):1.f);
            pose.appear=span(age,.18f,.55f);
            if(phase==Phase::Ready)pose.appear=1;
            pose.close[i]=.35f;
            if(count && age>=ballWait+offerTime)finish();
        }else if(phase==Phase::Drag){
            pose.hand[held]=mix({.5f+sign(held)*.16f,.45f},ball-offset,.22f);
            pose.hand[held].x=std::clamp(pose.hand[held].x,held?.55f:.26f,held?.74f:.45f);
            pose.hand[held].y=std::clamp(pose.hand[held].y,.32f,.62f);
        }else if(phase==Phase::Flight){
            float remaining=std::min(.2f,dt);
            while(remaining>0){
                float sub=std::min(remaining,1.f/120);remaining-=sub;
                bounce(sub);
                float lead=ball.y<.72f?.17f:.075f;
                float target=ball.x+velocity.x*lead;
                // After a rebound, only the outward hand can reach a ball
                // resting by a screen edge without walking off the desk.
                if(ball.x<bounds.left+.40f)side=0;
                else if(ball.x>bounds.right-.40f)side=1;
                else if(age<.11f)side=target>=offset.x+.5f;
                if(age>.075f)walkTo(target-(.5f+sign(side)*pickupReach),sub);
            }
            // Finish braking before settling onto both feet. A ball that
            // rolls past during the approach must not pull the torso down.
            const float handX=.5f+sign(side)*pickupReach;
            const float gap=std::abs(ball.x-offset.x-handX);
            const bool close=gap<.020f && std::abs(stepSpeed)<.24f && std::abs(previousSpeed)<.045f &&
                ball.y>.82f && std::abs(velocity.y)<.85f && std::abs(velocity.x)<.32f;
            gather=std::clamp(gather+(close?dt:-dt),0.f,.59f);
            pose.bend=span(gather,0,.57f);
            pose.side=side;
            pose.approach=sign(side)*span(age,.06f,.39f)*span(ball.y,.54f,.82f);
            const float aim=std::clamp(ball.y+velocity.y*.05f,.31f,.536f);
            pose.hand[side]=mix({.5f+sign(side)*.18f,aim},{handX,.912f},span(gather,.05f,.59f));
        }else if(phase==Phase::Pickup){
            const bool keep=retrieving || elapsed-thrownAt+timeToHome()>46.f;
            float rise=span(age,.10f,.77f),release=keep?0:span(age,.80f,1.10f);
            pose.bend=gripDepth*(1-rise);
            pose.approach=sign(side)*gripDepth*(1-span(age,.42f,.84f));
            pose.hand[side]=mix(mix(grab,{.50f+sign(side)*.079f,.484f},rise),
                                {.5f+sign(side)*.18f,.361f},release);
            pose.hand[side].x+=sign(side)*.04f*gripDepth*4*rise*(1-rise);
            pose.close[side]=.55f*(1-release);
            pose.prop=Prop::Ball;pose.side=side;
            if(keep && age>.8f){
                if(!retrieving)++count;
                retrieving=true;change(Phase::Ready);
            }else if(age>1.11f){
                pose.prop=Prop::None;grab=palms.hand[side];
                ring={std::clamp(offset.x+.50f-sign(side)*.305f,bounds.left+ringRadius,bounds.right-ringRadius),.356f};
                ball=grab;line=L"圈变绿时点一下！";change(Phase::Return);
            }
        }else if(phase==Phase::Return){
            const float t=unit(age/throwTime);
            const float height=std::min(.255f,.31f-bounds.top);
            ball=mix(grab,ring,t);
            ball.y-=height*4*t*(1-t);
            pose.hand[side].y=.361f+.12f*span(t,0,.72f);
            if(age>=throwTime){
                // Follow the tangent through the ring, without stopping or
                // snapping to its centre for a frame. Preserve sub-frame time.
                velocity=(ring-grab+Point{0,4*height})*(1/throwTime);
                const float past=age-throwTime;
                fallFor(past);
                if(age>throwTime+catchLate){
                    ++count;retrieving=true;gather=stepSpeed=0;
                    change(Phase::Drop);age=past;
                }
            }
        }else if(phase==Phase::Drop){
            fallFor(dt);
            // Let the miss land and rebound in view before fetching it.
            if(age>.72f && ball.y>.87f && std::abs(velocity.y)<.50f){
                line=L"我去捡回来！";
                side=ball.x>offset.x+.5f;
                change(Phase::Flight);
            }
        }else if(phase==Phase::Reveal){
            float u=span(age,0,.51f);
            ball=mix(grab,offset+Point{.34f,.45f},u);
            pose.hand[0].y=.45f;
            pose.smile=u;
            if(age>=.52f){
                pose.prop=Prop::Ball;pose.side=0;
                change(Phase::Ready);
            }
        }
        if(pose.bend>0){
            pose.hand[1-side]=mix(pose.hand[1-side],{.5f+sign(side)*.018f,.734f},pose.bend);
        }
        if(phase!=Phase::Ready && phase!=Phase::Prepare){
            const Point look=phase==Phase::Pickup?pose.hand[side]:ball-offset;
            pose.gaze=std::clamp((look.x-.5f)*2,-1.f,1.f);
            pose.nod=std::clamp((look.y-.44f)*1.65f,-.7f,.85f);
        }
    }
    void basket(float dt){
        if(phase==Phase::Prepare && age>=.72f){
            change(Phase::Ready);line=L"按住篮柄，左右移动接花瓣。";
        }
        if(captured() && falling){
            walkTo(goal.x-.5f,dt);
            lean+=(std::clamp(goal.x-offset.x-.5f,-.06f,.06f)-lean)*std::min(1.f,dt*18);
        }
        pose.hand[0]={.39f+lean,.50f};pose.hand[1]={.61f+lean,.50f};
        pose.close[0]=pose.close[1]=.68f;
        pose.prop=Prop::Basket;pose.petals=petals;pose.gold=gold;
        pose.gaze=lean*10;pose.tilt=lean*5;
        if(phase==Phase::Prepare)pose.appear=span(age,.21f,.61f);
        if(!falling)return;
        fall+=dt;
        if(fall>=next && fall<16.6f){
            for(auto& d:drops)if(!d.active){
                d.active=true;d.gold=++spawned%5==0;
                d.phase=float(random()%628)*.01f;
                float x=.5f+float(int(random()%141)-70)*.01f;
                d.pos={std::clamp(x,bounds.left+.38f,bounds.right-.38f),std::max(bounds.top+.035f,-.18f)};
                d.speed=.33f+float(random()%17)*.01f;
                next=fall+.49f+float(random()%28)*.01f;
                break;
            }
        }
        for(auto& d:drops)if(d.active){
            d.last=d.pos;
            d.pos.y+=dt*d.speed;
            d.pos.x+=dt*.123f*std::sin(4*fall+d.phase);
            if(d.pos.y>.93f)d.active=false;
        }
        if(fall>=18){
            count=1;finish();
            line=petals>=5?(gold?L"系一条金丝带，送给你！":L"我们一起扎的花束！"):
                         petals?L"你看，接住了！":L"花瓣雨里还有蝴蝶呢。";
        }
    }
    void finale(){
        float u=span(age,.04f,.65f);
        float stop=1.34f,end=1.91f;
        if(mode==Mode::Ball){
            // Integrate a gentle start and stop. A longer journey takes
            // longer, with the same maximum speed on every desktop.
            const float duration=homeTravel(exitFrom.x);
            const float t=std::clamp(age-homeDelay,0.f,duration);
            const float edge=std::min(t,duration-t);
            const float distance=edge<homeRamp?edge*edge/(2*homeRamp):edge-homeRamp*.5f;
            const float uHome=distance/(duration-homeRamp);
            offset=exitFrom*(t<duration*.5f?1-uHome:uHome);
            stop=homeDelay+duration;end=stop+homeFade;
        }else offset=exitFrom*(1-span(age,0,1.72f));
        pose.weight=1-span(age,stop,end);
        pose.smile=.74f;pose.tilt=.22f*std::sin(3.2f*age);
        if(mode==Mode::Petals && petals){
            pose.prop=age<.26f?Prop::Basket:petals>=5?Prop::Bouquet:Prop::Petals;
            pose.hand[0]={.39f-.015f*u,.50f-.025f*u};
            pose.hand[1]={.61f-.05f*u,.50f};pose.appear=age<.26f?1-span(age,0,.26f):span(age,.26f,.62f);
            pose.petals=petals;pose.gold=gold;
        }else if(mode==Mode::Ball && retrieving){
            pose.side=side;pose.prop=Prop::Ball;
            pose.appear=1-span(age,.03f,homeDelay);
            pose.hand[side]=mix({.5f+sign(side)*.16f,.45f},pose.hand[side],span(age,0,.35f));
            pose.close[side]=.55f*pose.appear;
        }else{
            pose.hand[1]={.64f+u*.048f*std::sin(age*12),.46f-.164f*u};
            if(mode==Mode::Ball && count){
                pose.prop=Prop::Ball;pose.appear=1-span(age,0,.29f);
                pose.hand[0].y=.45f;
                pose.hand[1]=mix(pose.hand[1],{.64f,.48f},span(age,.24f,.51f));
            }
        }
        finished=age>=end+.01f;
    }
    void tick(float dt){
        if(finished)return;
        float x=offset.x;
        const auto last=pose;
        previousBall=ball;
        elapsed+=dt;age+=dt;
        if(elapsed>=(mode==Mode::Hands?1.9f:.72f))playTime+=dt;
        // Reserve time to walk home per throw, including consecutive throws.
        const bool timeout=mode==Mode::Ball?
            (elapsed-thrownAt+timeToHome()>=59.5f || (phase==Phase::Drag && (count?age>=15:playTime>=30))):
            playTime>=30;
        if(phase!=Phase::Finale && (timeout || (!begun && playTime>=10)))finish();
        pose={};pose.weight=span(elapsed,0,.48f);
        if(phase==Phase::Finale)finale();
        else if(mode==Mode::Hands)hands();
        else if(mode==Mode::Ball)toss(dt,last.walk);
        else basket(dt);
        // After a stop, push off the foot on the travel side. Reusing the
        // phase from before the squat could restart halfway through a leap.
        if(mode==Mode::Ball && last.walk==0 && offset.x!=x)
            steps=offset.x>x?.5f:0.f;
        gait(offset.x-x,dt);
        if(last.weight>0){
            // A discrete input or contact must not teleport the wrists or
            // snap a crouching spine upright on the next sample.
            auto follow=[&](float& dst,float from,float rate){
                dst=from+std::clamp(dst-from,-dt*rate,dt*rate);
            };
            follow(pose.walk,last.walk,6);
            follow(pose.approach,last.approach,4);
            follow(pose.bend,last.bend,5);
            follow(pose.gaze,last.gaze,7);
            follow(pose.nod,last.nod,5);
            follow(pose.tilt,last.tilt,5);
            for(int i:{0,1}){
                follow(pose.hand[i].x,last.hand[i].x,1.26f);
                follow(pose.hand[i].y,last.hand[i].y,2.1f);
                follow(pose.close[i],last.close[i],6);
            }
        }
    }
    void presented(Palms screen){
        Point oldRim=rim();
        for(int i:{0,1}){
            Point nextPalm=screen.hand[i]+offset;
            // A resting ball stays on the ground until the rendered palm
            // actually reaches it, even when dropped right beside the foot.
            const bool resting=ball.y>.889f && std::abs(velocity.y)<.55f;
            // Prefer the centre. At full reach leave room for rounding
            // of a small window, still requiring overlap with the ball.
            const float reach=resting?radius*(.5f+.35f*span(gather,.55f,.59f)):radius+.037f;
            if(phase==Phase::Flight && age>.12f && i==side &&
               intersects(previousBall,ball,palms.hand[i],nextPalm,reach)){
                ball=nextPalm;
                pick(ball.y>.72f);
            }
            palms.hand[i]=nextPalm;
        }
        if(falling)for(auto& d:drops)if(d.active && throughRim(d.last,d.pos,oldRim,rim())){
            ++petals;if(d.gold)++gold;d.active=false;
        }
        // A repaint without an animation tick must not replay the sweep.
        previousBall=ball;
        for(auto& d:drops)if(d.active)d.last=d.pos;
    }
};
}
