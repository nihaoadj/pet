#include "../src/garden/painter.h"
#include "../src/garden/motion.h"
#include "../src/garden/model.h"
#include "../src/garden/seating.h"
#include "../src/garden/kitty_entry.h"
#include "../src/garden/idol_motion.h"
#include "../src/garden/wilis_motion.h"
#include "../src/garden/chuqing_motion.h"
#include "../src/garden/nymph_motion.h"
#include "../src/garden/nymph_drape.h"
#include <cassert>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <vector>

using namespace garden;
using namespace Gdiplus;
namespace {
constexpr Area area{-1920,0,0,1032};

void familyApproach(){
    using family::Approach;
    using family::Square;
    auto same=[](Square a,Square b){
        return a.x==b.x && a.y==b.y && a.size==b.size;
    };
    auto inside=[](Square s){
        return s.x>=area.left && s.x+s.size<=area.right && s.y>=area.top && s.bottom()<=area.bottom;
    };
    for(int e:{84,168,252,336})for(int l:{105,210,315,420})for(bool right:{false,true}){
        Square child{right?-e:area.left,6,e},father{right?area.left:-l,area.bottom-l,l};
        Approach a(area,child,father);
        assert(a.mirror==right && a.travel>0 && a.length()<20);
        assert(same(a.sample(0,false).box,child) && same(a.sample(0,true).box,father));
        assert(inside(a.stage) && inside(a.mark) && inside(a.beside));
        assert(a.beside.bottom()==father.bottom() && (a.beside.center()>father.center())==right);
        float last=0;
        for(float t=0;t<a.arrival;t+=1.f/120){
            float q=a.progress(t);
            assert(q>=last && q<=1 && q-last<.035f);
            last=q;
        }
        auto half=a.sample(.13f+a.travel/2,false);
        assert(half.jog>.9f && std::abs(2*half.box.x-a.mark.x-child.x)<=1);
        assert(a.together(a.arrival) && !a.together(a.end()));
        assert(a.sample(a.end(),true).release && a.sample(a.end(),false).release);
        assert(same(a.sample(a.length(),false).box,a.beside));
        assert(same(a.sample(a.length(),true).box,father));
        // Repeat at unequal zoom levels without running backwards.
        Approach again(area,a.beside,father);
        assert(again.travel==0 && same(again.beside,a.beside));
        assert(again.motion(again.arrival)==0 && again.end()==again.arrival+family::duration);
    }
    // Leo is already lowering his knee while she is running. Both
    // windows must join the same clip without replaying the invitation.
    for(int distance:{275,550,1490})for(bool right:{false,true}){
        Approach a(area,{right?-300:-300-distance,410,252},
                        {right?-300-distance:-300,347,315});
        assert(a.travel>0 && a.mirror==right);
        auto face=a.sample(.2f,true);
        assert((right?-face.turn:face.turn)>.35f && !face.release);
        assert(a.sample(a.travel,true).pose>0 && a.sample(a.travel,false).jog>0);
        assert(a.motion(a.travel+.1f)>0 && a.motion(a.arrival)<=1.f);
        float last=0;
        for(float t=0;t<a.end();t+=1.f/120){
            assert(a.motion(t)>=last && a.motion(t)-last<.009f);
            last=a.motion(t);
        }
        for(bool parent:{false,true}){
            auto s=a.sample(a.arrival-.001f,parent);
            assert(s.pose>.999f && s.mirror==right);
            assert(std::abs(a.motion(a.arrival)-s.motion)<.002f);
        }
    }
    // Entering the shared canvas must not magnify either desktop model,
    // even when DPI rounding affects the two window widths differently.
    for(int zoom:{50,75,100,125,150,200})for(int dpi:{96,120,144,168,192}){
        int e=MulDiv(defaultSize*zoom,dpi,9600),l=MulDiv(leoSize*zoom,dpi,9600);
        Approach a({0,0,3840,960},{40,960-e,e},{2050,960-l,l});
        float foot=family::padY+508+25*a.view.leo+a.view.offsetY;
        assert(std::abs(a.stage.y+foot*a.stage.size/family::field-(960-.032f*l))<1);
        for(bool parent:{false,true}){
            for(float t:{0.f,a.arrival-.2f,a.arrival,a.end()-.02f,a.end()+.2f,a.length()}){
                auto s=a.sample(t,parent);
                float projected=s.stage*(parent?s.view.leo:s.view.emma)*canvas/(family::field*modelScale);
                assert(std::abs(projected-s.native)<.001f);
            }
        }
    }
    Approach corner(area,{-1850,860,168},{-1920,0,210});
    assert(corner.mirror && inside(corner.stage) && inside(corner.beside));
    Approach overlap(area,{-1880,800,168},{-1870,780,210});
    assert(overlap.mirror && overlap.travel==0 && overlap.beside.center()>overlap.leo.center());
}

void seatedVolume(){
    // Sample the same waist, hip and knee sections during the descent.
    // A single linear shear used to collapse the two outer skirt tiers.
    P previous{};
    for(int i=0;i<=60;++i){
        const float w=smooth(i/60.f);
        const float down=sitting::drop(w),forward=sitting::reach(w),belt=208+down;
        P hip{110,belt+23,-3},knee{110,belt+120,6},foot{110,414+down,0};
        sitting::bend(hip,knee,foot,down,forward);
        LegPose legs[2]{{hip,knee,foot},{hip-P{30,0,0},knee-P{30,0,0},foot-P{30,0,0}}};
        auto cloth=[&](float h,float z){
            Mapped v{{95,belt+h,z}};
            sitting::drape(v,belt,down,forward,legs);
            assert(std::isfinite(v.light) && v.light>0);
            return v.p;
        };
        if(down>=sitting::fullDrop*.25f){
            for(auto leg:legs)for(int h=38;h<=124;h+=2){
                Mapped v{{leg.hip.x,belt+h,19}};
                sitting::drape(v,belt,down,forward,legs);
                P axis=leg.knee-leg.hip;
                float t=std::clamp((v.p-leg.hip).dot(axis)/axis.dot(axis),0.f,1.f);
                assert((v.p-leg.hip-axis*t).length()>14.8f);
            }
        }
        assert(std::abs(foot.y-414)<.001f);
        assert((cloth(0,18)-P{95,belt,18}).length()<.001f);
        assert((cloth(180,26)-P{95,388,26+forward}).length()<.001f);
        const P upper=cloth(36,32),lower=cloth(82,48);
        assert(lower.y-upper.y>19);
        if(i)assert((lower-previous).length()<4);
        previous=lower;
        if(i==60){
            assert(std::abs(hip.y+13-sitting::stoolTop)<1);
            assert(knee.z>hip.z+80 && knee.y>hip.y+25);
            assert(cloth(55,-24).y>cloth(55,24).y+17);
            assert(cloth(105,26).z>knee.z+14);
        }
    }
    puts("PASS: seated hip support, lap volume, knee clearance and grounded feet");
}

void deskContact(){
    Bitmap source(L"resources/garden/emma.png"),tile(192,192,PixelFormat32bppPARGB);
    Graphics g(&tile);
    Model model;model.init(source);assert(model.ready());
    Frame f;f.scene=Scene::Sleep;f.restPose=RestPose::Desk;
    // The elbows have settled by 1.72 s. Both palms must remain on
    // the wood throughout the head turn and the full breathing cycle.
    V first[2]{};
    for(double age:{1.73,1.94,2.21,2.55,3.3,4.8,5.9,7200.2}){
        f.pose.time=f.pose.age=age;
        model.draw(g,solve(f),f,192,nullptr,{},nullptr);
        for(int i=0;i<2;++i){
            if(age==1.73)first[i]=model.grip[i];
            assert((model.grip[i]-first[i]).length()<.01f);
            float surface=453+(restSurface(i?121.f:101.f)-208)*modelScale;
            float gap=(surface-model.grip[i].y)/modelScale;
            assert(gap>4 && gap<5.5f);
        }
        assert(model.grip[0].x>model.grip[1].x);
    }
    puts("PASS: crossed palms follow the desk plane through head descent and breathing");
}

void floatingSleep(Painter& artist){
    // Sample the actual layered-window buffer at the resting cadence.
    // The empty area beside the classic hat should always contain ink,
    // including when one of the three letters wraps around.
    artist.pixelStyle(true);artist.costume(Costume::Classic);
    constexpr int size=252;
    std::vector<unsigned> px(size*size),prev;
    Bitmap image(size,size,size*4,PixelFormat32bppPARGB,reinterpret_cast<BYTE*>(px.data()));
    Graphics g(&image);g.ScaleTransform(float(size)/canvas,float(size)/canvas);
    for(auto style:{RestPose::Standing,RestPose::Seated,RestPose::Desk}){
        Frame f;f.live=true;f.scene=Scene::Sleep;f.restPose=style;
        f.pose.action=Action::Sleep;f.pose.age=settleTime(style);
        for(int j=0;j<=48;++j){
            f.pose.time=1.+j/12.;
            artist.draw(g,f,px.data());
            int changed=0,visible=0,partial=0;
            for(int y=8;y<123;++y)for(int x=163;x<196;++x){
                int i=y*size+x;
                unsigned alpha=px[i]>>24;
                visible+=alpha>90;
                partial+=alpha>0 && alpha<255;
                if(j)changed+=prev[i]!=px[i];
            }
            assert(visible>=8 && partial>0 && (!j || changed>5));
            prev=px;
        }
    }
    puts("PASS: three rest styles, moving translucent sleep marks at 12 Hz, no empty frames");
}

void behavior() {
    Garden g(87);
    g.pet.x=-980;g.pet.y=720;g.pet.roam=false;
    g.notify(garden::Status::Working);
    for(int i=0;i<800;++i)g.tick(.016,area,300,0,0);
    assert(g.scene==Scene::Read&&g.frame().studying);
    g.notify(garden::Status::Done);
    assert(g.scene==Scene::Gift);
    for(int i=0;i<360;++i)g.tick(.016,area,300,0,0);
    assert(g.scene==Scene::Idle&&g.status==garden::Status::Idle);
    g.play(Scene::Still);
    g.tick(.12,area,300,1,1);
    assert(g.rate()==0 && g.scene==Scene::Still);
    g.play(Scene::Sleep);
    g.tick(.2,area,300,1,1);g.tick(.2,area,300,1,1);g.tick(.2,area,300,1,1);
    assert(g.rate()==60);
    g.tick(.2,area,300,0,0);g.tick(.2,area,300,0,0);
    assert(g.rate()==12);
    g.play(Scene::Idle);
    int seen=0,prior=-1;
    for(int trial=0;trial<24;++trial){
        g.toggleRest();
        int mode=int(g.frame().restPose);
        assert(mode!=prior && g.rate()==60 && !g.canFeed());
        prior=mode;seen|=1<<mode;
        for(int i=0;i<166;++i){
            g.tick(1./60,area,300,0,0);
            auto rig=solve(g.frame());
            if(mode==int(RestPose::Desk) && g.pet.pose.age>=1.73){
                assert(rig.nap.settle==1 && rig.nap.table==1 && rig.seat==1);
                assert(std::abs(rig.yaw)<.001f);
            }
        }
        assert(g.rate()==12);
        g.toggleRest();
        assert(g.rate()==60);
        for(int i=0;i<120;++i)g.tick(1./60,area,300,0,0);
        assert(g.scene==Scene::Idle && g.canFeed());
    }
    assert(seen==7);
    for(auto velocity:{Velocity{},Velocity{1900,-1350}}){
        g.toggleRest();
        auto style=g.frame().restPose;
        g.play(Scene::Carry);g.release(velocity,300);
        assert(g.asleep() && !g.canFeed());
        g.notify(garden::Status::Working,10);
        for(int i=0;i<720;++i){
            g.tick(1./60,area,300,0,0);
            assert(g.asleep() && g.frame().restPose==style);
        }
        g.perform(Scene::Run,area,300);g.play(Scene::Cheer);
        assert(g.scene==Scene::Sleep && g.rate()==12);
        g.toggleRest();
        for(int i=0;i<120;++i)g.tick(1./60,area,300,0,0);
        assert(!g.asleep() && g.scene==Scene::Idle);
    }
    g.toggleRest();g.play(Scene::Carry);g.release({1500,0},300);
    g.toggleRest();
    for(int i=0;i<300;++i)g.tick(1./60,area,300,0,0);
    assert(g.scene==Scene::Idle && !g.asleep());
    g.toggleRest();g.tick(.18,area,300,0,0);g.toggleRest();
    g.tick(.2,area,300,0,0);assert(g.scene==Scene::Idle);
    g.play(Scene::Carry);
    g.release({1900,-1350},300);
    assert(g.flying());
    for(int i=0;i<300;++i){
        g.tick(1./120,area,300,0,0);
        assert(g.pet.x>=area.left && g.pet.x+300<=area.right);
    }
    assert(g.scene==Scene::Idle && g.pet.y==area.bottom-300);
    for(const auto& option:choices) {
        g.pet.x=-980;
        g.perform(option.scene,area,300);
        int ticks=int(std::ceil(144*(duration(option.scene)+.75)));
        for(int i=0;i<ticks;++i)g.tick(1./144,area,300,0,0);
        assert(g.scene==(option.scene==Scene::Still?Scene::Still:Scene::Idle));
    }
    g.play(Scene::Idle);
    for(int i=0;i<300;++i)g.tick(.1,area,300,.4,-.2);
    assert(g.scene==Scene::Idle);
    puts("PASS: sleep, pose lock, status, drag, 23 actions, return to idle and disabled roaming");
}

void randomActivity() {
    constexpr int runs=2048;
    constexpr double dt=.05;
    std::array<double,8> waits{};
    std::array<int,8> energetic{};
    std::array<Scene,8> first{};
    for(unsigned slot=0;slot<waits.size();++slot) {
        // Use a common launch seed, as if all roles were created at once.
        Garden g(8701,slot);
        g.pet.x=-980;
        bool seen[32]{};
        std::array<Scene,3> recent{};
        int quiet=0;
        for(int n=0;n<runs;++n) {
            int idle=0;
            while(g.scene==Scene::Idle && idle<300) {
                g.tick(dt,area,300,0,0);
                ++idle;
            }
            assert(idle<300);
            if(n)waits[slot]+=idle*dt;
            else first[slot]=g.scene;
            assert(std::find(recent.begin(),recent.end(),g.scene)==recent.end());
            recent={g.scene,recent[0],recent[1]};
            auto option=std::find_if(std::begin(choices),std::end(choices),
                                     [&](Choice v){return v.scene==g.scene;});
            assert(option!=std::end(choices) && g.scene!=Scene::Still);
            seen[int(g.scene)]=true;
            quiet+=option->pace==Pace::Quiet;
            energetic[slot]+=option->pace==Pace::Lively;
            for(int t=0;t<200 && g.scene!=Scene::Idle;++t)g.tick(dt,area,300,0,0);
            assert(g.scene==Scene::Idle);
        }
        for(auto v:choices)if(v.scene!=Scene::Idle && v.scene!=Scene::Still)assert(seen[int(v.scene)]);
        waits[slot]/=runs-1;
        std::printf("Role %u: mean idle %.2fs, lively %d, quiet %d (out of %d)\n",
                    slot+1,waits[slot],energetic[slot],quiet,runs);
    }
    assert(energetic[1]>energetic[2]*2);
    assert(std::any_of(first.begin(),first.end(),[&](Scene s){return s!=first[0];}));
    std::sort(waits.begin(),waits.end());
    for(size_t i=1;i<waits.size();++i)assert(waits[i]-waits[i-1]>.6);

    Garden a(23,1),b(23,1),other(56,5);
    for(int i=0;i<15000;++i) {
        a.tick(dt,area,300,0,0);
        if(i%7==0)other.say();
        other.tick(dt,area,300,0,0);
        b.tick(dt,area,300,0,0);
        assert(a.scene==b.scene && a.pet.pose.age==b.pet.pose.age && a.pet.x==b.pet.x);
    }
    // Repeated manual requests stay available. The next automatic choice
    // still excludes these gestures, even after sleep or a landing.
    for(unsigned seed=0;seed<128;++seed) {
        Garden g(seed);
        for(auto s:{Scene::Nod,Scene::Jump,Scene::Wave,Scene::Wave,Scene::Sleep,Scene::Land,Scene::Idle}) {
            g.play(s);
            assert(g.scene==s);
        }
        g.pet.pose.age=20;
        g.tick(dt,area,300,0,0);
        assert(g.scene!=Scene::Nod && g.scene!=Scene::Jump && g.scene!=Scene::Wave && g.scene!=Scene::Idle);
    }
    puts("PASS: 16384 automatic gestures, three-gesture exclusion, independent timing and manual priority");
}

void gaitChecks() {
    constexpr int size=252;
    constexpr Area desk{-2000,0,2000,1100};
    double drift=0;
    int contacts=0;
    for(bool run:{false,true})for(int dir:{-1,1})for(int hz:{30,60,82,120,144,165,240}) {
        Garden pet(5);
        pet.pet.roam=false;
        pet.perform(run?Scene::Run:Scene::Walk,desk,size);
        pet.pet.pose.facing=dir;
        bool held[2]{};
        double anchor[2]{};
        int flights=0;
        while(pet.scene!=Scene::Idle) {
            auto r=solve(pet.frame());
            const auto& g=r.gait;
            if(g.weight>=1) {
                if(!g.foot[0].planted&&!g.foot[1].planted)++flights;
                assert(dir*r.yaw>60);
                for(int i=0;i<2;++i) {
                    const auto& f=g.foot[i];
                    assert(std::isfinite(f.kneeZ) && f.clearance>=-.02f);
                    float thigh=P{f.kneeX-f.hipX,f.kneeY-(gait::hipY+g.drop),f.kneeZ-f.hipZ}.length();
                    float calf=P{f.kneeX-f.jointX,f.kneeY-f.jointY,f.kneeZ-f.jointZ}.length();
                    assert(std::abs(thigh-gait::thigh)<.005f && std::abs(calf-gait::calf)<.005f);
                    if(f.planted) {
                        float a=f.pitch*radians;
                        float floor=f.jointY+gait::ankleHeight*std::cos(a)-f.pinZ*std::sin(a);
                        assert(std::abs(floor-gait::floorY)<.001f);
                        // Factor out heel-to-toe roll, project onto the moving
                        // desktop and compare with the first support sample.
                        float z=f.jointZ+gait::ankleHeight*std::sin(a)+f.pinZ*(std::cos(a)-1);
                        float projected=z*std::sin(r.yaw*radians)+f.jointX*std::cos(r.yaw*radians);
                        double pos=pet.pet.x+projected*size*modelScale/canvas;
                        if(!held[i]){anchor[i]=pos;++contacts;}
                        drift=std::max(drift,std::abs(pos-anchor[i]));
                    }
                    held[i]=f.planted;
                }
            }
            pet.tick(1./hz,desk,size,0,0);
        }
        assert((flights>0)==run);
        assert(std::abs(pet.pet.x-dir*size*gait::travel(run,10))<.001);
    }
    std::printf("Ground contact: %d supports, max computed drift %.5f px\n",contacts,drift);
    assert(contacts>90 && drift<.01);
    // Even with insufficient room for a full sprint, slow down and return
    // to the normal stance instead of snapping into idle at the edge.
    Garden shortRun(12);
    shortRun.pet.roam=false;shortRun.pet.x=50;
    Area narrowDesk{0,0,410,700};
    shortRun.perform(Scene::Run,narrowDesk,size);
    assert(shortRun.pet.pose.facing==1 && shortRun.frame().strideScale<.3f);
    for(int i=0;i<40;++i) {
        shortRun.tick(i%3==0?.123:.018,narrowDesk,size,0,0);
        assert(shortRun.pet.x>=0 && shortRun.pet.x<=158);
    }
    assert(shortRun.scene==Scene::Idle && std::abs(shortRun.pet.x-158)<.001);
}

void runningJoints() {
    // Sample the posed mesh joints, including entry/exit blends and the
    // wrap from the last recovery key to the first heel contact.
    float peakKnee=0,peakWrist=0;
    for(float stride:{0.f,.1f,.3f,.5f,.7f,.9f,1.f}) {
        P knee[2]{},wrist[2]{},dk[2]{},dw[2]{};
        for(int ms=0;ms<=1650;++ms) {
            double t=ms*.001;
            Rig r=solve({{Action::Run,4+t,t,0,0,1},Scene::Run,false,stride});
            for(int i=0;i<2;++i) {
                auto leg=runLeg(r,i);
                auto arm=Model::armPose(r,i);
                assert(std::isfinite(leg.knee.y) && std::isfinite(arm.wrist.z));
                if(r.gait.weight>=1) {
                    assert((leg.ankle-leg.hip).length()<gait::thigh+gait::calf-1.7f);
                    assert(std::abs((leg.knee-leg.hip).length()-gait::thigh)<.005f);
                    assert(std::abs((leg.ankle-leg.knee).length()-gait::calf)<.005f);
                    assert(std::abs((arm.elbow-arm.shoulder).length()-62)<.005f);
                    assert(std::abs((arm.wrist-arm.elbow).length()-54)<.005f);
                    assert(std::abs((arm.fingers-arm.wrist).length()-29)<.005f);
                    assert(r.gait.foot[i].clearance>=-.02f);
                }
                P k=leg.knee-knee[i],w=arm.wrist-wrist[i];
                if(ms>=2) {
                    peakKnee=std::max(peakKnee,(k-dk[i]).length());
                    peakWrist=std::max(peakWrist,(w-dw[i]).length());
                }
                knee[i]=leg.knee;wrist[i]=arm.wrist;dk[i]=k;dw[i]=w;
            }
        }
    }
    std::printf("Peak 1 ms second differences: knee %.4f wrist %.4f (model units)\n",peakKnee,peakWrist);
    assert(peakKnee<.055f && peakWrist<.025f);
    // Case rises after the shoulder and turns inward as the opposite
    // foot lands. The free elbow has already begun to travel back.
    auto lifted=runSwing(0,.5f),free=runSwing(1,.5f);
    assert(lifted.wristOut<0 && lifted.fore>90 && free.upper<-55);
    assert(runSwing(0,.42f).upper>lifted.upper);
    assert(runSwing(0,.56f).boxPitch>lifted.boxPitch);
}

void costume(Painter& artist) {
    // Check the original costume frame's landmarks with a few pixels of
    // tolerance for clothing and the slightly rotated shoulders.
    Bitmap image(548,548,PixelFormat32bppPARGB);
    {
        Graphics g(&image);g.Clear(Color(0,0,0,0));
        g.ScaleTransform(548.f/canvas,548.f/canvas);
        artist.draw(g,{{},Scene::Still});
    }
    auto sample=[&](int x,int y){
        Color c;assert(image.GetPixel(x+175,y+45,&c)==Ok);return c;
    };
    for(auto xy:{V{94,22},V{90,91},V{95,170},V{88,290},V{131,239},V{32,294},V{72,460}})
        assert(sample(int(xy.x),int(xy.y)).GetA()>180);
    auto hat=sample(94,22),bib=sample(95,165),flask=sample(134,245);
    assert(hat.GetR()>hat.GetB() && bib.GetG()>bib.GetR() && flask.GetR()>flask.GetG());
    auto neck=sample(98,117);
    assert(neck.GetA()>220 && neck.GetR()>neck.GetB()+12);
    assert(sample(94,377).GetA()==0&&sample(32,35).GetA()==0);
    // Passing keys retain velocity even with uneven intervals. A reversal
    // or hold has zero tangent and must not overshoot the tracked point.
    constexpr actions::Key path[]{
        {0,{},{},0},{.4f,{},{},8},{1.4f,{},{},20},{2,{},{},17},{3,{},{},17}};
    auto value=[&](float t){return actions::sample(path,t).hipX;};
    float incoming=(value(.4f)-value(.399f))*1000;
    float outgoing=(value(.401f)-value(.4f))*1000;
    assert(incoming>12 && std::abs(incoming-outgoing)<.15f);
    assert(value(-1)==0 && value(1.4f)==20 && value(2.5f)==17 && value(4)==17);
    for(int i=0;i<=300;++i) {
        float t=i*.01f;
        assert(value(t)>=0 && value(t)<=20);
        if(t>=1.4f)assert(value(t)>=17);
    }
    auto at=[](Scene s,double age){return solve({{Action::Idle,age,age},s});};
    Rig idle=at(Scene::Idle,0);
    assert(idle.arm[0].fingers.y>idle.belt.y && idle.caseScale==1);
    assert(idle.arm[1].shoulder.y-idle.arm[0].shoulder.y>10);
    assert(idle.leg[1].ankle.y+8<idle.leg[0].ankle.y);
    assert(idle.arm[0].shoulder.y-idle.chin.y>32);
    Rig lock=at(Scene::Still,70);
    assert((lock.chin-idle.chin).length()<.1f);
    for(auto choice:choices) {
        if(duration(choice.scene)==0)continue;
        Rig neutral=at(choice.scene,duration(choice.scene));
        auto rest=at(Scene::Idle,duration(choice.scene));
        assert((neutral.chin-rest.chin).length()<.1f);
        for(int i=0;i<2;i++)
            assert((neutral.arm[i].wrist-rest.arm[i].wrist).length()<.1f);
    }
    assert(at(Scene::Kiss,1).arm[0].fingers.y<300);
    assert(at(Scene::Kiss,2.19).leg[0].ankle.y<745);
    assert(at(Scene::Shy,1.97).arm[0].fingers.y<250);
    auto offer=at(Scene::Toolbox,1.33),lift=at(Scene::Toolbox,1.60);
    assert(offer.reach>.99f && offer.liftCase<.2f);
    assert(lift.yaw>80 && lift.yaw<90 && lift.liftCase>.99f && lift.nod<-.55f);
    assert(lift.leg[1].ankle.y<720 && lift.leg[0].ankle.y==stance[0].ankle.y);
    auto rear=at(Scene::Toolbox,1.96);
    assert(rear.yaw>170 && rear.yaw<190 && rear.reach<.04f);
    auto kick=at(Scene::Toolbox,2.4);
    assert(kick.leg[0].ankle.y<700 && kick.leg[1].ankle.y==stance[1].ankle.y);
    assert(at(Scene::Toolbox,3.4).yaw>355);
    assert(at(Scene::Lookout,1.32).nod>1 && at(Scene::Lookout,1.32).caseScale==1);
    assert(at(Scene::Lookout,3.8).look<-30 && at(Scene::Lookout,4.9).look>30);
    puts("PASS: video palette, costume, stance, turn, knee lift and hand keyframes");
}

// Flood from the entire hem. Any large unconnected island farther down
// during a turn or jump would be a detached foot or a gap at the boot.
void boots(const unsigned* pixels,bool sparkles=false) {
    constexpr int size=300,hem=186;
    std::array<unsigned char,(size-hem)*size> visited{};
    std::vector<int> connected;
    auto visit=[&](int i) {
        if(i<0 || i>=int(visited.size()) || visited[i] || (pixels[i+hem*size]>>24)<40)return;
        connected.push_back(i);visited[i]=1;
    };
    for(int x=0;x<size;++x)visit(x);
    auto flood=[&] {
        for(size_t j=0;j<connected.size();++j){
            int i=connected[j];
            for(int dy:{-size,0,size})for(int dx:{-1,0,1})visit(i+dy+dx);
        }
    };
    flood();
    assert(connected.size()>250);
    int isolated=0;
    for(int i=(220-hem)*size;i<int(visited.size());++i) {
        if(visited[i] || (pixels[i+hem*size]>>24)<=128)continue;
        if(sparkles) {
            // Separate points of light may flank the train. A missing
            // ankle still leaves a large connected piece of the shoe.
            connected.clear();visit(i);flood();
            assert(connected.size()<12);
        } else ++isolated;
    }
    assert(isolated<12);
}

void pixelChecks(Painter& artist) {
    artist.pixelStyle(true);
    // Classic uses the same adaptive grid as the two dresses. At 504
    // pixels a 2x copy of the old 252 px sprite no longer suffices.
    for(int width:{84,126,168,189,252,300,315,378,504,672,756}) {
        std::vector<unsigned> pixels(width*width+1,0x12345678);
        Bitmap image(width,width,width*4,PixelFormat32bppPARGB,reinterpret_cast<BYTE*>(pixels.data()));
        Graphics g(&image);
        g.ScaleTransform(float(width)/canvas,float(width)/canvas);
        artist.draw(g,{{},Scene::Still},pixels.data());
        assert(pixels.back()==0x12345678);
        pixels.pop_back();
        int visible=0,subpixel=0;
        for(int y=0;y<width;++y)for(int x=0;x<width;++x) {
            unsigned p=pixels[y*width+x];
            assert(!p || (p>>24)==255);
            visible+=p!=0;
            if(width==504 && p!=pixels[(y&~1)*width+(x&~1)])++subpixel;
        }
        assert(visible>width*width/12);
        if(width==504)assert(subpixel>8000);
        if(width<168 || width>504)continue;
        auto count=[&](int left,int top,int right,int bottom,auto match) {
            int n=0;
            for(int y=top*width/504;y<bottom*width/504;++y)
                for(int x=left*width/504;x<right*width/504;++x) {
                    unsigned p=pixels[y*width+x];
                    if(p && match(int(p>>16&255),int(p>>8&255),int(p&255)))++n;
                }
            return n;
        };
        for(int x:{229,264}) {
            assert(count(x-10,93,x+11,113,[](int r,int g,int b){
                return b>r+22 && g>r+10 && r<82;
            })>=10);
            assert(count(x-6,96,x+6,108,[](int r,int g,int b){
                return r>119 && g>139 && b>160;
            })>=2);
        }
        if(width==504){
            // Frontal cheek span at the smile, below it and near the
            // chin. Ignore dark braids, lip stitches and the neck.
            auto span=[&](int y){
                int left=280,right=214;
                for(int x=215;x<280;++x){
                    unsigned p=pixels[y*width+x];
                    int r=p>>16&255,g=p>>8&255;
                    if(r>132 && r-g<67){left=std::min(left,x);right=x;}
                }
                return right-left+1;
            };
            assert(std::abs(span(126)-47)<=1 && std::abs(span(130)-41)<=1);
            assert(std::abs(span(134)-32)<=1 && std::abs(span(138)-20)<=1);
        }
        float areaScale=float(width*width)/(504*504);
        assert(count(205,30,288,57,[](int r,int g,int b){return r>192 && g>154 && r>b+18;})>500*areaScale);
        assert(count(194,145,325,222,[](int r,int g,int b){return r>155 && g>160 && b>170;})>1500*areaScale);
        assert(count(221,172,268,223,[](int r,int g,int b){return b>r+18 && g>r+23 && g>76;})>900*areaScale);
        assert(count(247,231,306,284,[](int r,int g,int b){return r>105 && r>g+55 && r>b+39;})>210*areaScale);
        assert(count(239,306,280,345,[](int r,int g,int b){return r>95 && b>124 && g>128;})>350*areaScale);
        assert(count(148,258,225,338,[](int r,int g,int b){return g>r+18 && g>b && b>25;})>500*areaScale);
        assert(count(209,419,291,466,[](int r,int g,int b){return r>b+27 && g>b+12 && r>105;})>80*areaScale);
    }
    puts("PASS: Classic woven hat, buttons, cross stitches, shirt, bib, flask, patch, case, laces, alpha and 11 sizes");
}

void classicHugProfile(Painter& artist) {
    Painter father(L"resources/garden/emma.png");
    father.pixelStyle(true);
    father.costume(Costume::Leo);
    artist.pixelStyle(true);
    artist.costume(Costume::Classic);
    // The step toward Leo at frame 842 has a clear gap in front of
    // the face. Measure the outer contour in the full family canvas.
    constexpr int n=int(family::field);
    std::vector<unsigned> pixels(n*n);
    for(bool right:{false,true}) {
        assert(artist.embrace(father,pixels.data(),n,family::seconds(842),right));
        auto solid=[&](int x,int y){return pixels[y*n+(right?n-1-x:x)]!=0;};
        auto edge=[&](int y,int start=217){
            for(int x=start;x>=start-37;--x)
                if(solid(x,y))return x;
            return -1;
        };
        int brow=edge(193),root=edge(199),tip=edge(213),base=edge(220);
        int lip=edge(224),chin=edge(233);
        assert(brow>=195 && std::abs(root-brow)<=2);
        assert(tip-root>=7 && tip-root<=11 && tip-base>=4);
        assert(lip>=base && lip<tip-2 && chin>=198 && chin<=lip-2);
        assert(edge(238)<chin);

        // The fringe sits ahead of the forehead. The chin has a short
        // front and turns gently up toward the braid in the level view.
        assert(artist.embrace(father,pixels.data(),n,family::seconds(856),right));
        int nose=edge(210,355),mouth=edge(220,355),front=edge(230,355);
        int fringe=edge(178,355),forehead=edge(195,355);
        assert(fringe-forehead>=4 && std::abs(fringe-nose)<=3);
        assert(nose-mouth>=4 && nose-mouth<=7 && mouth-front>=2 && mouth-front<=5);
        for(int y=227;y<=231;++y)assert(std::abs(edge(y,355)-front)<=1);
        auto bottom=[&](int x){
            for(int y=238;y>=228;--y)if(solid(x,y))return y;
            return -1;
        };
        int pad=bottom(nose-14);
        assert(pad>=233 && pad<=235);
        for(int dx=12;dx<=20;++dx)assert(std::abs(bottom(nose-dx)-pad)<=1);
        assert(bottom(nose-9)>=pad-4 && bottom(nose-9)<=pad-2);
        assert(bottom(nose-20)<pad && bottom(nose-12)<pad);

        // At first contact the glove hides the far corner. Sample the
        // exposed half of the tilted lip, away from the white glove.
        assert(artist.embrace(father,pixels.data(),n,family::seconds(876),right));
        int lipInk=0,teeth=0;
        for(int x=356;x<=360;++x)for(int j=0;j<2;++j) {
            int y=258+(x-356)/2+j;
            unsigned p=pixels[y*n+(right?n-1-x:x)];
            int red=(p>>16)&255,green=(p>>8)&255;
            lipInk+=green<123 && red>green+18;
            teeth+=green>155;
        }
        assert(lipInk>=5 && teeth<=2);

        // Follow the exposed cheek against the white collar, above
        // the glove. The jaw should turn progressively under the lip.
        auto jawEdge=[&](int y){
            for(int x=336;x<356;++x){
                unsigned p=pixels[y*n+(right?n-1-x:x)];
                int r=(p>>16)&255,g=(p>>8)&255,b=p&255;
                if(r>107 && r>g+8 && r>b+4)return x;
            }
            return 356;
        };
        int upper=jawEdge(244),middle=jawEdge(250),lower=jawEdge(256),baseChin=jawEdge(262);
        assert(upper>=337 && upper<=340 && middle>=340 && middle<=342);
        assert(lower>=343 && lower<=345 && baseChin>=348 && baseChin<=350);
        assert(middle-upper<=lower-middle && lower-middle<baseChin-lower);
    }
    puts("PASS: Classic hug from both sides, fringe, brow, nose, tucked jaw and closed smile");
}

void wardrobeChecks(Painter& artist) {
    static_assert(costumeFrom(0)==Costume::Classic && costumeFrom(1)==Costume::Idol &&
                  costumeFrom(2)==Costume::Nymph && costumeFrom(-1)==Costume::Idol &&
                  costumeFrom(3)==Costume::Kitty && costumeFrom(4)==Costume::Wilis &&
                  costumeFrom(5)==Costume::Chuqing && costumeFrom(6)==Costume::Idol && costumeFrom(7)==Costume::Tulip &&
                  costumeFrom(8)==Costume::Idol && costumeCount==7 && int(Costume::Tulip)==7 &&
                  costumes[6]==Costume::Tulip && costumeIndex(7)==6 && costumeIndex(6)==1);
    auto render=[&](int width,const Frame& pose) {
        std::vector<unsigned> pixels(width*width+1,0x12345678);
        Bitmap image(width,width,width*4,PixelFormat32bppPARGB,reinterpret_cast<BYTE*>(pixels.data()));
        Graphics g(&image);
        g.ScaleTransform(float(width)/canvas,float(width)/canvas);
        artist.draw(g,pose,pixels.data());
        assert(pixels.back()==0x12345678);
        pixels.pop_back();
        for(auto p:pixels)assert(!p || (p>>24)==255);
        return pixels;
    };
    auto stand=[&](int width){return render(width,{{},Scene::Still});};
    const int n=2*PixelArt::size;
    const auto classic=stand(n);
    // Near a full profile, the near button must still have a face and a
    // visible cross. Measure the two turns in the toolbox demonstration.
    for(double age:{1.6,2.65}) {
        auto pic=render(n,{{Action::Idle,age+.5,age},Scene::Toolbox});
        int cx=age<2?274:228,cy=age<2?91:99;
        int dark=0,thread=0,widest=0;
        for(int y=cy-12;y<=cy+12;++y) {
            int span=0;
            for(int x=cx-10;x<=cx+10;++x) {
                auto p=pic[y*n+x];
                int r=p>>16&255,g=p>>8&255,b=p&255;
                if(b>r+21 && g>r+9 && r<88){++span;++dark;}
                if(b>158 && g>136 && b>r+9 && std::abs(x-cx)<5)++thread;
            }
            widest=std::max(widest,span);
        }
        assert(widest>=7 && dark>53 && thread>=2);
    }
    // Landmarks in the 672 px animation frames. A visible glove and
    // leather handle must actually touch, including during the lift.
    struct Hold {Scene scene;double age;int direction,x,y;};
    constexpr Hold holds[]{{Scene::Still,0,1,257,362},{Scene::Toolbox,.68,1,215,396},
        {Scene::Toolbox,1.35,1,472,220},{Scene::Toolbox,1.6,1,473,156},
        {Scene::Run,1.07,1,522,296},{Scene::Run,1.31,-1,213,377},
        {Scene::Run,1.58,1,255,370},{Scene::Walk,2.35,1,278,385}};
    auto glove=[](unsigned p) {
        int r=p>>16&255,g=p>>8&255,b=p&255;
        return r>136 && b>=r+3 && b<r+19 && std::abs(g-r)<9;
    };
    for(auto pose:holds) {
        Frame f{{Action::Idle,pose.age+.5,pose.age,0,0,pose.direction},pose.scene};
        auto pic=render(672,pose.scene==Scene::Still?Frame{{},Scene::Still}:f);
        int contacts=0;
        for(int y=pose.y-11;y<=pose.y+11;++y)for(int x=pose.x-11;x<=pose.x+11;++x) {
            int at=y*672+x;
            auto p=pic[at];
            int r=p>>16&255,g=p>>8&255,b=p&255;
            if(r>g+8 && g>b-4 && r<108)
                for(int delta:{-672,-1,1,672})contacts+=glove(pic[at+delta]);
        }
        assert(contacts>=3);
    }
    for(Scene s:{Scene::Read,Scene::Gift}) {
        auto pic=render(672,{{Action::Idle,1.95,1.45},s});
        int y0=s==Scene::Read?288:304;
        for(int side:{-1,1}) {
            int fingers=0,x0=331+side*(s==Scene::Read?52:11);
            for(int y=y0-13;y<y0+13;++y)for(int x=x0-7;x<x0+7;++x)
                fingers+=glove(pic[y*672+x]);
            assert(fingers>12);
        }
    }
    puts("PASS: Classic profile buttons, glove contact in 8 poses, book and bouquet");
    artist.costume(Costume::Idol);
    auto costume=stand(n);
    int leftGold=0,rightMint=0,pink=0;
    for(int y=0;y<150;++y)for(int x=160;x<325;++x) {
        unsigned p=costume[y*n+x];
        int r=(p>>16)&255,g=(p>>8)&255,b=p&255;
        if(y>90 && y<113 && x<240 && r>220 && g>165 && b<130)++leftGold;
        if(y>90 && y<113 && x>240 && g>168 && b>140 && r<135)++rightMint;
        if(y<94 && r>180 && b>135 && g+32<r)++pink;
    }
    assert(leftGold>30 && rightMint>18 && pink>500);
    for(int width:{84,126,159,160,168,300,319,320,671,672,673,756})stand(width);
    // Compare the button separation against the native 81 s crop. On
    // the standing pose the four blossoms straddle two different arcs.
    for(int width:{189,252,378,504}) {
        auto image=stand(width);
        float scale=float(width)/n;
        auto region=[&](int cx,int cy,int radius,auto test) {
            int count=0;
            for(int y=int((cy-radius)*scale);y<(cy+radius)*scale;++y)
                for(int x=int((cx-radius)*scale);x<(cx+radius)*scale;++x) {
                    unsigned p=image[y*width+x];
                    if(test(int(p>>16&255),int(p>>8&255),int(p&255),x))++count;
                }
            return count;
        };
        float eye[2]{};
        for(int i=0;i<2;++i) {
            int count=region(i?259:229,i?106:108,8,[&](int r,int g,int b,int x) {
                if(r<170 || g<152 || g<=b+32)return false;
                eye[i]+=x+.5f;
                return true;
            });
            assert(count>=5);
            eye[i]/=count;
        }
        assert(std::abs(eye[1]-eye[0]-64.3f*.518f*modelScale*width/canvas)<1.05f);
        // In the standing close-up the dark capsule is 30 px right of
        // the eye midpoint for a 92 px eye spacing. It stays separate
        // from both the lip and the pink clip, even after downsampling.
        float micX=0;
        int capsule=region(254,131,3,[&](int r,int g,int b,int x) {
            if(r<12 || r>145 || g>140 || b>150)return false;
            micX+=x+.5f;
            return true;
        });
        assert(capsule>0);
        float mid=(eye[0]+eye[1])*.5f;
        assert(std::abs(micX/capsule-mid-(eye[1]-eye[0])*30/92)<1.f);
        assert(region(245,127,4,[](int r,int g,int b,int) {
            return r>g+53 && g<146 && b<165;
        })>0);
        assert(region(258,131,2,[](int r,int g,int b,int) {
            return r>140 && r>g+32 && b>g+15;
        })>0);
        assert(region(265,129,3,[](int r,int g,int b,int) {
            return r>=12 && r<135 && g<122 && b<132;
        })>0);
        auto blush=[](int r,int g,int b,int){return r>155 && r>g+24 && b>100;};
        for(V p:{V{175,81},V{190,80},V{250,54},V{280,71}})
            assert(region(int(p.x),int(p.y),5,blush)>0);
        assert(region(329,106,10,blush)>14);
    }
    puts("PASS: Idol eyes, lips, mic, clip, cable, four wreath blossoms and heart at desktop sizes");
    for(auto scene:{Scene::IdolEntry,Scene::IdolBloom}) {
        assert(costumeScene(scene));
        for(auto option:choices)assert(option.scene!=scene);
        constexpr int width=168;
        std::vector<unsigned> buffer(width*width);
        Bitmap frame(width,width,width*4,PixelFormat32bppPARGB,reinterpret_cast<BYTE*>(buffer.data()));
        Graphics ctx(&frame);ctx.ScaleTransform(float(width)/canvas,float(width)/canvas);
        Garden role(25);role.pet.x=-850;role.pet.y=710;role.pet.roam=false;
        role.play(scene);
        role.tick(.13,area,width,0,0);
        role.play(scene);
        assert(role.frame().pose.age==0);
        int frames=0;
        float lastYaw=0,rotation=0;
        while(role.scene==scene) {
            Frame f=role.frame();
            float t=float(f.pose.age);
            auto rig=concert::pose(f,scene==Scene::IdolBloom,t);
            float step=std::remainder(rig.yaw-lastYaw,360.f);
            if(frames) {assert(std::abs(step)<11);rotation+=step;}
            lastYaw=rig.yaw;
            if(frames%12==0) {
                artist.draw(ctx,f,buffer.data());
                for(int x=0;x<width;++x)
                    assert(!(buffer[x]|buffer[width*(width-1)+x]|buffer[x*width]|buffer[x*width+width-1]));
            }
            role.tick(1./60,area,width,0,0);
            assert(++frames<=duration(scene)*60+2);
        }
        assert(role.scene==Scene::Idle && role.pet.x==-850 && role.pet.y==710);
        if(scene==Scene::IdolEntry)assert(rotation>340 && rotation<365);
        Frame finish{{Action::Idle,22,duration(scene)},scene};
        artist.draw(ctx,finish,buffer.data());auto end=buffer;
        finish.scene=Scene::Idle;artist.draw(ctx,finish,buffer.data());
        assert(buffer==end);
        role.play(scene);role.tick(.1,area,width,0,0);role.play(Scene::Carry);
        assert(role.scene==Scene::Carry && role.pet.pose.action==Action::Carry);
    }
    puts("PASS: Idol turn, flower, bounds, idle handoff, replay and interruption");
    artist.costume(Costume::Nymph);
    const auto nymph=stand(n);
    int buttons[2]{},blonde=0,leaves=0;
    int rose=0,pendant=0,pleats=0;
    for(int y=0;y<n;++y)for(int x=0;x<n;++x) {
        unsigned p=nymph[y*n+x];
        int r=(p>>16)&255,g=(p>>8)&255,b=p&255;
        if(y>90 && y<112 && std::abs(std::abs(x-248)-17)<11 && g>r+18 && b>r+18)++buttons[x>=248];
        if(y<94 && r>210 && g>140 && b+35<g)++blonde;
        if(y>219 && y<430 && g>125 && g>r+28 && g>b+20)++leaves;
        if(x>=218 && x<242 && y>=169 && y<196 && r>218 && b<164 && g>143)++rose;
        if(x>=255 && x<288 && y>=224 && y<264 && g>r+20 && b>135 && b>r+36)++pendant;
        if(x>=206 && x<286 && y>260 && y<310 && r>142 && g>180 && g>b+28)++pleats;
    }
    assert(blonde>700 && buttons[0]>22 && buttons[1]>22 && leaves>6500);
    assert(rose>140 && pendant>60 && pleats>550);
    // The circlet must stay above the eyebrows. Flowers on both temples
    // and the raised highlight and shadow of the crown remain distinct.
    int laurel=0,blossoms[2]{},lightLocks=0,darkLocks=0;
    for(int y=30;y<95;++y)for(int x=188;x<308;++x) {
        unsigned p=nymph[y*n+x];
        int r=p>>16&255,g=p>>8&255,b=p&255;
        if(y<73 && g>r+15 && g>b+33)++laurel;
        if(std::abs(x-248)>28 && r>206 && g>211 && b>181)++blossoms[x>=248];
        if(y<55 && r>225 && g>=185 && b+22<g)++lightLocks;
        if(y<55 && r>112 && r<205 && r>g+28 && g>b+14)++darkLocks;
    }
    assert(laurel>60 && blossoms[0]>30 && blossoms[1]>30);
    assert(lightLocks>120 && darkLocks>30);
    // The bare hand wraps around the curved wreath, including the
    // moment it is lifted above the shoulder. Its grip differs at rest.
    constexpr Hold wreath[]{{Scene::Still,0,1,221,307},holds[1],holds[2],holds[3],holds[4],
        {Scene::Run,1.41,1,298,364},
        {Scene::Walk,2.35,1,251,372},{Scene::Walk,2.014,1,299,372},{Scene::Walk,1.846,1,357,367}};
    for(auto pose:wreath) {
        Frame f{{Action::Idle,pose.age+.5,pose.age,0,0,pose.direction},pose.scene};
        auto pic=render(672,pose.scene==Scene::Still?Frame{{},Scene::Still}:f);
        int touches=0;
        for(int y=pose.y-11;y<=pose.y+11;++y)for(int x=pose.x-11;x<=pose.x+11;++x) {
            int at=y*672+x;
            auto p=pic[at];
            int r=p>>16&255,g=p>>8&255,b=p&255;
            if(r>65 && r>g+20 && g>b+20 && b<95)
                for(int step:{-672,-1,1,672}) {
                    auto q=pic[at+step];
                    int red=q>>16&255,green=q>>8&255,blue=q&255;
                    if(red>140 && red>green+10 && green>=blue && blue>94)++touches;
                }
        }
        assert(touches>=3);
    }
    puts("PASS: Nymph laurel, temple blossoms, crown shading and wreath grip");
    // The nearer button must not wrap around the temple. Both blue
    // inlays stay distinct in the rotating head's local screen region.
    constexpr double runningCloseup=.54+110./120; // frame 719 of the half-speed reel
    for(int facing:{-1,1})for(double age:{.40,.52,.64,.76,.88,1.083,runningCloseup}) {
        Frame f{{Action::Idle,age+.5,age,0,0,facing},Scene::Run};
        const auto rig=solve(f);
        auto image=render(n,f);
        float z=4-21*rig.leanBack+rig.gait.weight*rig.gait.chest*1.13f;
        float cx=(484+Rotation(rig.yaw).yaw({rig.chin.x-399,0,z*modelScale}).x)*n/canvas;
        float cy=(rig.chin.y-38*modelScale)*n/canvas;
        int enamel[2]{};
        float pos[2]{};
        assert(cx>55 && cx<n-55 && cy>15 && cy<n-15);
        for(int y=int(cy)-14;y<=int(cy)+14;++y)for(int i=0;i<=54;++i) {
            unsigned p=image[y*n+int(cx)+facing*i];
            int r=(p>>16)&255,g=(p>>8)&255,b=p&255;
            if(g<=r+30 || b<=r+40 || b<122)continue;
            int eye=i>26;
            ++enamel[eye];
            pos[eye]+=i;
        }
        assert(enamel[0]>35 && enamel[1]>25);
        float separation=pos[1]/enamel[1]-pos[0]/enamel[0];
        assert(separation>18 && separation<28);
    }
    puts("PASS: Nymph button visibility and separation through left and right strides");
    // In the close-up the lowest row of the chin used to be an eight
    // pixel shelf. Check both strides at the same instant, including
    // the narrow strip of exposed neck directly below the jaw.
    for(int facing:{-1,1}) {
        constexpr int width=672;
        Frame f{{Action::Idle,runningCloseup+.5,runningCloseup,0,0,facing},Scene::Run};
        auto image=render(width,f);
        auto r=solve(f);
        float z=4-21*r.leanBack+r.gait.weight*r.gait.chest*1.13f;
        int cx=int((484+Rotation(r.yaw).yaw({r.chin.x-399,0,z*modelScale}).x)*width/canvas);
        int cy=int(r.chin.y*width/canvas);
        int tipWidth=0,neck=0;
        for(int y=cy-2;y<=cy+10;++y) {
            int edge=0;
            for(int offset=1;offset<=36;++offset) {
                int i=y*width+cx+offset*facing;
                if(!image[i] || image[i+width])continue;
                if(offset>=17)++edge;
                else if(offset<=14) {
                    auto p=image[i];
                    assert(((p>>16)&255)>130 && ((p>>8)&255)>75);
                    ++neck;
                }
            }
            if(edge)tipWidth=edge;
        }
        assert(tipWidth>=2 && tipWidth<=6 && neck>0);
    }
    puts("PASS: Nymph running chin and warm neck contour");
    // Align the lantern pose to nymph-profile.png by the two inlays.
    // The near eye is 10.8 px lower over a 90.6 px horizontal span.
    {
        constexpr int width=672;
        auto image=render(width,{{Action::Idle,4,3.5,0,0,1},Scene::Lantern});
        int enamel[2]{};
        float rows[2]{},cols[2]{};
        for(int y=126;y<=169;++y)for(int x=268;x<=341;++x) {
            unsigned p=image[y*width+x];
            int r=(p>>16)&255,g=(p>>8)&255,b=p&255;
            if(g<=r+5 || b<=r+20 || b<129)continue;
            int eye=x>=305;
            ++enamel[eye];
            rows[eye]+=y+.5f;
            cols[eye]+=x+.5f;
        }
        assert(enamel[0]>85 && enamel[1]>125);
        for(int i:{0,1}) {cols[i]/=enamel[i]; rows[i]/=enamel[i];}
        float span=cols[1]-cols[0];
        assert(span>37 && span<42);
        float scale=span/90.6f;
        assert(std::abs(rows[1]-rows[0]-10.8f*scale)<1.1f);
        // Check the exposed cheek, the taper under the mouth and the
        // rounded tip, allowing for the one-pixel outer stroke.
        for(auto mark:{V{84,270},V{94,285},V{107,302},V{113,309},V{123,317}}) {
            float x=.5f*(cols[0]+cols[1])+(mark.x-128.7f)*scale;
            int y=int(.5f*(rows[0]+rows[1])+(mark.y-201.2f)*scale);
            int edge=278;
            while(edge<324 && !image[y*width+edge])++edge;
            assert(std::abs(edge+.5f-x)<2.f);
        }
        // Trace the other side from chin to ear. These heights are from
        // the supplied close-up, relative to the midpoint of the eyes and
        // spaced every 10 px at the 90.6 px eye spacing above. At the
        // neck the boundary is a change in shade, not an alpha edge.
        constexpr float jawHeights[]{117.6f,118.3f,114.3f,109.6f,102.9f,96.2f,89.6f,82.2f};
        float mx=.5f*(cols[0]+cols[1]),my=.5f*(rows[0]+rows[1]);
        float totalError=0;
        int count=0;
        for(int x=int(std::ceil(mx));x+.5f<mx+70*scale;++x) {
            float t=(x+.5f-mx)/(10*scale);
            int i=int(t);
            float expected=my+scale*blend(jawHeights[i],jawHeights[i+1],t-i);
            int y=int(expected)-5;
            for(;y<expected+3;++y) {
                auto p=image[y*width+x];
                if(((p>>16)&255)<196 || ((p>>8)&255)<137)break;
            }
            float error=std::abs(y-expected);
            assert(error<1.35f);
            totalError+=error;
            ++count;
        }
        assert(count>=28 && totalError/count<.65f);
        // The tip meets the neck on its far side. A wide, flat base
        // would continue into the transparent pixels on the left.
        assert(image[198*width+305] && !image[201*width+305]);
    }
    puts("PASS: Nymph three-quarter eye slope, cheek and chin-to-ear contour");
    // The two feedback shots match a right turn in Dance and a left
    // stride. In the 17.30 s crop (440,86) the button centres are at
    // (133.5,102.2) and (170.2,95.0). Register the outline to the 672 px
    // Dance frame by their midpoint and horizontal span, without rotation.
    {
        constexpr int width=672;
        auto dance=render(width,{{Action::Idle,2.942,2.442,0,0,1},Scene::Dance});
        auto walk=render(width,{{Action::Idle,1.68,1.18,0,0,-1},Scene::Walk});
        auto edge=[width](const auto& image,int x,int y,int step) {
            for(int i=0;i<30;++i,x+=step) {
                unsigned p=image[y*width+x];
                int red=(p>>16)&255,green=(p>>8)&255;
                if(red<144 || red<=green)return x;
            }
            return -1;
        };
        // Sample every third row below the cheek. An early inward bend
        // loses the last few rows even when the mouth still lines up.
        constexpr float outline[]{395,394.1f,391.5f,389.7f,388,386.2f,384.5f,382.7f,379.2f};
        for(int i=0;i<int(std::size(outline));++i) {
            int right=edge(dance,374,176+3*i,1);
            int left=edge(walk,294,180+3*i,-1);
            assert(std::abs(right-outline[i])<2.25f);
            // Absolute eye midpoints differ, and the walking head tilts
            // further. Allow three pixels for that tilt and pixel rounding.
            assert(std::abs((right-381)-(288-left))<=3);
        }
        // The near cheek used to disappear into the neck shadow. Average
        // the visible depth below the eye line over ten columns so a
        // single step in the pixel outline cannot decide the result.
        auto cheekDepth=[width](const auto& image,int cx,int cy,int facing) {
            int sum=0;
            for(int k=20;k<30;++k) {
                int x=cx-facing*k,h=35;
                for(;h<60;++h) {
                    unsigned p=image[(cy+h)*width+x];
                    if(((p>>16)&255)<196 || ((p>>8)&255)<137)break;
                }
                sum+=h;
            }
            return sum/10.f;
        };
        assert(std::abs(cheekDepth(dance,381,145,1)-49.f)<1.6f);
        assert(std::abs(cheekDepth(walk,288,150,-1)-47.5f)<1.6f);
    }
    puts("PASS: Nymph cheek fullness and smile-to-chin taper in Dance and Walk");
    // Check both sides of the native grid thresholds and return to small
    // sizes after reallocating the depth and material buffers.
    for(int width:{84,126,159,160,168,300,319,320,336,671,672,673,756,1008})stand(width);
    for(int width:{189,252,378,504}) {
        auto image=stand(width);
        float centre[2]{};
        for(int side=0;side<2;++side) {
            int blue=0,deep=0,mint=0;
            float x0=(side?265.f:230.f)*width/504;
            for(int y=91*width/504;y<=114*width/504;++y)
                for(int x=int(x0-11.f*width/504);x<=int(x0+11.f*width/504);++x) {
                    unsigned p=image[y*width+x];
                    int r=(p>>16)&255,g=(p>>8)&255,b=p&255;
                    if(g<=r+18 || b<=r+18)continue;
                    ++blue;centre[side]+=x+.5f;
                    if(b>g+8)++deep;
                    if(g>155)++mint;
                }
            assert(blue>=9 && deep>=2 && mint>=3);
            centre[side]/=blue;
        }
        // Button centres at x=92.6 and 172.1 in the 22.233 s portrait.
        float spacing=79.5f*.459f*modelScale*width/canvas;
        assert(std::abs(centre[1]-centre[0]-spacing)<1.2f);
        // The throat is just under half the eye spacing in the close-up.
        // Check its central band at desktop scale, above the pearl loop.
        float mid=(centre[0]+centre[1])*.5f;
        for(int y=143*width/504;y<=149*width/504;++y) {
            for(int x=int(mid-spacing*.10f);x<=int(mid+spacing*.10f);++x) {
                unsigned p=image[y*width+x];
                assert((p>>24)==255 && ((p>>16)&255)>=200 && ((p>>8)&255)>=125);
            }
        }
    }
    puts("PASS: Nymph eye spacing, inlays, throat shading and desktop resize boundaries");
    artist.costume(Costume::Classic);
    assert(stand(n)==classic);
    artist.costume(Costume::Idol);
    assert(stand(n)==costume);
    artist.costume(Costume::Nymph);
    assert(stand(n)==nymph);
    puts("PASS: button eyes, yarn, blonde curls, leaf skirt, alpha and multiple sizes");
}

// Follow an unbroken column of opaque pixels from the jaw to the shoulders.
// Permit one pixel of lateral travel per scanline for leaning or turning.
void neckContinuity(const unsigned* pixels,int size,const Rig& r) {
    auto g=r.gait;
    float s=float(size)/canvas;
    float z=4-21*r.leanBack+g.weight*g.chest*1.13f;
    float x=484+Rotation(r.yaw).yaw({r.chin.x-399,0,z*modelScale}).x;
    int first=int((x-36)*s),last=int((x+36)*s);
    int y0=int((r.chin.y-12)*s),y1=int((r.chin.y+31)*s);
    assert(first>0 && last<size && y0>0 && y1<size && last-first<31);
    unsigned paths=~0u;
    for(int y=y0;y<=y1;++y) {
        unsigned row=0;
        for(int i=first;i<=last;++i)
            if(pixels[y*size+i])row|=1u<<(i-first);
        paths=row&(paths | (paths<<1) | (paths>>1));
        assert(paths!=0);
    }
}

void kittyTurns() {
    auto pose=[](float t){
        return welcome::pose({{Action::Idle,2+t,t},Scene::KittyEntry},t);
    };
    auto facing=[](const Rig& r){return r.yaw+r.look;};
    // Turning points of the gaze, relative to the wardrobe cut. Lead
    // with the head, follow with the shoulders, then look up again.
    constexpr float lead=welcome::lead;
    Rig frontArc=pose(lead+2.54f),cross=pose(lead+3.12f),rearArc=pose(lead+3.53f),back=pose(lead+4.36f);
    assert(facing(frontArc)>25 && frontArc.yaw<13);
    assert(facing(cross)<-42 && cross.yaw>-10);
    assert(facing(rearArc)<-94 && rearArc.yaw<-30 && rearArc.nod*28>15);
    assert(std::abs(facing(back))<10 && back.nod*28<8);
    assert(welcome::hairLag(lead+3.12f)>2 && welcome::hairLag(lead+4.05f)<-1);
    assert(facing(pose(0))<-30 && facing(pose(.94f))>8);
    assert(welcome::path(0).x<-120 && welcome::path(.52f).y<120);
    assert(welcome::path(1).x>40 && welcome::path(1).y>150);
    assert(welcome::blink(2.76f)>.99f && !welcome::blink(3.1f));
    assert(welcome::grip(-2.f)>.99f && welcome::grip(-.84f)>.99f);
    assert(welcome::winding(-2.5f)==0 && welcome::winding(-1.4f)==1 && welcome::winding(0)==2);
    auto spin=[](float t){
        Frame f{{Action::Idle,t,t},Scene::Toolbox};
        return welcome::gesture(f,solve(f));
    };
    assert(spin(1.08f).look>14 && spin(3.27f).look<-6);
    assert(std::abs(facing(spin(1.56f))-90)<5);
    assert(std::abs(facing(spin(3.92f))-360)<3);
    for(int hz:{30,60,120}) {
        Rig prev=pose(0);
        Rig rotation=spin(0);
        auto toy=welcome::path(0);
        float lastRate=0;
        for(int i=1;i<=duration(Scene::KittyEntry)*hz;++i) {
            float t=float(i)/hz;
            Rig next=pose(t);
            float rate=hz*(facing(next)-facing(prev));
            // Bound turn speed and acceleration, including at the keys.
            assert(std::abs(rate)<245 && hz*std::abs(rate-lastRate)<2300);
            assert(std::abs(next.look)<67 && hz*(next.chin-prev.chin).length()<210);
            auto step=welcome::path(t);
            if(t<duration(Scene::Toolbox)){
                Rig nextSpin=spin(t);
                assert(hz*std::abs(facing(nextSpin)-facing(rotation))<430);
                assert(std::abs(nextSpin.look)<28);
                rotation=nextSpin;
            }
            assert(hz*std::abs(step.yaw-toy.yaw)<320);
            assert(hz*std::abs(step.roll-toy.roll)<370);
            assert(hz*std::abs(step.x-toy.x)<340 && hz*std::abs(step.y-toy.y)<1420);
            assert(step.size>=0 && step.size<=1);
            lastRate=rate;
            prev=next;
            toy=step;
        }
    }
}

void kittyChecks(Painter& artist) {
    kittyTurns();
    artist.pixelStyle(true);
    artist.costume(Costume::Kitty);
    for(int n:{84,126,168,189,252,300,315,378,504,672,756}) {
        std::vector<unsigned> px(n*n+1,0x12345678);
        Bitmap im(n,n,n*4,PixelFormat32bppPARGB,reinterpret_cast<BYTE*>(px.data()));
        Graphics g(&im);
        g.ScaleTransform(float(n)/canvas,float(n)/canvas);
        auto render=[&](Frame f) {
            artist.draw(g,f,px.data());
            assert(px.back()==0x12345678);
            for(int i=0;i<n*n;++i)assert(px[i]==0 || (px[i]>>24)==255);
            for(int j=0;j<n;++j)assert(!(px[j]|px[(n-1)*n+j]|px[n*j]|px[n*j+n-1]));
        };
        auto count=[&](int l,int t,int r,int b,auto color){
            int found=0;
            for(int y=t*n/504;y<b*n/504;++y)for(int x=l*n/504;x<r*n/504;++x) {
                unsigned c=px[y*n+x];
                if(c && color((c>>16)&255,(c>>8)&255,c&255))++found;
            }
            return found;
        };
        auto white=[](int r,int g,int b){return r>192 && g>188 && b>184;};
        auto pink=[](int r,int g,int b){return r>155 && r>g+43 && b>g+9;};
        render({{},Scene::Still});
        auto still=px;
        if(n==672) {
            // Left temple between the button and curl. A peach border
            // used to run all the way from the brow down to the jaw.
            int bright=0;
            for(int y=132;y<=152;++y)for(int x=293;x<=295;++x) {
                unsigned c=px[y*n+x];
                bright+=int(((c>>16)&255)>213 && ((c>>8)&255)>160 && (c&255)>160);
            }
            assert(bright<6);
            // 10 s frontal close-up scaled to the 44 px button spacing.
            // Trace both sides through the mouth rather than accepting
            // a straight slope from the nose down to a pointed chin.
            auto cheekSpan=[&](int y){
                int width=0;
                for(int side:{-1,1}){
                    int x=8;
                    for(;x<49;++x){
                        auto p=px[y*n+328+side*x];
                        if((p>>16&255)<151 || int(p>>8&255)-int(p&255)>13)break;
                    }
                    width+=x;
                }
                return width;
            };
            constexpr int span[]{68,65,62,58,53,47,42};
            for(int i=0;i<7;++i)
                assert(std::abs(cheekSpan(161+3*i)-span[i])<=3);
            // The lower edge now turns under just above the collar.
            auto green=[&](int y){return int(px[y*n+328]>>8&255);};
            assert(green(183)-green(186)>24 && std::abs(green(187)-green(189))<9);
            // In the 10 s portrait the curl separates from the cheek
            // below the pins. The nape must not fill this opening.
            for(int side:{-1,1}) {
                for(int y:{170,172,174}) {
                    auto at=[&](int d){return px[y*n+328+side*d];};
                    assert(at(19) && at(36));
                    int air=0;
                    for(int d=20;d<36;++d)air+=!at(d);
                    assert(air>=2 && air<=9);
                }
            }
        }
        if(n==168) {
            for(int side:{-1,1}) {
                bool gap=false;
                for(int y=42;y<=43;++y)
                    for(int x=6;x<=8;++x)
                        gap|=!px[y*n+82+side*x];
                assert(gap);
            }
        }
        if(n>=168) {
            for(int x:{226,259}) {
                // The 6.38 s swatch is dark navy (mean B-R ~22), with
                // an ivory rim. Check the enamel and the white cross.
                assert(count(x-12,84,x+12,116,[](int r,int g,int b){return r<126 && b>r+16 && b>g+13;})>2);
                assert(count(x-6,95,x+6,108,white)>0);
                assert(count(x-17,32,x+20,76,white)>5);
            }
            assert(count(202,240,296,325,pink)>n*n/115);
            assert(count(142,273,204,326,white)>n*n/870);
            assert(count(202,445,289,491,pink)>n*n/880);
        }
        artist.costume(Costume::Idol);
        render({{},Scene::Still});
        assert(px!=still);
        artist.costume(Costume::Kitty);
        render({{},Scene::Still});
        assert(px==still);
        for(double age:{0.,.25,.49,.69,1.15,1.95,2.76,3.14,3.82})
            render({{Action::Idle,2+age,age},Scene::KittyEntry});
        for(double t:{.42,1.23,1.80,2.90,3.51,4.18,4.25,5.02}) {
            double age=t+welcome::lead;
            render({{Action::Idle,2+age,age},Scene::KittyEntry});
            if(t==1.80)assert(count(126,380,199,465,white)>n*n/410);
            if(t==2.90)assert(count(310,366,390,448,white)>n*n/440);
            if(t==4.18)assert(count(90,360,172,450,white)>n*n/440);
            if(t==4.25) {
                assert(count(110,368,201,440,white)>n*n/390);
                assert(count(110,438,201,487,pink)>n*n/1900);
            }
        }
        if(n==672) {
            // Raised-hand profile, same pose as the close-up in the docs.
            // The lower cheek continues past the curl and rolls under the
            // chin. The raised sleeve must not bridge the space below it.
            render({{Action::Idle,2.06,1.56},Scene::Toolbox});
            auto edge=[&](int y){
                int x=400;
                while(x>350 && !px[y*n+x])--x;
                return x;
            };
            // The 53 s side view has a continuous bridge, a small
            // projecting tip and an inset upper lip.
            assert(edge(126)<edge(132) && edge(132)<edge(136));
            assert(edge(139)-edge(148)>=7 && edge(139)-edge(148)<=12);
            assert(edge(142)>edge(145) && edge(145)>edge(148));
            assert(px[171*n+363] && !px[179*n+363]);
            assert(edge(165)<edge(156) && edge(170)<edge(165));
        }
        Frame tail{{Action::Idle,6,duration(Scene::KittyEntry)},Scene::KittyEntry};
        render(tail);auto end=px;
        tail.scene=Scene::Idle;render(tail);
        assert(px==end);
    }
    constexpr int n=168;
    Garden role(6);role.pet.roam=false;role.pet.x=-550;role.pet.y=430;
    role.play(Scene::KittyEntry);
    std::vector<unsigned> px(n*n);
    Bitmap im(n,n,n*4,PixelFormat32bppPARGB,reinterpret_cast<BYTE*>(px.data()));
    Graphics g(&im);g.ScaleTransform(float(n)/canvas,float(n)/canvas);
    std::vector<double> ms;
    while(role.scene==Scene::KittyEntry){
        auto f=role.frame();
        auto before=std::chrono::steady_clock::now();
        artist.draw(g,f,px.data());
        ms.push_back(std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-before).count());
        neckContinuity(px.data(),n,welcome::pose(f,float(f.pose.age)));
        for(int x=0;x<n;++x)assert(!(px[x]|px[n*(n-1)+x]|px[x*n]|px[x*n+n-1]));
        assert(ms.size()<600);
        role.tick(1./60,area,n,0,0);
    }
    assert(role.scene==Scene::Idle && ms.size()==566 && role.pet.x==-550 && role.pet.y==430);
    role.play(Scene::KittyEntry);
    role.tick(.1,area,n,0,0);
    role.play(Scene::KittyEntry);
    assert(role.frame().pose.age==0);
    role.play(Scene::Carry);
    assert(role.scene==Scene::Carry && role.pet.pose.action==Action::Carry);
    for(auto option:choices)assert(option.scene!=Scene::KittyEntry);
    assert(welcome::path(welcome::lead+1.22f).y<welcome::path(welcome::lead+.5f).y-75);
    assert(welcome::path(welcome::lead+2.28f).z>90 && welcome::path(welcome::lead+3.51f).z<-90);
    std::sort(ms.begin(),ms.end());
    std::printf("PASS: Kitty intro, orbit, idle handoff, replay and interruption. 168 px median %.3f ms p95 %.3f ms\n",
                ms[ms.size()/2],ms[ms.size()*95/100]);
    std::fflush(stdout);
}

void wilisMotionChecks() {
    float maxStep=0,maxDelta=0,maxDrift=0;
    for(int i:{0,1}) {
        P prev[4]{},last[4]{},planted{};
        bool fixed=false;
        for(int j=0;j<=10400;++j) {
            float t=j*.001f;
            Frame f{{Action::Idle,t+.1,t},Scene::WilisBloom};
            Rig r=tide::pose(f,solve(f),t);
            P waist{(r.belt.x-399)/modelScale,(r.belt.y-453)/modelScale,0};
            P a{},b{},c{},d{};
            tide::arms(r,i,t,t+.1f,waist,a,b,c,d);
            Rotation turn(r.yaw);
            P joints[]{turn.yaw(a),turn.yaw(b),turn.yaw(c),turn.yaw(d)};
            if(t>=.69f && t<=9.14f) {
                assert(std::abs((a-b).length()-58)<.005f);
                assert(std::abs((b-c).length()-54)<.005f);
            }
            for(int k=0;k<4;++k) {
                float step=(joints[k]-prev[k]).length();
                float acc=(joints[k]-prev[k]*2+last[k]).length();
                assert(std::isfinite(step) && std::isfinite(acc));
                if(j>0)maxStep=std::max(maxStep,step);
                if(j>1)maxDelta=std::max(maxDelta,acc);
                last[k]=prev[k];prev[k]=joints[k];
            }
            // On both long holds a turning shoulder must not drag the
            // ankle along with it. Compare the world position over time.
            if((t>1.25f && t<4.5f) || (t>6.f && t<8.1f)) {
                P ankle{(r.leg[i].ankle.x-399)/modelScale+(i?4:13),
                        (r.leg[i].ankle.y-453)/modelScale,i?-11.f:11.f};
                P knee{};
                tide::plant(r,i,t,0,{},knee,ankle);
                P world=turn.yaw(ankle);
                if(fixed)maxDrift=std::max(maxDrift,(world-planted).length());
                else planted=world;
                fixed=true;
            } else fixed=false;
        }
    }
    // Millisecond sampling catches elbow-pole flips hidden between
    // frames. The former solver peaked above .06 during hand closure.
    assert(maxStep<.45f && maxDelta<.005f && maxDrift<.001f);
    std::printf("PASS: Wilis 1 ms max step %.4f, second difference %.5f, foot drift %.6f\n",
                maxStep,maxDelta,maxDrift);
}

void wilisChecks(Painter& artist) {
    wilisMotionChecks();
    artist.pixelStyle(true);
    artist.costume(Costume::Wilis);
    for(int n:{84,126,168,189,252,300,315,378,504,672,756}) {
        std::vector<unsigned> px(n*n+1,0x12345678);
        Bitmap im(n,n,n*4,PixelFormat32bppPARGB,reinterpret_cast<BYTE*>(px.data()));
        Graphics g(&im);
        g.ScaleTransform(float(n)/canvas,float(n)/canvas);
        auto render=[&](Frame f) {
            artist.draw(g,f,px.data());
            assert(px.back()==0x12345678);
            for(int i=0;i<n*n;++i)assert(px[i]==0 || (px[i]>>24)==255);
            for(int j=0;j<n;++j)assert(!(px[j]|px[(n-1)*n+j]|px[n*j]|px[n*j+n-1]));
        };
        auto count=[&](int x,int y,int w,int h,auto test) {
            int found=0;
            for(int j=y*n/504;j<(y+h)*n/504;++j)for(int i=x*n/504;i<(x+w)*n/504;++i) {
                auto p=px[j*n+i];
                if(p && test((p>>16)&255,(p>>8)&255,p&255))++found;
            }
            return found;
        };
        render({{},Scene::Still});
        auto portrait=px;
        auto blue=[](int r,int g,int b){return b>r+36 && b>g+12;};
        auto red=[](int r,int g,int b){return r>g+38 && r>b+13;};
        auto pink=[](int r,int g,int b){return r>g+12 && b>g+9;};
        if(n>=168) {
            assert(count(216,51,68,44,blue)>n*n/410);
            assert(count(203,70,24,37,red)>0 && count(269,70,29,37,red)>0);
            assert(count(226,100,17,18,blue)>0 && count(256,100,17,18,blue)>0);
            assert(count(206,227,90,90,pink)>n*n/212);
            assert(count(140,268,64,66,blue)>n*n/460);
        }
        render({{Action::Idle,2.5,1.96},Scene::Toolbox});
        assert(count(206,56,90,64,blue)>n*n/180);
        if(n==672) {
            // The pendant has a dark setting around a bright inner heart,
            // then a separate blue drop below the short chain.
            int setting=0,inlay=0,drop=0;
            for(int y=205;y<=224;++y)for(int x=320;x<=338;++x) {
                auto p=portrait[y*n+x];
                int r=(p>>16)&255,green=(p>>8)&255,b=p&255;
                if(b<r+36 || b<green+10)continue;
                if(y<214 && green<68)++setting;
                if(y<214 && green>130)++inlay;
                if(y>=218 && green>78)++drop;
            }
            assert(setting>=14 && inlay>=6 && drop>=7);
            // Scan both bare shoulders below the necklace and above the
            // ruffles. The old ball joints left a 25-50 level step here.
            for(int y=218;y<=226;++y)for(int start:{294,351}) {
                for(int x=start;x<start+18;++x) {
                    unsigned a=portrait[y*n+x],b=portrait[y*n+x+1];
                    assert(a && b);
                    assert(std::abs(int((a>>8)&255)-int((b>>8)&255))<10);
                }
            }
            // Match the pose of the profile comparison. Anchor to the
            // nose tip so that a small change in head sway is harmless.
            render({{Action::Idle,3.138,2.638,0,0,-1},Scene::Toolbox});
            // Search near the tip, excluding the free-floating blue
            // sparkles that can cross the scanline in the turn.
            auto boundary=[&](int y,int origin,int inward) {
                for(int i=-4;i<30;++i) {
                    int x=origin+inward*i;
                    auto c=px[y*n+x];
                    if(((c>>16)&255)>91)return x;
                }
                return -1;
            };
            int tip=boundary(160,293,1);
            assert(std::abs(tip-293)<=1);
            // Horizontal distance from the tip to the bridge, nose
            // base, lip and chin in the supplied 203 x 170 profile.
            for(auto point:{V{-10,7},V{5,9},V{12,12},V{20,16},V{26,18}}) {
                int dx=boundary(160+int(point.x),tip,1)-tip;
                assert(std::abs(dx-point.y)<2.5f);
            }
            int lip=0;
            for(int y=170;y<=176;++y)for(int x=tip+12;x<=tip+20;++x){
                auto c=px[y*n+x];
                if(!c)continue;
                int cr=(c>>16)&255,cg=(c>>8)&255,cb=c&255;
                assert(cr+24>cb);
                if(cr-cg>=36 && cr>cb+4)++lip;
            }
            assert(lip>1);
            // In the opposite view at 131.5 s the head is slightly
            // raised. Measure the other silhouette in its own pose.
            render({{Action::Idle,1.88,1.38,0,0,-1},Scene::Toolbox});
            int right=boundary(159,386,-1);
            assert(std::abs(right-386)<=1);
            for(auto point:{V{-10,5},V{4,9},V{10,12},V{15,16},V{21,19}}) {
                int dx=right-boundary(159+int(point.x),right,-1);
                assert(std::abs(dx-point.y)<2.5f);
            }
        }
        auto checkArms=[&](Frame f) {
            render(f);
            if(n!=672)return;
            float t=f.scene==Scene::WilisBloom?float(f.pose.age):-1;
            Rig r=tide::pose(f,solve(f),t);
            P pivot{95,208,0};
            P belt=pivot+P{(r.belt.x-399)/modelScale,(r.belt.y-453)/modelScale,0};
            for(int i=0;i<2;++i) {
                auto arm=Model::armPose(r,i);
                tide::arms(r,i,t,float(f.pose.time),belt,arm.shoulder,arm.elbow,arm.wrist,arm.fingers);
                // Sample the interior along both bones through the bend.
                for(P end:{arm.shoulder,arm.wrist})for(int j=0;j<=24;++j) {
                    P p=arm.elbow+(end-arm.elbow)*(j/24.f);
                    P v=Rotation(r.yaw).yaw(p-pivot);
                    int x=int((484+v.x*modelScale)*n/canvas);
                    int y=int((453+v.y*modelScale)*n/canvas);
                    assert(x>=0 && x<n && y>=0 && y<n && px[y*n+x]);
                }
            }
        };
        for(double age:{1.65,2.03,3.17,3.97,5.64,6.13,7.96,9.97})
            checkArms({{Action::Idle,age+1,age},Scene::WilisBloom});
        if(n==672)for(double age:{.72,.85,.95,1.08,1.17,1.29})
            checkArms({{Action::Idle,age+1,age},Scene::Run});
        Frame tail{{Action::Idle,12,duration(Scene::WilisBloom)},Scene::WilisBloom};
        render(tail);auto last=px;
        tail.scene=Scene::Idle;render(tail);assert(px==last);
        artist.costume(Costume::Nymph);render({{},Scene::Still});assert(px!=portrait);
        artist.costume(Costume::Wilis);render({{},Scene::Still});assert(px==portrait);
    }
    constexpr int n=168;
    std::vector<unsigned> px(n*n);
    Bitmap im(n,n,n*4,PixelFormat32bppPARGB,reinterpret_cast<BYTE*>(px.data()));
    Graphics g(&im);g.ScaleTransform(float(n)/canvas,float(n)/canvas);
    Garden dance(316);dance.pet.roam=false;dance.pet.x=-590;dance.pet.y=370;
    dance.play(Scene::WilisBloom);
    std::vector<double> ms;
    while(dance.scene==Scene::WilisBloom) {
        auto start=std::chrono::steady_clock::now();
        artist.draw(g,dance.frame(),px.data());
        ms.push_back(std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count());
        for(int x=0;x<n;++x)assert(!(px[x]|px[n*(n-1)+x]|px[x*n]|px[x*n+n-1]));
        assert(ms.size()<=625);
        dance.tick(1./60,area,n,0,0);
    }
    assert(ms.size()>=624 && dance.scene==Scene::Idle && dance.pet.x==-590 && dance.pet.y==370);
    dance.play(Scene::WilisBloom);dance.tick(.1,area,n,0,0);
    dance.play(Scene::WilisBloom);assert(dance.frame().pose.age==0);
    dance.play(Scene::Carry);assert(dance.pet.pose.action==Action::Carry);
    Garden random(28);random.blueFlowers=true;random.pet.roam=true;
    random.pet.x=-600;random.pet.y=400;
    int prev=-10,blooms=0;
    for(int i=0;i<512;++i) {
        random.play(Scene::Idle);
        for(int step=0;step<96 && random.scene==Scene::Idle;++step)random.tick(.2,area,n,0,0);
        assert(random.scene!=Scene::Dance && random.scene!=Scene::Idle);
        if(random.scene==Scene::WilisBloom){assert(i-prev>3);prev=i;++blooms;}
    }
    assert(blooms>0);
    std::sort(ms.begin(),ms.end());
    std::printf("PASS: Wilis eyes, lilies, hair, bag, 11 sizes, random play and %zu dance frames at 168 px. Median %.3f ms p95 %.3f ms\n",
                ms.size(),ms[ms.size()/2],ms[ms.size()*95/100]);
    std::fflush(stdout);
}

void nymphPerformance(Painter& artist) {
    artist.pixelStyle(true);
    artist.costume(Costume::Nymph);
    Garden role(219,3);
    role.nymph=true;role.pet.roam=false;
    role.pet.x=-840;role.pet.y=301;
    std::vector<double> ms;
    for(int n:{168,189,252,504}){
        std::vector<unsigned> px(n*n);
        Bitmap image(n,n,n*4,PixelFormat32bppPARGB,reinterpret_cast<BYTE*>(px.data()));
        Graphics g(&image);g.ScaleTransform(float(n)/canvas,float(n)/canvas);
        auto render=[&](Frame f){
            auto start=std::chrono::steady_clock::now();
            artist.draw(g,f,px.data());
            if(n==168 && nymphScene(f.scene))ms.push_back(std::chrono::duration<double,std::milli>(
                std::chrono::steady_clock::now()-start).count());
            int opaque=0,soft=0;
            for(unsigned c:px){
                unsigned a=c>>24;
                assert(((c>>16)&255)<=a && ((c>>8)&255)<=a && (c&255)<=a);
                opaque+=a>=224;soft+=a>4 && a<165;
            }
            assert(opaque>n*n/29);
            for(int x=0;x<n;++x)
                assert(!((px[x]|px[n*(n-1)+x]|px[x*n]|px[x*n+n-1])&0x80000000));
            return soft;
        };
        for(Scene track:{Scene::NymphEntry,Scene::NymphSwing,Scene::NymphWard}) {
            assert(costumeScene(track));
            const double end=duration(track);
            role.play(track);
            int j=0;
            while(role.scene==track){
                if(j%(n==168?5:47)==0)render(role.frame());
                role.tick(1./60,area,n,0,0);
                assert(++j<=end*60+2);
            }
            assert(role.scene==Scene::Idle && role.pet.x==-840 && role.pet.y==301);
            Frame tail{{Action::Idle,end+.5,end},track};
            render(tail);auto last=px;
            tail.scene=Scene::Idle;render(tail);
            assert(px==last);
        }
        int haze=render({{Action::Idle,3.2,2.7},Scene::NymphWard});
        assert(haze>n*n/20);
        Frame walk{{Action::Idle,2.4,1.9},Scene::NymphEntry};
        render(walk);auto back=px;
        render({{Action::Idle,7.5,7},Scene::NymphSwing});
        render(walk);assert(px==back);
        if(n!=168)continue;
        // Previewing a frame before the first desktop paint must not
        // start a transition from an uninitialised live skeleton.
        walk.live=true;render(walk);assert(px==back);
        // At 7.1 s both fairies are on screen left and the wreath is on
        // the other side. A clockwise turn must cross the rear at 12.24.
        auto sample=[](Scene scene,float t){
            NymphMotion s;Rig r;
            summer::pose({{Action::Idle,t+.5,t},scene},r,s);
            return std::make_pair(r,s);
        };
        auto [rear,s]=sample(Scene::NymphEntry,1.90f);
        assert(rear.yaw>127 && rear.yaw<148 && rear.look<-34 && rear.caseScale==1);
        auto [high,seat]=sample(Scene::NymphSwing,5.06f);
        assert(seat.seat==1 && seat.kick>.9f && high.caseScale==0);
        float reach[2]{};
        for(int i=0;i<2;++i){
            P hip{80+30.f*i,231,-3},knee{},cuff{};
            float toes=0,heading=0;
            summer::leg(seat,high,i,hip,knee,cuff,toes,heading);
            assert(std::abs((cuff-knee).length()-80.f)<.2f);
            P ankle=cuff+(cuff-knee).normal()*41;
            P tip=ankle+Rotation(-toes).pitch(Rotation(heading).yaw({0,18,30}));
            assert(tip.y>ankle.y && tip.z>ankle.z);
            reach[i]=tip.y;
        }
        assert(reach[1]-reach[0]>30);
        // At equal leg extension the free hem is still trailing the
        // direction of travel. The waist must stay sewn to the bodice.
        auto rising=sample(Scene::NymphSwing,.94f).second;
        auto returning=sample(Scene::NymphSwing,1.42f).second;
        assert(std::abs(rising.kick-returning.kick)<.001f);
        assert(rising.trailing<0 && returning.trailing>0);
        summer::SwingDrape before(rising,1),after(returning,1);
        assert((before.point(2,-.97f,1)-after.point(2,-.97f,1)).length()>3);
        P lastHem{};
        for(int j=120;j<1908;++j) {
            float age=j/120.f;
            auto [rig,pose]=sample(Scene::NymphSwing,age);
            summer::SwingDrape skirt(pose,age);
            for(int layer=0;layer<3;++layer)
                assert((skirt.point(layer,0,0)-P{95,200,20.36f}).length()<.001f);
            auto hem=skirt.point(2,-1.07f,1);
            if(j>120)assert((hem-lastHem).length()<6);
            lastHem=hem;
            P knees[2]{},ankles[2]{};
            for(int i=0;i<2;++i){
                P hip{80+30.f*i,231,-3},cuff{};
                float pitch=0,yaw=0;
                summer::leg(pose,rig,i,hip,knees[i],cuff,pitch,yaw);
                ankles[i]=cuff+(cuff-knees[i]).normal()*41;
                assert(std::abs((hip-knees[i]).length()-96)<.1f);
                assert(std::abs((ankles[i]-knees[i]).length()-121)<.2f);
                assert(skirt.point(1,0,1).z>knees[i].z+12);
            }
            assert(knees[1].x-knees[0].x>24 && ankles[1].x-ankles[0].x>18);
        }
        auto [held,catching]=sample(Scene::NymphSwing,9.8f);
        assert(held.caseScale==0 && catching.grasp==1 && catching.hoop==1);
        // Check the unwrapped turn and both wrists, including stops, at
        // sub-frame intervals. Rendered pixels would quantize these checks.
        for(Scene track:{Scene::NymphEntry,Scene::NymphSwing,Scene::NymphWard}){
            P hand[2]{},previousStep[2]{};
            float lastYaw=0;
            for(int j=0;j<duration(track)*1000;++j){
                auto [rig,pose]=sample(track,j*.001f);
                if(j)assert(std::abs(std::remainder(rig.yaw-lastYaw,360.f))<1.45f);
                lastYaw=rig.yaw;
                for(int i=0;i<2;++i){
                    P root{},elbow{},wrist{},fingers{};
                    summer::arm(pose,rig,i,{95,208,0},root,elbow,wrist,fingers);
                    P diff=wrist-hand[i];
                    if(j>1)assert(diff.length()<1.1f && (diff-previousStep[i]).length()<.07f);
                    if(pose.weight==1){
                        assert(std::abs((elbow-root).length()-56)<.01f);
                        assert(std::abs((wrist-elbow).length()-54)<.01f);
                    }
                    previousStep[i]=diff;hand[i]=wrist;
                }
            }
        }
        for(auto scene:{Scene::NymphEntry,Scene::NymphSwing,Scene::NymphWard}){
            role.play(scene);role.pet.pose.age=2.25;
            auto live=[&](){auto f=role.frame();f.live=true;render(f);};
            live();role.play(Scene::Carry);live();
            assert(role.scene==Scene::Carry);
            role.play(Scene::Idle);
            for(int i=0;i<6;++i){role.tick(.1,area,n,0,0);live();}
            auto exitPose=px;render(role.frame());assert(px==exitPose);
        }
    }
    Garden random(67);random.nymph=true;random.pet.roam=true;
    int previous[2]{-10,-10};
    for(int i=0;i<1536;++i){
        random.play(Scene::Idle);
        for(int j=0;j<96 && random.scene==Scene::Idle;++j)random.tick(.2,area,168,0,0);
        assert(!costumeScene(random.scene) || nymphGesture(random.scene));
        if(nymphGesture(random.scene)){
            int& last=previous[random.scene==Scene::NymphSwing];
            assert(i-last>3);last=i;
        }
    }
    assert(previous[0]>0 && previous[1]>0);
    std::sort(ms.begin(),ms.end());
    std::printf("PASS: Nymph 3 tracks, replay, transitions, IK, 4 sizes, idle exclusions. 168 px median %.3f p95 %.3f ms\n",
                ms[ms.size()/2],ms[ms.size()*95/100]);
}

void tulipChecks(Painter& artist){
    static_assert(costumeScene(Scene::TulipEntry));
    artist.pixelStyle(true);
    artist.costume(Costume::Tulip);
    constexpr int n=168;
    std::vector<unsigned> pixels(n*n);
    Bitmap image(n,n,n*4,PixelFormat32bppPARGB,reinterpret_cast<BYTE*>(pixels.data()));
    Graphics g(&image);
    g.ScaleTransform(float(n)/canvas,float(n)/canvas);
    auto render=[&](Frame f){
        artist.draw(g,f,pixels.data());
        int count=0,highest=n;
        for(int i=0;i<n*n;++i){
            unsigned c=pixels[i],a=c>>24;
            assert((c&255)<=a && (c>>8&255)<=a && (c>>16&255)<=a);
            if(a>127){highest=std::min(highest,i/n);++count;}
        }
        for(int i=0;i<n;++i)
            assert(!((pixels[i]|pixels[n*i]|pixels[n*(n-1)+i]|pixels[n*i+n-1])&0x80000000));
        assert(count>800);
        return highest;
    };
    const auto top=render({{},Scene::Still});
    const auto portrait=pixels;
    artist.costume(Costume::Chuqing);
    artist.draw(g,{{},Scene::Still},pixels.data());
    assert(pixels!=portrait);
    artist.costume(Costume::Tulip);
    render({{},Scene::Still});assert(pixels==portrait);
    // Pale wing on the viewer's right, over a white desktop at 200% and
    // 144 DPI. Count visible pixels past the cuff through a full beat.
    {
        constexpr int edge=504;
        std::vector<unsigned> buf(edge*edge);
        Bitmap window(edge,edge,edge*4,PixelFormat32bppPARGB,reinterpret_cast<BYTE*>(buf.data()));
        Graphics view(&window);
        view.ScaleTransform(float(edge)/canvas,float(edge)/canvas);
        for(int beat=0;beat<12;++beat){
            double t=beat/27.;
            artist.draw(view,{{Action::Idle,t+.5,t,0,0,1},Scene::Idle},buf.data());
            int visible=0,rim=0;
            for(int y=195;y<236;++y)for(int x=286;x<321;++x){
                unsigned c=buf[y*edge+x];
                int contrast=int(c>>24)-int(c>>16&255);
                visible+=contrast>=12;
                rim+=contrast>=45;
            }
            assert(visible>60 && rim>18);
        }
    }
    Garden a(885);
    a.pet.roam=false;a.pet.x=-480;a.pet.y=460;
    const auto scene=Scene::TulipEntry;
    auto pose=[&](int frame){
        a.play(scene);a.pet.pose.age=(frame-30)/30.;
        return render(a.frame());
    };
    // The original eye squeeze lasts two source frames. The kneel and
    // the closer view must both be distinguishable at desktop scale.
    assert(pose(163)>top+25);
    assert(pose(367)<top);
    auto open=pixels;pose(371);assert(open!=pixels);
    for(double age:{.8,4.43,8.3,13.21}){
        a.play(scene);a.pet.pose.age=age;
        auto live=[&]{auto f=a.frame();f.live=true;render(f);};
        live();a.play(Scene::Carry);live();
        assert(a.pet.pose.action==Action::Carry);
        a.play(scene);live();assert(a.pet.pose.age==0);
        a.tick(.1,area,n,0,0);live();a.play(scene);live();
    }
    int frame=0;
    while(a.scene==scene){
        if(frame%4==0)render(a.frame());
        a.tick(1./60,area,n,0,0);
        assert(++frame<904);
    }
    assert(frame>=900 && a.scene==Scene::Idle && a.pet.x==-480 && a.pet.y==460);
    render(a.frame());
    a.pet.roam=true;
    for(int i=0;i<200;++i){
        a.play(Scene::Idle);a.pet.pose.age=100;
        a.tick(1./60,area,n,0,0);assert(a.scene!=scene);
    }
    // The near-side shot at 34.47 s shows a short convex nose and
    // a visible neck between the low bun and the shoulder. Check both
    // profiles in canvas coordinates before the exterior stroke is added.
    {
        constexpr int size=900;
        Model m;
        Bitmap ref(L"resources/garden/emma.png");m.init(ref);
        std::vector<unsigned> plain(Model::tulipWidth*Model::tulipHeight,0xffe5cf);
        m.detailMap=plain.data();
        PixelArt style;style.skin=Costume::Tulip;
        // Long reference, 30 fps. The hand waits at the cheek, closes
        // on the stationary stem and sweeps across before coming up.
        auto pickingHand=[&](int sourceFrame){
            double time=(sourceFrame-30)/30.;
            Frame f{{Action::Idle,time,time,0,0,1},Scene::TulipEntry};
            style.begin(n);
            m.draw(g,solve(f),f,float(style.resolution()),style.source.data(),{},&style);
            return m.grip[0];
        };
        auto cheek=pickingHand(132),stem=pickingHand(150);
        assert(cheek.y<735 && stem.y>845 && stem.x<310);
        for(int j=151;j<=153;++j)assert((pickingHand(j)-stem).length()<1);
        auto lap=pickingHand(165),sweep=pickingHand(191),lift=pickingHand(200);
        assert(lap.x>stem.x+80 && sweep.x>lap.x+75 && sweep.y>845);
        assert(lift.y<sweep.y-100 && lift.x<m.grip[1].x-20);
        assert(pickingHand(210).y<465);
        Frame still{{},Scene::Still};
        for(int d:{-1,1}){
            Rig r=solve(still);
            r.yaw+=d<0?-90.f:78.f;
            style.begin(size);
            m.draw(g,r,still,float(size),style.source.data(),{},&style);
            auto boundary=[&](int y) {
                for(int dx=92;dx>43;--dx){
                    auto p=style.samples[y*size+445+dx*d];
                    if(p==PixelArt::Face || p==PixelArt::Jaw)return dx;
                }
                return -1;
            };
            int tip=boundary(260),bridge=boundary(252),lip=boundary(273);
            assert(tip>=62 && tip<=75 && bridge>0 && lip>0);
            assert(tip>bridge+2 && tip>lip+3);
            for(int y=298;y<=309;++y){
                int neck=0;
                for(int x=400;x<490;++x)neck+=style.samples[y*size+x]==PixelArt::Neck;
                assert(neck>=18 && neck<=35);
            }
        }
    }
    std::puts("PASS: Tulip portrait, both profiles, neck, wing contrast, kneel, spin, offering, replay, drag, idle and switch");
}

void chuqingChecks(Painter& artist) {
    artist.costume(Costume::Chuqing);
    // Register the 33.40 s hat pose in full canvas coordinates. The
    // 44.02 s shadow is short and returns below the tip, never a stripe
    // up to the brow. Sample patches instead of a single texel.
    {
        constexpr int side=1200;
        std::vector<unsigned> pixels(side*side);
        Bitmap view(side,side,side*4,PixelFormat32bppPARGB,reinterpret_cast<BYTE*>(pixels.data()));
        Graphics portrait(&view);
        portrait.ScaleTransform(float(side)/canvas,float(side)/canvas);
        artist.draw(portrait,{{Action::Idle,1.55,1.05,0,0,1},Scene::ChuqingChase},pixels.data());
        auto value=[&](int x,int y){
            int sum=0;
            for(int b=y-1;b<=y+1;++b)for(int a=x-1;a<=x+1;++a){
                unsigned c=pixels[b*side+a];
                assert((c>>24)==255);
                sum+=((c>>16)&255)+2*((c>>8)&255)+(c&255);
            }
            return sum/36;
        };
        int bridge=value(555,266),shade=value(555,281),tip=value(563,281),base=value(563,286);
        assert(bridge>shade+35 && tip>shade+40 && tip>base+35 && value(563,295)>base+28);
        // The standing qipao slopes from the pearls to the upper arm
        // (55.95 s). An independent round sleeve cap reverses this slope.
        artist.draw(portrait,{{Action::Idle,.5,0,0,0,1},Scene::Still},pixels.data());
        auto shoulder=[&](int x){
            int y=350;
            while(y<410 && !pixels[y*side+x])++y;
            assert(y<395);
            for(int row=y+1;row<=410;++row)assert(pixels[row*side+x]);
            return y;
        };
        for(int d:{-1,1}){
            int inner=shoulder(593+d*51);
            int mid=shoulder(593+d*63),outer=shoulder(593+d*75);
            assert(inner+1<mid && mid+3<outer && outer-inner<24);
        }
        // The 34.80 s silhouette recedes below the lip. A warm shadow
        // follows the chin and opens out again towards the collar.
        artist.draw(portrait,{{Action::Idle,2.95,2.45,0,0,1},Scene::ChuqingChase},pixels.data());
        auto jawEdge=[&](int y){
            int x=680;
            while(x>630 && !pixels[y*side+x])--x;
            return x;
        };
        int lip=jawEdge(286),chin=jawEdge(301);
        assert(chin+3<lip && chin+12>lip && jawEdge(311)<chin);
        int cheek=value(631,292),under=value(631,311);
        assert(cheek-under>26 && cheek-under<57 && value(626,324)>under+27);
        // The raised sleeve must leave the green binding visible from
        // the lower clasp to the armhole. Allow small gaps for the leaves.
        int visibleRows=0;
        for(int y=406;y<=428;++y){
            int green=0;
            for(int x=545;x<=569;++x){
                unsigned c=pixels[y*side+x];
                int g=(c>>8)&255;
                if(g>int((c>>16)&255)+12 && g>int(c&255)+7)++green;
            }
            if(green>=3)++visibleRows;
        }
        assert(visibleRows>=20);
        // At 35.25 s the lip and chin turn together. Keep the slight
        // setback below the lip, then round the underside into the neck.
        artist.draw(portrait,{{Action::Idle,3.40,2.90,0,0,1},Scene::ChuqingChase},pixels.data());
        int retreat=jawEdge(286)-jawEdge(301);
        assert(retreat>=4 && retreat<=8 && jawEdge(311)<jawEdge(301));
        // The painted figure is pale ochre above the balustrade at
        // 8.13 s in the film. Sample the face and hat, above the gold
        // stonework which reaches the centre by 8.46 s.
        auto pigment=[&](double age){
            artist.draw(portrait,{{Action::Idle,age+.5,age,0,0,1},Scene::ChuqingEntry},pixels.data());
            int ochre=0,ink=0;
            for(int y=526;y<628;y+=3)for(int x=640;x<751;x+=3) {
                unsigned c=pixels[y*side+x];
                assert(c>>24);
                int red=(c>>16)&255,blue=c&255;
                ochre+=red-blue>85;
                ink+=red<157;
            }
            assert(ink<110);
            return ochre;
        };
        int figure=pigment(5.13),rail=pigment(5.46);
        assert(figure>500 && rail<100);
    }
    constexpr int n=168;
    std::vector<unsigned> px(n*n);
    Bitmap image(n,n,n*4,PixelFormat32bppPARGB,reinterpret_cast<BYTE*>(px.data()));
    Graphics g(&image);
    g.ScaleTransform(float(n)/canvas,float(n)/canvas);
    auto render=[&](Frame f){
        artist.draw(g,f,px.data());
        int opaque=0;
        for(int i=0;i<n*n;++i){
            assert(!px[i] || (px[i]>>24)==255);
            opaque+=px[i]!=0;
        }
        for(int x=0;x<n;++x)assert(!(px[x]|px[n*(n-1)+x]|px[x*n]|px[x*n+n-1]));
        return opaque;
    };
    assert(render({{},Scene::Still})>1850);
    auto portrait=px;
    artist.costume(Costume::Wilis);render({{},Scene::Still});assert(px!=portrait);
    artist.costume(Costume::Chuqing);render({{},Scene::Still});assert(px==portrait);
    Garden role(648);role.chuqing=true;role.pet.roam=false;
    role.pet.x=-518;role.pet.y=474;
    float peak=0,accel=0;
    for(Scene s:{Scene::ChuqingEntry,Scene::ChuqingBreeze,Scene::ChuqingChase}){
        role.play(s);role.tick(.13,area,n,0,0);role.play(s);
        assert(role.frame().pose.age==0);
        role.play(Scene::Carry);assert(role.pet.pose.action==Action::Carry);
        role.play(s);
        int count=0;
        while(role.scene==s){
            if(count%4==0)assert(render(role.frame())>16);
            role.tick(1./30,area,n,0,0);
            ++count;
            assert(count<=duration(s)*30+2);
        }
        assert(role.scene==Scene::Idle && count>=int(duration(s)*30));
        assert(role.pet.x==-518 && role.pet.y==474);
        P last[7]{},speed[7]{};
        for(int j=0;j<=int(duration(s)*1000);++j){
            float a=j*.001f;
            float t=s==Scene::ChuqingEntry?a:-1.f,b=s==Scene::ChuqingBreeze?a:-1.f,c=s==Scene::ChuqingChase?a:-1.f;
            Frame f{{Action::Idle,a,a},s};
            auto r=drizzle::pose(f,solve(f),t,b,c);
            P p[7]{};
            for(int i=0;i<2;++i){
                P shoulder{};
                drizzle::arms(r,i,t,b,c,a,shoulder,p[3*i],p[3*i+1],p[3*i+2]);
                assert(std::abs((p[3*i]-shoulder).length()-58)<.03f);
                assert(std::abs((p[3*i+1]-p[3*i]).length()-56)<.03f);
            }
            auto hat=drizzle::hat(r,c);
            if(t>=8.8f && t<16.17f) {
                // Same contact point as the rendered palm. Check the
                // shaft segment and the sloping paper separately.
                auto grip=drizzle::lerp(p[1],p[2],.745f);
                auto canopy=drizzle::parasol(r,grip,t);
                auto clear=[&](P center,float radius) {
                    P v=center-grip;
                    float z=v.dot(canopy.axis),length=canopy.length*canopy.scale;
                    float projection=std::clamp(z,-19*canopy.scale,length);
                    assert((v-canopy.axis*projection).length()>radius+2.1f);
                    float radial=(v-canopy.axis*z).length(),axial=length-z;
                    float u=std::clamp((radial*canopy.radius+axial*canopy.drop)/(157*157),0.f,canopy.scale);
                    float x=radial-u*canopy.radius,y=axial-u*canopy.drop;
                    assert(x*x+y*y>(radius+4)*(radius+4));
                };
                clear(drizzle::head(r,{0,-44,1}),44);
                clear(hat.center-hat.y*21,43);
                for(const auto& bloom:drizzle::hatFlowers)
                    clear(hat.at(bloom.p),1.1f*bloom.radius);
                clear(drizzle::waist(r)+P{0,-61,0},29);
                clear(drizzle::waist(r)+P{0,-29,0},28);
                for(int sector=0;sector<48;++sector){
                    float angle=sector*.130899694f,x=std::sin(angle),z=std::cos(angle);
                    for(float radius:{41.f,50.f,59.f,68.f,72.25f}) {
                        float lift=drizzle::brimLift(radius,x,z);
                        clear(hat.at({radius*x,6+lift,radius*z}),10);
                    }
                }
            }
            p[6]=hat.at({60,0,0});
            assert(std::abs(hat.z.length()-1)<.001f && std::abs(hat.x.dot(hat.z))<.001f);
            for(int i=0;i<7;++i) {
                P next=Rotation(r.yaw).yaw(p[i]-P{95,208,0});
                P delta=next-last[i];
                if(j>0)peak=std::max(peak,delta.length());
                if(j>1)accel=std::max(accel,(delta-speed[i]).length());
                last[i]=next;speed[i]=delta;
            }
        }
    }
    assert(peak<1 && accel<.11f);
    Garden random(28);random.chuqing=true;random.pet.roam=true;
    random.pet.x=-600;random.pet.y=400;
    int prev[]{-10,-10};
    for(int i=0;i<768;++i) {
        random.play(Scene::Idle);
        for(int k=0;k<96 && random.scene==Scene::Idle;++k)random.tick(.2,area,n,0,0);
        assert(random.scene!=Scene::ChuqingEntry);
        if(chuqingGesture(random.scene)) {
            int& at=prev[random.scene==Scene::ChuqingChase];
            assert(i-at>3);
            at=i;
        }
    }
    assert(prev[0]>=0 && prev[1]>=0);
    std::printf("PASS: Chuqing, 3 tracks, replay, drag, automatic choices, 1 ms step %.4f, second difference %.4f\n",peak,accel);
    std::fflush(stdout);
}

void leoChecks(Painter& artist) {
    artist.pixelStyle(true);
    artist.costume(Costume::Leo);
    std::vector<double> render;
    int clipped=0;
    for(int n:{158,210,315}){
        std::vector<unsigned> px(n*n),initial;
        Bitmap surface(n,n,4*n,PixelFormat32bppPARGB,reinterpret_cast<BYTE*>(px.data()));
        Graphics g(&surface);
        g.ScaleTransform(float(n)/canvas,float(n)/canvas);
        auto sample=[&](Scene scene,double age,int sign){
            Frame f{};f.live=true;f.scene=scene;f.pose.time=f.pose.age=age;
            f.pose.facing=sign;f.pose.lean=sign;
            auto start=std::chrono::steady_clock::now();
            artist.draw(g,f,px.data());
            render.push_back(std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count());
            for(int i=0;i<n;++i)if(px[i] || px[(n-1)*n+i] || px[i*n] || px[i*n+n-1]){
                if(clipped++<6)std::printf("Leo clipped %dpx scene %d at %.2f facing %d, edge %d\n",n,int(scene),age,sign,i);
                break;
            }
        };
        int movement=0,highest=n,lowest=0;
        for(int frame=0;frame<80;++frame){
            sample(Scene::Idle,frame/20.,1);
            if(!frame)initial=px;
            int top=n,left=n,right=0,foot=0,teeth=0,changes=0;
            for(int i=0;i<n*n;++i){
                unsigned c=px[i];
                if(!c)continue;
                assert((c>>24)==255);
                int x=i%n,y=i/n;
                if(y<n/5 && c!=initial[i])++changes;
                if(x<n*2/5 && y>n*3/4 && (c>>16&255)>180 && (c&255)>140)++teeth;
                top=std::min(top,y);foot=std::max(foot,y);
                if(y>n/4 && y<n/2){left=std::min(left,x);right=std::max(right,x);}
            }
            // Broad shoulders, shark mouth and a narrow, steady stance.
            assert(right-left>n*.43 && right-left<n*.62 && teeth>3);
            assert(foot>n*.945 && top<n*.085 && top>n*.015);
            // Exclude the swinging shark to the left of the work shoes.
            for(int y=n*9/10;y<n;++y) {
                int from=y*n+n*35/100;
                assert(std::equal(px.begin()+from,px.begin()+(y+1)*n,initial.begin()+from));
            }
            movement=std::max(changes,movement);
            highest=std::min(top,highest);lowest=std::max(top,lowest);
        }
        assert(movement>n/2 && highest<lowest && lowest-highest<n*.035);
        for(int sign:{-1,1}){
            for(int j=0;j<=96;++j)sample(Scene::Walk,j*duration(Scene::Walk)/96,sign);
            for(Scene s:{Scene::Nod,Scene::Carry,Scene::Toss,Scene::Slide,Scene::Land})
                for(int j=0;j<10;++j)sample(s,j*.17,sign);
        }
    }
    std::sort(render.begin(),render.end());
    std::printf("Leo %zu frames, %d clipped, rendering ms median %.3f p95 %.3f\n",render.size(),clipped,
        render[render.size()/2],render[render.size()*95/100]);
    std::fflush(stdout);
    assert(!clipped);
    artist.costume(Costume::Classic);
}

void frames(Painter& artist,bool pixel=false,bool checkNeck=false,bool sparkles=false) {
    constexpr int size=300;
    std::vector<unsigned> pixels(size*size);
    Bitmap image(size,size,size*4,PixelFormat32bppPARGB,reinterpret_cast<BYTE*>(pixels.data()));
    int clipped=0,total=0;
    std::vector<double> render;
    for(int id=0;id<=int(Scene::Land);++id) {
        Scene scene=Scene(id);
        int before=clipped;
        for(int i=0;i<90;++i) {
            double age=(i/89.)*(duration(scene)>0?duration(scene):4.);
            Frame f{{scene==Scene::Jump?Action::Jump:Action::Idle,age+1.7,age,
                i%2?-1.:1.,i%2?1.:-1.,i%2?1:-1,i%2?-1.:1.},scene};
            auto r=solve(f);
            for(int side=0;side<2;++side){
                auto& arm=r.arm[side];
                assert((arm.wrist-arm.elbow).length()<115 && (arm.fingers-arm.wrist).length()<70);
                assert((r.leg[side].ankle-r.leg[side].knee).length()<215);
            }
            auto start=std::chrono::steady_clock::now();
            {
                Graphics g(&image);
                g.ScaleTransform(float(size)/canvas,float(size)/canvas);
                artist.draw(g,f,pixels.data());
            }
            render.push_back(std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count());
            const auto* px=pixels.data();
            if(checkNeck)neckContinuity(px,size,r);
            if(pixel) {
                int visible=0;
                for(unsigned p:pixels) {
                    assert(!p || (p>>24)==255);
                    if(p)++visible;
                }
                assert(visible>900);
            }
            if(scene==Scene::Still||scene==Scene::Toolbox||scene==Scene::Run||scene==Scene::Walk||
               scene==Scene::Jump||scene==Scene::Dance||scene==Scene::Kiss)boots(px,sparkles);
            for(int j=0;j<size;++j) {
                auto edge=px[j]|px[size*(size-1)+j]|px[j*size]|px[j*size+size-1];
                if((edge>>24)>8){++clipped;break;}
            }
            ++total;
        }
        if(clipped>before)std::printf("Clipping scene %d: %d frames\n",id,clipped-before);
    }
    std::sort(render.begin(),render.end());
    std::printf("%s %d frames, %d clipped, rendering ms median %.3f p95 %.3f\n",pixel?"Pixel":"3D",total,clipped,
        render[render.size()/2],render[render.size()*95/100]);
    std::fflush(stdout);
    assert(clipped==0);
    assert(!artist.load(L"resources/garden/nonexistent.png")&&!artist.custom());
    assert(artist.load(L"resources/garden/emma.png")&&artist.custom());
    artist.reset();assert(!artist.custom());
}
}
int main(int argc,char** argv) {
    _set_abort_behavior(0,_WRITE_ABORT_MSG|_CALL_REPORTFAULT);
    _set_error_mode(_OUT_TO_STDERR);
    behavior();
    randomActivity();
    gaitChecks();
    familyApproach();
    runningJoints();
    GdiplusStartupInput input;
    ULONG_PTR token;
    assert(GdiplusStartup(&token,&input,nullptr)==Ok);
    {
        seatedVolume();
        deskContact();
        Painter artist(L"resources/garden/emma.png");
        assert(artist.ready());
        if(argc==2 && std::strcmp(argv[1],"classic")==0){
            pixelChecks(artist);
            classicHugProfile(artist);
        }else if(argc==2 && std::strcmp(argv[1],"leo")==0){
            leoChecks(artist);
        }else if(argc==2 && std::strcmp(argv[1],"kitty")==0){
            kittyChecks(artist);
        }else if(argc==2 && std::strcmp(argv[1],"nymph")==0){
            nymphPerformance(artist);
        }else if(argc==2 && std::strcmp(argv[1],"tulip")==0){
            tulipChecks(artist);
        }else if(argc!=2 || std::strcmp(argv[1],"rest")!=0){
            costume(artist);
            frames(artist);
            pixelChecks(artist);
            classicHugProfile(artist);
            frames(artist,true,true);
            wardrobeChecks(artist);
            frames(artist,true,true);
            artist.costume(Costume::Idol);
            frames(artist,true,true);
            kittyChecks(artist);
            frames(artist,true,true);
            wilisChecks(artist);
            frames(artist,true,true,true);
            nymphPerformance(artist);
            chuqingChecks(artist);
            tulipChecks(artist);
            leoChecks(artist);
        }
        floatingSleep(artist);
    }
    GdiplusShutdown(token);
}
