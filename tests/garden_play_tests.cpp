#include "../src/garden/play_stage.h"
#include <cassert>
#include <cstdio>

using namespace garden::play;
static void advance(Round& r,float time,float step=.016f){
    while(time>0){
        float dt=std::min(time,step);time-=dt;
        r.tick(dt);
        Palms p{{r.pose.hand[0],r.pose.hand[1]}};
        r.presented(p);
    }
}
static Round ready(Mode m){
    Round r;r.start(m,456,{-1,2,-1});
    advance(r,1.96f);
    assert(r.phase==Phase::Ready);
    return r;
}
static void chaseAndLift(int dir,float dt){
    auto r=ready(Mode::Ball);
    r.bounds={-3,4,-1};
    assert(r.press(r.palms.hand[0],1));
    r.release({.5f+dir*1.94f,.61f},2);
    r.velocity={}; // settled throw, far enough to complete a full stride
    bool lowered=false,lifted=false,landed=false,fetched=false;
    float peak=0,home=0,previousHome=0,offered=0;
    for(int i=0;i*dt<23 && !r.finished;++i){
        const float depth=r.pose.bend,x=r.offset.x;
        const auto previous=r.phase;
        advance(r,dt,dt);
        assert(r.pose.chase && r.pose.stride>=0 && r.pose.stride<1);
        assert(std::abs(r.pose.bend-depth)<2.7f*dt);
        if(r.phase==Phase::Flight && !r.retrieving){
            peak=std::max(peak,dir*(r.offset.x-x)/dt);
            assert(r.pose.bend>=depth);
            if(r.pose.bend>0){
                lowered=true;
                assert(std::abs(r.pose.walk)<.045f);
                assert(std::abs(r.offset.x-dir*(1.94f-pickupReach))<.02f);
            }
        }
        if(r.phase==Phase::Pickup){
            assert(r.picked && r.gripDepth>.9f);
            assert(r.offset.x==x && r.pose.bend<=r.gripDepth);
            if(r.retrieving){assert(landed);fetched=true;}
            else assert(r.side==(dir>0));
            if(r.age>0){
                assert(r.pose.prop==Prop::Ball && r.pose.bend<=depth);
                lifted|=r.pose.bend==0 && r.pose.hand[r.side].y<.5f;
            }
        }
        if(r.phase==Phase::Drop){
            assert(!r.caught && r.pose.prop==Prop::None && r.offset.x==x);
            assert(!r.catchAt(r.ball));
            if(previous==Phase::Return){
                assert(r.ball.y>r.ring.y && r.velocity.y>0);
                assert(!r.catchAt(r.ring));
            }
            landed|=r.ball.y>.894f;
        }
        if(r.phase==Phase::Ready && r.retrieving && r.age>=offerTime){
            offered+=dt;
            assert(r.pose.prop==Prop::Ball && r.pose.appear==1);
            assert(r.hit(r.palms.hand[r.side])==r.side);
        }
        if(previous==Phase::Finale){
            assert(dir*r.offset.x>=0 && std::abs(r.offset.x)<=std::abs(x));
            const float speed=std::abs(r.offset.x-x)/dt;
            assert(r.pose.jog && std::abs(speed-previousHome)<3.3f*dt);
            previousHome=speed;
            home=std::max(home,speed);
        }
    }
    assert(std::abs(peak-1.64f*1.20f)<.001f);
    assert(home>.90f && home<1.041f);
    assert(lowered && lifted && landed && fetched && offered>=5.95f);
    assert(r.finished && r.count==1 && !r.caught && !r.offset.x && !r.pose.weight);
    // Far throws must no longer force a sprint to meet a fixed deadline.
    r=ready(Mode::Ball);r.offset.x=dir*5.f;r.finish();
    while(!r.finished){
        const float x=r.offset.x;
        advance(r,dt,dt);
        assert(std::abs(r.offset.x-x)<=1.041f*dt);
    }
    assert(r.age>5 && r.age<6 && r.offset.x==0);
}
static void catchTiming(float dt){
    for(int dir:{-1,1}){
        auto flight=ready(Mode::Ball);
        flight.bounds={-3,4,-1};
        assert(flight.press(flight.palms.hand[0],1));
        flight.release({.5f+dir*1.94f,.61f},2);
        flight.velocity={};
        for(int i=0;i*dt<6 && flight.phase!=Phase::Return;++i)advance(flight,dt,dt);
        assert(flight.phase==Phase::Return && !flight.catchable());
        float green=0;
        auto hover=flight;
        while(hover.phase==Phase::Return){
            if(hover.catchable())green+=dt;
            advance(hover,dt,dt);
        }
        assert(green>=.15f && green<=.22f);
        assert(hover.phase==Phase::Drop && !hover.caught && hover.count==1);
        assert(!hover.catchAt(hover.ring) && !hover.catchAt(hover.ball));
        for(bool ring:{false,true}){
            auto early=flight;
            advance(early,.50f,dt);
            assert(!early.catchAt(ring?early.ring:early.ball) && early.missed);
            advance(early,throwTime-.50f,dt);
            assert(!early.catchable() && !early.catchAt(early.ring) && !early.catchAt(early.ball));
            advance(early,.14f,dt);
            assert(early.phase==Phase::Drop && !early.caught && early.count==1);
            for(float delta:{-.07f,0.f,.05f}){
                auto exact=flight;
                assert(!exact.catchAt({-3,-3}) && !exact.missed);
                advance(exact,throwTime+delta,dt);
                assert(exact.catchable() && exact.catchAt(ring?exact.ring:exact.ball));
                assert(exact.caught && exact.count==1 && exact.phase==Phase::Reveal);
                assert(!exact.catchable() && !exact.catchAt(exact.ball));
            }
        }
    }
}
int main(){
    for(float hz:{30.f,60.f,120.f})catchTiming(1/hz);
    Round early;early.start(Mode::Hands,9,{});
    assert(!early.press({.35f,.43f},0));
    auto r=ready(Mode::Hands);
    int answer=r.answer;
    assert(r.press(r.palms.hand[0],1));
    r.release(r.palms.hand[1],1.2);
    assert(!r.count && r.phase==Phase::Ready && r.answer==answer);
    for(int i=0;i<3;++i){
        assert(r.hint()==(i==2));
        auto p=r.palms.hand[r.answer^(i!=2)];
        assert(r.press(p,1));
        r.release(p,1.1);
        assert(r.phase==Phase::Reveal && !r.press(p,1.2));
        advance(r,4);
        assert(r.count==i+1);
    }
    assert(r.finished && r.count==3);
    r=ready(Mode::Hands);advance(r,12);
    assert(r.finished && !r.count);
    assert(intersects({0,0},{1,0},{.5f,-.1f},{.5f,.1f},.05f));
    assert(!intersects({0,0},{1,0},{.5f,.21f},{.5f,.1f},.05f));
    assert(throughRim({.5f,0},{.5f,1},{.3f,.5f},{.7f,.5f}));
    assert(!throughRim({.12f,0},{.12f,.9f},{.5f,.5f},{.5f,.5f}));
    assert(!throughRim({.5f,1},{.5f,0},{.5f,.5f},{.5f,.5f}));
    auto launch=[](float speed,double pause){
        auto b=ready(Mode::Ball);
        auto p=b.palms.hand[0];
        assert(b.press(p,1));
        p.x+=speed*.04f;
        b.move(p,1.04);b.release(p,1.04+pause);
        return b;
    };
    auto slow=launch(1,0),fast=launch(6,0),stop=launch(6,.25);
    assert(fast.velocity.x>slow.velocity.x && stop.velocity.x==0);
    for(float dt:{.01f,.016f,.033f,.12f})for(bool catchIt:{false,true}){
        auto b=fast;
        for(int i=0;i<int(10/dt) && !b.count;++i){
            if(b.catchable() && catchIt){
                assert(!b.catchAt({-3,-3}) && !b.missed);
                assert(b.catchAt(b.ring) && b.caught);
            }
            advance(b,dt,dt);
        }
        assert(b.count==1 && b.caught==catchIt);
    }
    for(int direction:{-1,1}){
        for(float hz:{30.f,60.f,120.f})chaseAndLift(direction,1/hz);
        Round corner;corner.start(Mode::Ball,8,{0,1,0});advance(corner,1);
        auto p=corner.palms.hand[0];assert(corner.press(p,1));
        corner.release({float(direction)*2,.8f},1.5);
        advance(corner,18);
        assert(corner.finished && corner.count==1);
        // A rebound can carry the ball all the way to the opposite edge.
        // The original reaching hand can't get there without switching sides.
        auto b=ready(Mode::Ball);
        b.change(Phase::Flight);b.age=.5f;b.side=direction<0;
        b.ball={direction<0?b.bounds.left+radius:b.bounds.right-radius,.912f};
        advance(b,18);
        assert(b.finished && b.count==1);
    }
    auto volley=ready(Mode::Ball);
    for(int j=0;j<4;++j){
        if(j==3)volley.elapsed=57;
        assert(volley.press(volley.palms.hand[0],j*6+1));
        volley.release({.30f,.90f},j*6+2);
        for(int k=0;k<240 && volley.phase!=Phase::Return;++k)advance(volley,.016f);
        advance(volley,throwTime-.035f);
        assert(volley.catchable());
        const auto intercept=volley.ball;
        assert(volley.catchAt(intercept) && volley.caught && volley.count==j+1);
        assert(!volley.catchAt(intercept) && !volley.catchAt(volley.ring));
        advance(volley,.6f);
        assert(volley.phase==Phase::Ready);
    }
    advance(volley,5.1f);
    assert(volley.phase==Phase::Ready && volley.hit(volley.palms.hand[0])==0);
    advance(volley,4);assert(volley.finished);
    // Holding the ball for most of the round still leaves time to get home.
    auto late=ready(Mode::Ball);
    assert(late.press(late.palms.hand[0],2));
    advance(late,24);
    late.release({1.7f,.61f},26);late.velocity={};
    for(int j=0;j<1100 && !late.finished;++j)advance(late,.016f);
    assert(late.finished && !late.offset.x && late.elapsed<45 && !late.caught);
    auto aiming=ready(Mode::Ball);
    advance(aiming,8);
    assert(aiming.press(aiming.palms.hand[0],10));
    advance(aiming,2);
    assert(aiming.phase==Phase::Drag && aiming.captured());
    advance(aiming,21);
    assert(!aiming.captured() && !aiming.count);
    // Dropping the ball straight down must not lift it before she bends.
    auto dropped=ready(Mode::Ball);
    assert(dropped.press(dropped.palms.hand[0],1));
    dropped.release({.32f,.90f},2);
    advance(dropped,.18f);
    assert(dropped.phase==Phase::Flight && dropped.ball.y>.89f);
    advance(dropped,.6f);
    assert(dropped.phase==Phase::Pickup && dropped.picked);
    for(int side:{0,1}){
        Round scene;Stage stage;
        scene.mode=Mode::Flower;
        stage.setup({{-1250,-20},168,0},{{-1040,20},252,1},side,{-1920,-980},{0,500});
        stage.sample(scene,3.5f,-1);
        assert(scene.pose.close[side?0:1]==1 && !scene.finished);
        stage.sample(scene,8,4.5f);
        assert(scene.finished && !scene.pose.weight && !scene.offset.x && !scene.offset.y);
        scene.mode=Mode::Gift;
        for(int j=1;j<=4;++j){
            stage.level=j;
            stage.sample(scene,2,0);
            assert(scene.pose.appear==1 && scene.pose.prop==Prop(int(Prop::Letter)+j-1));
        }
    }
    auto basket=ready(Mode::Petals);
    auto pos=basket.rim();
    assert(basket.press(pos,2));
    basket.move({4,.5f},2.1);
    advance(basket,2);
    basket.release({4,.5f},4);
    auto x=basket.offset.x;
    advance(basket,1);
    assert(x>0 && basket.offset.x==x);
    assert(basket.press(basket.rim(),5));
    basket.release(basket.rim(),5.1);
    advance(basket,16);
    assert(basket.count==1 && basket.phase==Phase::Finale);
    basket.gold=basket.petals=1;advance(basket,.1f);
    assert(basket.pose.prop==Prop::Petals && basket.pose.gold==1);
    basket.petals=5;advance(basket,.1f);
    assert(basket.pose.prop==Prop::Bouquet && basket.pose.gold==1);
    puts("PASS: fists, timeout, pursuit speed, timed catches, early clicks, missed landings, gentle return and petals");
}
