#include "../src/garden/painter.h"
#include "../src/garden/model.h"
#include "../src/garden/touch_lines.h"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <vector>

namespace {
using namespace garden::touch;

void routes(){
    for(int hz:{60,120,144,165,240,360})assert(skipPoses(hz,false)==0);
    assert(skipPoses(240,true)==1);
    assert(!startDrag(3,-3,4,4,168,false,false));
    assert(startDrag(4,0,4,4,168,false,false));
    assert(startDrag(0,-4,4,4,168,false,false));
    assert(!startDrag(5,-5,4,4,168,true,false));
    assert(startDrag(-6,0,4,4,168,true,false));
    assert(!startDrag(8,0,4,4,252,true,false));
    assert(startDrag(0,10,4,4,252,true,false));
    assert(!startDrag(4,0,6,6,84,true,false));
    for(int n:{84,168,252,336})for(int move:{11,-30,100,-500,32767}){
        assert(!startDrag(move,-move,4,4,n,true,true));
        assert(!startDrag(move,-move,4,4,n,false,true));
    }
    Sequence rng{127};
    for(auto part:{Head,Cheek,Hand,Coat,Shoe,Prop}){
        int a=-1,b=-1;
        for(int j=0;j<27;++j){
            auto chosen=rng.tap(part);
            assert(chosen/3==group(part) && chosen!=a && chosen!=b);
            if(part==Hand && j==0)assert(chosen==Invite);
            b=a;a=chosen;
            auto neutral=perform(chosen,1,chosen==Invite?3.27f:1.38f);
            for(float v:neutral)assert(std::abs(v)<.001f);
        }
    }
    for(auto& row:lines)for(auto text:row)assert(text && *text);
    assert(std::size(lines)*5+std::size(repeat)*2+std::size(recall)*3==136);
    Voice voice;
    voice.queue(rng,Invite,Hand,1,.5);
    assert(!voice.pop(1.49));voice.cancel();assert(!voice.pop(1.5));
    voice.queue(rng,Hold,Hand,2,0);
    auto first=voice.pop(2);assert(first && !voice.pop(2.1));
    voice.queue(rng,Hold,Hand,3,0);assert(!voice.pop(3));
    voice.queue(rng,Hold,Hand,7,0);assert(voice.pop(7)!=first);
    voice.queue(rng,Clap,Hand,20,0);assert(!voice.pop(21));
}
void guiding(){
    using namespace garden;
    for(int n:{84,168,252,336})for(int hz:{30,60,120}){
        HandGuide lead;
        Gesture hand;
        hand.hold({Hand,1,125,86},0);
        double x=-2*n;
        const float dt=1.f/hz;
        auto tick=[&](double pointer){
            lead.advance(hand,dt,pointer*n-x,-.145*n,x,n,-4*n,2*n);
            assert(x>=-4*n && x<=2*n);
            assert(lead.step.weight>=0 && lead.step.weight<=1);
        };
        for(int k=0;k<hz;++k)tick(-2+.14*std::sin(7*k*dt));
        for(int k=0;k<hz/8;++k)tick(5);
        for(int k=0;k<hz/8;++k)tick(-8);
        assert(x==-2*n && !lead.moved);
        bool walked=false,ran=false;
        for(int k=0;k<4*hz;++k){
            const double before=x;
            tick(.5);
            assert(x>=before && x-before<1.2*n*dt);
            if(lead.step.weight==1){
                walked|=lead.step.jog<.01f;
                ran|=lead.step.jog>.95f;
            }
        }
        assert(walked && ran && !lead.walking && lead.step.weight==0);
        assert(std::abs(x/n-(.5+125./canvas-.222))<.001);
        for(int k=0;k<3*hz;++k)tick(-1);
        assert(lead.step.weight==0 && std::abs(hand.hit.x+hand.dx+.04f*canvas)<1);
        for(int k=0;k<hz*6;++k)tick(-12);
        assert(x==-4*n && lead.step.weight==0);
        for(int k=0;k<hz;++k)tick(5);
        double release=x;
        hand.end(1);
        for(int k=0;k<hz;++k)tick(15);
        assert(release>-4*n && x==release && lead.step.weight==0);
    }
}
void bodyTaps(){
    using namespace garden;
    assert((Hit{Coat,1,6,37}.center()));
    assert((!Hit{Hand,1,6,37}.center() && !Hit{Prop,1,6,37}.center()));
    assert((!Hit{Coat,-1,-66,25}.center() && !Hit{Coat,1,0,340}.center()));
    for(bool roam:{true,false}){
        Garden actor(149);
        actor.pet.roam=roam;
        Sequence rng{212};
        Scene history[3]{};
        bool picked[std::size(choices)]{};
        for(int i=0;i<800;++i){
            const auto next=actor.centerAction(rng.next());
            assert(next!=Scene::Idle && next!=Scene::Still && !costumeScene(next));
            assert(next!=Scene::Run && next!=Scene::Walk);
            for(auto last:history)assert(last!=next);
            history[2]=history[1];history[1]=history[0];history[0]=next;
            auto option=std::find_if(std::begin(choices),std::end(choices),[&](auto& c){return c.scene==next;});
            assert(option!=std::end(choices));
            if(!picked[option-choices]){
                // Verify the real pet coordinates throughout the first play
                // of every eligible action, including the in-place jump.
                const Area area{0,0,1920,1080};
                actor.pet.x=540;actor.pet.y=500;
                actor.perform(next,area,168);
                for(int frame=0;frame<500 && actor.scene!=Scene::Idle;++frame){
                    actor.tick(1./60,area,168,0,0);
                    assert(actor.pet.x==540 && actor.pet.y==500);
                }
                assert(actor.scene==Scene::Idle);
                picked[option-choices]=true;
            }else actor.play(next);
            actor.play(Scene::Idle);
        }
        assert(std::count(std::begin(picked),std::end(picked),true)==21);
    }
    std::puts("PASS: body taps cover 16 personality and 5 daily actions, no repeats in last 3, stationary with roaming on or off");
}
void gestures(){
    Gesture g;
    const Hit hand{Hand,1,132,77};
    g.begin(hand,0);assert(g.action==Press && !g.offered);
    g.change(Invite,hand,.1,.17f);
    assert(!g.accepts(hand,.42) && g.accepts(hand,.8));
    assert(!g.accepts({Hand,-1},.8) && !g.accepts({Cheek,1},.8));
    assert(!g.accepts(hand,3.));
    auto up=g.sample(.81);assert(up[Raise]>.99f);
    g.begin(hand,.81);assert(g.offered && g.sample(.81)==up);
    g.change(Clap,hand,.81,.09f);
    assert(g.sample(.81)==up && g.sample(.94)[Push]>.99f);
    g.tick(2.5);assert(!g.active());
    for(auto hit:{hand,Hit{Hand,-1},Hit{Head,-1},Hit{Cheek,1}}){
        g.begin(hit,3);
        auto press=g.sample(3.5);
        g.hold(hit,3.5);assert(g.continuous() && g.sample(3.5)==press);
        g.follow(1,-1,.01f);assert(g.dx>0 && g.dx<.3f);
        for(int i=0;i<150;++i){
            const float d=i<75?100000.f:-100000.f;
            g.follow(d,-d,1/60.f);
            auto pose=g.sample(4+i/60.);
            for(float v:pose)assert(std::isfinite(v));
            assert(std::abs(pose[Roll])<17 && std::abs(pose[Look])<20);
            assert(std::abs(pose[Lean])<20 && std::abs(pose[Dip])<12);
            if(g.action==Hold){
                assert(pose[AimX]>=-42.01f && pose[AimX]<=304.01f);
                assert(pose[AimY]>=-222.01f && pose[AimY]<=162.01f);
            }
        }
        if(g.action==Stroke)assert(g.sample(6)[Roll]<-10);
        for(int i=0;i<28;++i)g.follow(0,0,1/60.f);
        assert(std::abs(g.dx)+std::abs(g.dy)<.02f);
        g.tick(80);assert(g.active());
        auto before=g.sample(80);g.end(80);assert(g.sample(80)==before);
        g.tick(80.4);assert(!g.active());
    }
    g.change(Invite,hand,0,.16f);
    g.tick(3.27);assert(!g.active());
    g.change(Invite,hand,4,.16f);
    g.begin(hand,4+inviteTime-.01);
    assert(g.offered && g.sample(4+inviteTime+.36)[Raise]>.99f);
    g.change(Clap,hand,4+inviteTime+.36,.09f);
    assert(!g.offered && g.sample(4+inviteTime+.49)[Push]>.99f);
}

void motion(){
    using namespace garden;
    using namespace Gdiplus;
    Bitmap reference(L"resources/garden/emma.png"),image(168,168,PixelFormat32bppPARGB);
    Graphics g(&image);
    // Flat texture for bone measurements. The visible-hit tests below load
    // all seven real atlases through Painter.
    std::vector<unsigned> flat(2048*1024,0xffdac2);
    float maxStep=0,maxError=0,wideStep=0,wideChange=0;
    for(auto skin:costumes){
        Model model;model.init(reference);model.live=true;model.detailMap=flat.data();
        PixelArt style;style.skin=skin;
        auto palm=[&](Sample sample,float t,GuidedStep step=GuidedStep{}){
            Frame f;f.pose.age=f.pose.time=t;f.reaction=sample;f.guided=step;
            style.begin(168);
            model.draw(g,solve(f),f,float(style.resolution()),style.source.data(),{},&style);
            return model.grip[1];
        };
        V start=palm({},0);
        Hit hand{Hand,1,start.x-399,start.y-453};
        for(float x:{-32.f,0.f,32.f}){
            V target=start+V{x,-14};
            auto pos=palm(perform(Hold,1,1,hand.x+x,hand.y-14),1);
            float distance=(pos-target).length();
            maxError=std::max(maxError,distance);
            if(distance>30)std::fprintf(stderr,"grip error: skin=%d x=%.0f delta=%.2f\n",int(skin),x,distance);
            assert(distance<=30);
        }
        // A large arc must pass through the shoulder line, stop at a
        // reachable point and return smoothly on a release at full reach.
        Gesture held;
        held.hold(hand,1);
        V prev=start,velocity{};
        float maxBend=0,maxFlex=0,maxFold=0,maxJoint=0,minLength=1e3f;
        ArmPose previous=model.freeArm();
        auto checkArm=[&](const Sample& sample){
            auto arm=model.freeArm();
            const P upper=arm.elbow-arm.shoulder,forearm=arm.wrist-arm.elbow,palmAxis=arm.fingers-arm.wrist;
            auto angle=[](P x,P y){
                return std::acos(std::clamp(x.normal().dot(y.normal()),-1.f,1.f))*57.29578f;
            };
            const float flex=angle(forearm,palmAxis);
            if(sample[Clasp]>.5f)maxBend=std::max(maxBend,flex);
            maxFlex=std::max(maxFlex,flex);
            maxFold=std::max(maxFold,angle(upper,forearm));
            if(sample[Clasp]>.04f)maxJoint=std::max({maxJoint,(arm.elbow-previous.elbow).length(),(arm.wrist-previous.wrist).length()});
            minLength=std::min({minLength,upper.length(),forearm.length()});
            previous=arm;
        };
        float highest=start.y,lowest=start.y;
        for(int k=0;k<=156;++k){
            const float t=1+k/60.f;
            if(k<126){
                float f=std::max(0.f,(k-18)/60.f);
                held.follow(140*std::sin(5*f),154*(std::cos(5*f)-1),1/60.f);
            }else if(k==126)held.end(t);
            const auto pose=held.sample(t);
            V next=palm(pose,t);
            checkArm(pose);
            assert(std::isfinite(next.x) && std::isfinite(next.y));
            highest=std::min(highest,next.y);lowest=std::max(lowest,next.y);
            V delta=next-prev;
            if(k>1){
                wideStep=std::max(wideStep,delta.length());
                wideChange=std::max(wideChange,(delta-velocity).length());
            }
            prev=next;velocity=delta;
        }
        std::printf("skin=%d 168px: range %.2f step %.2f change %.2f\n",int(skin),
                    (lowest-highest)*168/canvas,wideStep*168/canvas,wideChange*168/canvas);
        assert(lowest-highest>155 && (prev-start).length()<19);
        assert(wideStep<30 && wideChange<17);
        // Drag rapidly past both horizontal limits, then release over
        // the shoulder so the chain has to cross the chest on its way back.
        held.hold(hand,4);
        for(int k=0;k<=88;++k){
            const float t=4+k/60.f;
            if(k<62)held.follow(k<18?0.f:k<31?1200.f:k<44?-1200.f:0.f,k<18?0.f:-1200.f,1/60.f);
            else if(k==62)held.end(t);
            const auto pose=held.sample(t);
            palm(pose,t);
            checkArm(pose);
        }
        std::printf("  wrist %.2f fade %.2f elbow %.2f joint step %.2f shortest %.2f\n",
                    maxBend,maxFlex,maxFold,maxJoint,minLength);
        // Only the idle wrist angle is allowed during the handoff to
        // a costume's prop. Once raised, palm and forearm share an axis.
        assert(maxBend<1 && maxFlex<75 && maxFold<132);
        assert(maxJoint<30 && minLength>38);
        // Use the rendered skeleton: the moving shoulder changes its depth
        // on both turns, while the fingers still have to follow the wrist.
        HandGuide lead;
        double x=0;
        held.hold(hand,6);
        previous=model.freeArm();maxJoint=maxBend=maxFlex=maxFold=0;
        float maxJump=0;
        prev=palm({},6);
        for(int k=0;k<196;++k){
            const float now=6+k/60.f;
            if(k==168)held.end(now);
            double pointer=k<21?0:k<81?500:-500;
            lead.advance(held,1/60.f,pointer-x,-28,x,168,-800,800);
            auto sample=held.sample(now);
            V next=palm(sample,now,lead.step);
            checkArm(sample);
            assert(std::isfinite(next.x) && std::isfinite(next.y));
            maxJump=std::max(maxJump,(next-prev).length()*168/canvas);
            prev=next;
        }
        std::printf("  guide: palm %.2f px, wrist %.2f, elbow %.2f, joint %.2f, shortest %.2f\n",
                    maxJump,maxBend,maxFold,maxJoint,minLength);
        assert(maxBend<1 && maxFold<132 && minLength>38 && maxJump<8);
        if(skin!=Costume::Classic)continue;
        Gesture sequence;
        sequence.change(Invite,hand,2,.17f);
        V last=palm({},2);
        for(int k=0;k<=119;++k){
            const float t=2+k/60.f;
            if(k==57){
                sequence.begin(hand,t);assert(sequence.offered);
                sequence.change(Clap,hand,t,.09f);
            }
            V next=palm(sequence.sample(t),t);
            maxStep=std::max(maxStep,(next-last).length());last=next;
        }
    }
    std::printf("168px: max held palm error %.2f px, max raised palm step %.2f px at 60 Hz\n",
                maxError*168/canvas,maxStep*168/canvas);
    assert(maxStep<32);
}
void playPalms(garden::Painter& artist,int n){
    using namespace garden;
    using namespace Gdiplus;
    std::vector<unsigned> image(n*n);
    Bitmap bmp(n,n,n*4,PixelFormat32bppPARGB,reinterpret_cast<BYTE*>(image.data()));
    Graphics g(&bmp);
    g.TranslateTransform(.37f,-.41f);
    g.ScaleTransform(float(n)/canvas,float(n)/canvas);
    Frame f;f.live=true;f.pose.age=f.pose.time=.78;
    auto& pose=f.playPose;
    auto draw=[&]{artist.draw(g,f,image.data());return artist.palms();};
    auto check=[&](int i,play::Point palm){
        assert(std::abs((palm.x-pose.hand[i].x)*n-.37f)<.15f);
        assert(std::abs((palm.y-pose.hand[i].y)*n+.41f)<.15f);
        auto h=artist.target(palm.x,palm.y);
        assert(h.part==Hand && h.side==(i?1:-1));
        assert(image[int(palm.y*n)*n+int(palm.x*n)]>>24);
    };
    draw();
    const auto idle=image;
    pose.prop=play::Prop::Strawberry;
    draw();assert(idle==image);
    pose.weight=1;pose.close[0]=pose.close[1]=1;
    pose.appear=0;
    auto fists=draw();
    for(int i=0;i<2;++i)check(i,fists.hand[i]);
    const auto hidden=image;
    pose.side=1;
    draw();assert(hidden==image);
    for(int i=0;i<2;++i){
        pose.side=i;pose.close[i]=0;pose.appear=0;
        auto palm=draw().hand[i];check(i,palm);
        auto open=image;assert(open!=hidden);
        pose.appear=1;
        draw();
        int changed=0;
        for(int y=0;y<n;++y)for(int x=0;x<n;++x)if(image[y*n+x]!=open[y*n+x]){
            assert(std::abs(x+.5f-palm.x*n)<n*.06f);
            assert(y+.5f<(palm.y+.02f)*n && y+.5f>(palm.y-.11f)*n);
            ++changed;
        }
        assert(changed>=4);
        pose.close[i]=1;
    }
    pose.prop=play::Prop::Basket;
    for(float dx:{-.06f,.06f}){
        pose.hand[0]={.39f+dx,.50f};pose.hand[1]={.61f+dx,.50f};
        auto basket=draw();
        for(int i=0;i<2;++i)check(i,basket.hand[i]);
    }
    pose.prop=play::Prop::None;
    pose.hand[0]={.30f,.445f};pose.hand[1]={.70f,.445f};
    auto exchange=draw();
    for(int i=0;i<2;++i)check(i,exchange.hand[i]);
    pose.prop=play::Prop::Ball;pose.bend=1;pose.chase=true;
    for(int i=0;i<2;++i){
        pose.side=i;pose.gaze=i?.55f:-.55f;
        pose.hand[i]={i?.68f:.32f,.90f};
        const auto point=draw().hand[i];
        assert(std::hypot(point.x-pose.hand[i].x,point.y-.90f)<.013f);
        auto color=image[int(point.y*n)*n+int(point.x*n)];
        assert((color>>24) && ((color>>8)&255)>80);
        pose.hand[i]={i?.69f:.31f,.65f};
    }
    pose.weight=0;
    draw();assert(idle==image);
}
void pixels(garden::Painter& artist,int n,int index){
    using namespace Gdiplus;
    std::vector<unsigned> pixels(n*n);
    Bitmap bmp(n,n,n*4,PixelFormat32bppPARGB,reinterpret_cast<BYTE*>(pixels.data()));
    Graphics g(&bmp);
    g.ScaleTransform(float(n)/garden::canvas,float(n)/garden::canvas);
    artist.costume(garden::costumes[index]);
    assert(artist.target(-1,.4f).part==Miss && artist.target(1,.4f).part==Miss);
    auto render=[&](Sample sample){
        garden::Frame f;f.live=true;f.pose.age=f.pose.time=.78;f.reaction=sample;
        artist.draw(g,f,pixels.data());
    };
    auto hit=[&](int x,int y){return artist.target((x+.5f)/n,(y+.5f)/n);};
    render({});
    int zones[7]{},sides[2]{},middle=0;
    for(int y=0;y<n;++y)for(int x=0;x<n;++x)if(pixels[y*n+x]>>28){
        Hit t=hit(x,y);
        assert(t.interactive());
        ++zones[t.part];
        if(t.center())++middle;
        if(t.part==Hand)++sides[t.side>0];
    }
    for(auto part:{Head,Cheek,Hand,Coat,Shoe,Prop}){
        if(!zones[part])std::fprintf(stderr,"missing %d skin=%d size=%d\n",int(part),index,n);
        assert(zones[part]>0);
    }
    assert(sides[0] && sides[1] && middle);
    if(index==0)assert(hit(n/2,n/2).center());
    if(index==0)assert(hit(n/2,n/7).part==Head && hit(n/2,int(n*.24f)).part==Cheek);
    for(auto sample:{perform(Invite,1,.82f),perform(Clap,1,.13f)}){
        render(sample);
        int palm=0;
        for(int y=0;y<n*.42f;++y)for(int x=n/2;x<n;++x)if(pixels[y*n+x]>>29){
            auto t=hit(x,y);
            if(t.part==Hand && t.side>0)++palm;
        }
        if(!palm)std::fprintf(stderr,"missing palm skin=%d size=%d\n",index,n);
        assert(palm>0);
    }
    playPalms(artist,n);
}
}
int main(){
    _set_error_mode(_OUT_TO_STDERR);_set_abort_behavior(0,_WRITE_ABORT_MSG|_CALL_REPORTFAULT);
    routes();gestures();bodyTaps();guiding();
    Gdiplus::GdiplusStartupInput input;ULONG_PTR token{};
    assert(Gdiplus::GdiplusStartup(&token,&input,nullptr)==Gdiplus::Ok);
    motion();
    {
        garden::Painter artist(L"resources/garden/emma.png");
        artist.pixelStyle(true);assert(artist.ready());
        for(int n:{84,168,252,336})for(int i=0;i<garden::costumeCount;++i)pixels(artist,n,i);
    }
    Gdiplus::GdiplusShutdown(token);
    std::puts("PASS: six regions, 18 taps, 136 lines, gesture blends, fists, berry, basket, handoff and pickup across 7 skins x 4 sizes");
}
