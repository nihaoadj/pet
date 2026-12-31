#include "../src/garden/painter.h"
#include "../src/garden/motion.h"
#include "../src/garden/model.h"
#include "../src/garden/kitty_entry.h"
#include "../src/garden/wilis_motion.h"
#include <cassert>
#include <chrono>
#include <cstdio>
#include <vector>

using namespace garden;
using namespace Gdiplus;
namespace {
constexpr Area area{-1920,0,0,1032};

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
    assert(g.rate()==12);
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

void wardrobeChecks(Painter& artist) {
    static_assert(costumeFrom(0)==Costume::Classic && costumeFrom(1)==Costume::Idol &&
                  costumeFrom(2)==Costume::Nymph && costumeFrom(-1)==Costume::Idol &&
                  costumeFrom(3)==Costume::Kitty && costumeFrom(4)==Costume::Wilis && costumeFrom(5)==Costume::Idol);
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
    Rig frontArc=pose(2.54f),cross=pose(3.12f),rearArc=pose(3.53f),back=pose(4.36f);
    assert(facing(frontArc)>25 && frontArc.yaw<13);
    assert(facing(cross)<-42 && cross.yaw>-10);
    assert(facing(rearArc)<-94 && rearArc.yaw<-30 && rearArc.nod*28>15);
    assert(std::abs(facing(back))<10 && back.nod*28<8);
    assert(welcome::hairLag(3.12f)>2 && welcome::hairLag(4.05f)<-1);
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
        }
        if(n>=168) {
            for(int x:{226,259}) {
                assert(count(x-12,84,x+12,116,[](int r,int g,int b){return r<135 && b>r+31 && b>g+20;})>2);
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
        for(double t:{.42,1.23,1.80,2.90,3.51,4.18,4.25,5.02}) {
            render({{Action::Idle,2+t,t},Scene::KittyEntry});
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
            int chin=0, fringe=0;
            for(int y=180;y<=183;++y)for(int x=359;x<=366;++x)
                chin+=int((px[y*n+x]>>24)!=0);
            for(int y=123;y<=131;++y)for(int x=387;x<=391;++x)
                fringe+=int((px[y*n+x]>>24)!=0);
            assert(chin>=24 && fringe>=25);
            assert(!px[187*n+353]);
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
        assert(ms.size()<360);
        role.tick(1./60,area,n,0,0);
    }
    assert(role.scene==Scene::Idle && ms.size()==326 && role.pet.x==-550 && role.pet.y==430);
    role.play(Scene::KittyEntry);
    role.tick(.1,area,n,0,0);
    role.play(Scene::KittyEntry);
    assert(role.frame().pose.age==0);
    role.play(Scene::Carry);
    assert(role.scene==Scene::Carry && role.pet.pose.action==Action::Carry);
    for(auto option:choices)assert(option.scene!=Scene::KittyEntry);
    assert(welcome::path(1.22f).y<welcome::path(.5f).y-75);
    assert(welcome::path(2.28f).z>90 && welcome::path(3.51f).z<-90);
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
int main() {
    _set_abort_behavior(0,_WRITE_ABORT_MSG|_CALL_REPORTFAULT);
    _set_error_mode(_OUT_TO_STDERR);
    behavior();
    randomActivity();
    gaitChecks();
    runningJoints();
    GdiplusStartupInput input;
    ULONG_PTR token;
    assert(GdiplusStartup(&token,&input,nullptr)==Ok);
    {
        Painter artist(L"resources/garden/emma.png");
        assert(artist.ready());
        costume(artist);
        frames(artist);
        pixelChecks(artist);
        frames(artist,true,true);
        wardrobeChecks(artist);
        frames(artist,true,true);
        artist.costume(Costume::Idol);
        frames(artist,true,true);
        kittyChecks(artist);
        frames(artist,true,true);
        wilisChecks(artist);
        frames(artist,true,true,true);
    }
    GdiplusShutdown(token);
}
