#include "../src/drawing.h"
#include "../src/drag.h"
#include <cassert>
#include <cstdio>

static void dragPhysics() {
    constexpr Area bounds{-5000,0,5000,1000};
    constexpr int size = 135;
    // Input speed during the earlier and later halves of an 80 ms flick.
    auto flick = [](double before,double after,int ms=4) {
        DragMotion motion;
        motion.begin(-100,5,0);
        for (int i=ms;i<=80;i+=ms) {
            double x = -100+(before*std::min(i,40)+after*std::max(0,i-40))*.001;
            motion.sample(x,5,i*.001);
        }
        auto v = motion.velocity();
        assert(v.y==0);
        return v.x;
    };
    assert(std::abs(flick(1200,0))<1.e-6);
    assert(flick(1200,-850)<-850);
    assert(flick(200,800)>flick(800,800) && flick(800,800)>flick(1400,800));
    for (int interval : {1,2,4,8,10,16,20}) {
        assert(std::abs(flick(750,750,interval)-750)<1.e-6);
    }
    DragMotion tracker;
    tracker.begin(0,0,1);
    tracker.sample(0,-48,1.04);
    tracker.sample(0,-48,1.04);
    assert(tracker.velocity().y < -1199);
    tracker.sample(0,-48,1.1);
    assert(tracker.velocity().y==0);

    auto distance = [&](double speed,int height=450,double dt=.016) {
        Pet p(42);
        p.y = bounds.bottom-size-height;
        p.release(speed,0,size);
        if (p.pose.action==Action::Land) return 0.;
        double lastDelta = 1.e6;
        for (int i=0;i<500 && p.pose.action!=Action::Land;++i) {
            double oldX=p.x;
            p.tick(dt,bounds,size,0,0);
            auto delta=std::abs(p.x-oldX);
            assert(delta<=lastDelta+.01);
            lastDelta=delta;
            assert(p.y<=bounds.bottom-size && p.y>=bounds.top);
        }
        assert(p.pose.action==Action::Land && p.y==bounds.bottom-size);
        return p.x;
    };
    assert(distance(160)==0);
    assert(distance(flick(1400,0))==0);
    double last = 0;
    for (double speed : {350.,600.,900.,1200.,1600.}) {
        double travel = distance(speed);
        double slide = distance(speed,0);
        assert(travel>last && slide>0 && slide<travel);
        assert(std::abs(travel-distance(speed,450,.05))<10);
        assert(std::abs(travel+distance(-speed))<.01);
        last=travel;
        std::printf("Drag %.0f px/s -> travel %.1f px, floor %.1f px\n",speed,travel,slide);
    }
    assert(distance(flick(200,800))>distance(flick(800,800)));
    assert(distance(flick(1400,800))<distance(flick(800,800)));
    Pet rising(42);
    rising.y=650;
    rising.x=4800;
    rising.release(1500,-1000,size);
    rising.tick(.15,bounds,size,0,0);
    assert(rising.y<650 && rising.x<bounds.right-size && rising.pose.lean<0);
    double afterBounce = rising.x;
    rising.tick(.04,bounds,size,0,0);
    assert(rising.x<afterBounce);
    std::puts("PASS: acceleration, braking, reversal, air drag, sliding, rebound");
}

static void behavior() {
    const Area area{-1920,-120,0,920};
    Pet p(42);
    p.x = 2000;
    p.y = -500;
    p.constrain(area,180);
    assert(p.x==-180 && p.y==-120);
    p.constrain({30,45,40,50},180);
    assert(p.x==30 && p.y==45);
    p.constrain(area,180);
    auto run = [&](int ticks) {
        for (int i=0; i<ticks; ++i) {
            p.tick(.05,area,180,-12,7);
            assert(p.x>=area.left && p.x<=area.right-180);
            assert(p.y>=area.top && p.y<=area.bottom-180);
            assert(p.pose.gazeX>=-1 && p.pose.gazeY<=1);
        }
    };
    run(85);
    assert(p.pose.action==Action::Walk && p.x<-180);
    p.toggleRoam();
    assert(p.pose.action==Action::Idle);
    double fixed = p.x;
    run(900);
    assert(p.x==fixed);
    p.start(Action::Eat);
    run(49);
    assert(p.pose.action==Action::Joy);
    run(32);
    assert(p.pose.action==Action::Idle);
    p.start(Action::Sleep);
    run(1000);
    assert(p.pose.action==Action::Sleep && p.targetFps()==10);
    p.start(Action::Carry);
    p.release(21,108,180);
    assert(p.pose.action==Action::Land);
    p.release(2000,-2000,180);
    assert(p.pose.action==Action::Toss && p.targetFps()>=120);
    run(90);
    assert(p.pose.action==Action::Idle && p.y==740);
    p.x=-1100;
    p.perform(Action::Roll,area,180);
    double initialX = p.x;
    run(34);
    assert(std::abs(std::abs(p.x-initialX)-180*2.02)<.01 && p.pose.action==Action::Idle);
    p.start(Action::Jump);
    run(13);
    assert(p.pose.jumpHeight()>.99);
    run(20);
    assert(p.pose.action==Action::Idle && p.pose.jumpHeight()==0);
    p.toggleRoam();
    for (auto action : {Action::Dance,Action::Curious,Action::Run,Action::Wave,
                        Action::Roll,Action::Sit,Action::Jump,Action::Walk}) {
        for (int i=0;i<360 && p.pose.action!=action;++i) run(1);
        assert(p.pose.action==action);
    }
    run(2400);
    p.start(Action::Joy);
    p.tick(999,area,180,0,0);
    assert(p.pose.age<=.2);
    std::puts("PASS: movement, monitors, gaze, feeding, sleep, toss, resume");
}

static void billiards() {
    using namespace pool;
    Area area{-1600,-100,0,800};
    Table table;
    table.rack(area,135,{-800,732.5});
    table.grip={-800,732.5};
    table.aim({0,65});
    assert(table.power==1 && table.direction.y==-1);
    table.aim({65,0});
    assert(table.power<.4 && table.direction.x==-1);
    table.rack(area,135,{-800,350});
    // Equal pointer increments give progressively greater speed increments.
    double last=0, increment=0;
    for (int i=1;i<=100;++i) {
        table.aim({-5.-1.8*i,0});
        double speed=table.launchSpeed();
        assert(speed-last>increment);
        assert(table.strokeTime()>=.1 && table.strokeTime()<.15);
        increment=speed-last;
        last=speed;
    }
    assert(last>2.6*table.span && last<2.8*table.span);
    table.aim({-50,0});
    assert(table.launchSpeed()<.18*last);
    table.aim({-3,0});
    table.release(false);
    assert(table.stage==Stage::Ready);
    table.aim({-50,0});
    double gentle=table.launchSpeed();
    table.release(true);
    assert(table.stage==Stage::Ready);
    table.aim({-160,0});
    assert(table.launchSpeed()>gentle*3);
    table.release(false);
    double gap=table.gap(), travel=0;
    for (int i=0;i<10;++i) {
        table.tick(table.strokeTime()/10);
        double moved=gap-table.gap();
        assert(moved>travel);
        travel=moved;
        gap=table.gap();
    }
    table.tick(.0001);
    assert(table.stage==Stage::Rolling && table.balls.pet.v.x>gentle);
    assert(table.balls.pet.squash()>.05 && table.balls.pet.squash()<.1);
    assert(table.follow()>0 && table.fade()==0);
    table.tick(.035);
    CueShape follow(table);
    double tip=follow.center.x+follow.length*.5;
    assert(tip>table.start.x-table.radius && tip<table.balls.pet.pos.x-table.radius);
    assert(table.fade()>0 && table.fade()<1);
    table.tick(.1);
    assert(table.fade()==1);
    assert(table.balls.pet.squash()==0);
    // Friction integrates to the same stopping distance in one or many steps.
    Ball straight{{-950,350},{240,0}};
    double stopDistance=std::pow(240.,1.5)/(3*table.drag);
    table.advance(straight,5);
    assert(std::abs(straight.pos.x+950-stopDistance)<.001 && !straight.moving());
    Ball bank{{-75,250},{1000,120}};
    table.advance(bank,.04);
    assert(bank.v.x<0 && bank.v.y>0 && bank.v.length()<850);
    assert(bank.pos.x < -table.rail()-table.radius && bank.squash()>0);
    for (int i=0;i<6;++i) {
        Vec pocket=table.holes[i];
        Vec toward=pocket-Vec{-800,350};
        Ball shot{pocket-toward*(40/toward.length()),toward};
        table.rails(shot);
        assert(shot.pocketed && (shot.hole-table.pocketEdge(i)).length()<.001);
        double distance=(shot.pos-shot.hole).length();
        table.advance(shot,.09);
        assert((shot.pos-shot.hole).length()<distance && shot.scale()>0 && shot.scale()<1);
        assert(std::abs((shot.pos-shot.hole).length()-distance*shot.scale())<.001);
        table.advance(shot,.2);
        assert((shot.pos-table.pocketEdge(i)).length()<.001 && shot.scale()==0);
    }
    Pair headOn{Ball{{-800,350},{1000,0}},Ball{{-800+2*table.radius,350}}};
    table.step(headOn,.001);
    assert(headOn.pet.v.x<30 && headOn.eight.v.x>950);
    Pair cut{Ball{{-800,350},{1000,0}},Ball{{-800+table.radius*1.73,350+table.radius}}};
    table.step(cut,.001);
    assert(cut.pet.v.y<0 && cut.eight.v.y>0);
    // A fast thin cut transfers momentum along the normal at first contact,
    // even when the remaining fraction of a frame covers several pixels.
    const Vec normal{.6,.8};
    Pair thin{Ball{{-800,350},{2400,0}},Ball{Vec{-799,350}+normal*(2*table.radius)}};
    table.step(thin,1./480);
    assert((thin.eight.v*(1/thin.eight.v.length())-normal).length()<.0001);
    assert(thin.eight.squash()>0 && thin.pet.squash()>thin.eight.squash());
    assert((thin.eight.pos-thin.pet.pos).length()>=2*table.radius);
    // Aiming along the opening line should pocket the eight with a firm stroke.
    table.rack(area,135,{-1190,520});
    auto line=table.direction;
    table.aim(line*(-186)+Vec{-line.y,line.x},true);
    assert((line-table.direction).length()<1.e-8);
    table.release(false);
    // Compare the actual moving balls and impact response, not just rest.
    for (int hz : {60,120,144,165,240}) {
        Table sample=table, reference=table;
        for (int i=1;i<=hz/2;++i) {
            sample.tick(1./hz);
            for (int j=0;j<4;++j) reference.tick(.25/hz);
            assert((sample.balls.eight.pos-reference.balls.eight.pos).length()<.001);
            assert((sample.balls.pet.pos-reference.balls.pet.pos).length()<.001);
            assert(std::abs(sample.balls.pet.squash()-reference.balls.pet.squash())<.0001);
        }
    }
    for (int i=0;i<400 && table.stage!=Stage::Won;++i) table.tick(.016);
    assert(table.stage==Stage::Won && table.balls.eight.sink==1);
    table.rack(area,135,{-800,200});
    table.aim({0,185});
    table.release(false);
    for (int i=0;i<400 && table.stage!=Stage::Ready;++i) table.tick(.016);
    assert(table.stage==Stage::Ready && !table.balls.pet.pocketed &&
           (table.balls.pet.pos-table.start).length()<.001);
    for (int angle=0;angle<360;angle+=5) {
        double rad=angle*3.141592653589793/180;
        for (int pull : {20,80,200}) {
            table.rack(area,135,{-800,350});
            table.aim({pull*std::cos(rad),pull*std::sin(rad)});
            table.release(false);
            Pair stop{};
            for (double dt : {.006,.016,.083}) {
                Table trial=table;
                double energy=trial.launchSpeed()*trial.launchSpeed();
                for (int n=0;n<1500 && trial.stage!=Stage::Ready && trial.stage!=Stage::Won;++n) {
                    trial.tick(dt);
                    if (trial.stage!=Stage::Rolling) continue;
                    double total=0;
                    for (auto b:{trial.balls.pet,trial.balls.eight}) {
                        total+=b.v.dot(b.v);
                        if (b.pocketed) continue;
                        double pad=trial.radius+trial.rail()-.001;
                        assert(b.pos.x>=area.left+pad && b.pos.x<=area.right-pad);
                        assert(b.pos.y>=area.top+pad && b.pos.y<=area.bottom-pad);
                    }
                    assert(total<=energy+.001);
                    energy=total;
                }
                assert(trial.stage==Stage::Ready || trial.stage==Stage::Won);
                if (dt==.006) stop=trial.balls;
                assert((trial.balls.pet.pos-stop.pet.pos).length()<.001);
                assert((trial.balls.eight.pos-stop.eight.pos).length()<.001);
            }
        }
    }
    std::puts("PASS: cue acceleration, glancing hits, rails, six pockets, scratch, win and 648 trials");
}

static void rendering() {
    using namespace Gdiplus;
    Artist artist;
    Bitmap image(canvas,canvas,PixelFormat32bppPARGB);
    int clipped = 0;
    for (auto state : {Action::Idle,Action::Walk,Action::Joy,Action::Sleep,
                       Action::Carry,Action::Eat,Action::Toss,Action::Land,Action::Run,Action::Roll,
                       Action::Dance,Action::Wave,Action::Sit,Action::Curious,Action::Jump,Action::Slide,Action::Pool}) {
        for (int frame=0;frame<200;frame++) {
            double time = (frame%100)*.05;
            {
                Graphics g(&image);
                g.Clear(Color(0,0,0,0));
                double lean = state==Action::Carry || state==Action::Toss || state==Action::Slide
                              ? (frame>=100?-1.:1.) : 0.;
                artist.draw(g,{state,time+(frame>=100?1.5:0),time,1,-1,frame>=100?-1:1,lean,time*12});
            }
            BitmapData data{};
            Rect rect(0,0,canvas,canvas);
            assert(image.LockBits(&rect,ImageLockModeRead,PixelFormat32bppPARGB,&data)==Ok);
            const auto* px = static_cast<const ARGB*>(data.Scan0);
            assert((px[canvas*canvas/2+canvas/2]>>24)>240);
            for (int i=0; i<canvas; ++i) {
                auto edges = px[i] | px[canvas*(canvas-1)+i] | px[canvas*i] | px[canvas*i+canvas-1];
                if ((edges>>24)>12) {
                    if (clipped++<8) std::printf("Edge contact: state %d frame %d\n",int(state),frame);
                    break;
                }
            }
            image.UnlockBits(&data);
        }
    }
    if (clipped) { std::printf("Clipped frames: %d\n",clipped); std::fflush(stdout); std::exit(1); }
    std::puts("PASS: 3400 pose samples with transparent margins");
}

int main() {
    billiards();
    dragPhysics();
    behavior();
    ULONG_PTR token;
    Gdiplus::GdiplusStartupInput input;
    assert(Gdiplus::GdiplusStartup(&token,&input,nullptr)==Gdiplus::Ok);
    rendering();
    Gdiplus::GdiplusShutdown(token);
}

