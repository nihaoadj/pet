#include "../src/garden/motion.h"
#include "../src/garden/study_panel.h"
#include <cassert>
#include <cstdio>

using namespace garden;
static void easel(){
    using namespace garden::study;
    // A full shuffle is fair, including at boundaries between two decks.
    Portfolio a,b;b.random.seed(47);
    Picture previous=Picture::Count;
    int different=0;
    for(int round=0;round<128;++round){
        bool seen[pictureCount]{};
        for(int i=0;i<pictureCount;++i){
            Picture chosen=a.next();
            assert(chosen!=previous && !seen[int(chosen)]);
            seen[int(chosen)]=true;previous=chosen;
            different+=b.next()!=chosen;
        }
        assert(seen[int(Picture::Beibei)]);
    }
    assert(different>0);
    for(int i=0;i<pictureCount;++i){
        const auto& sheet=sketch::sheet(Picture(i));
        assert(std::abs(sheet.lines.back().end-paintedAt)<.001f);
        if(Picture(i)==Picture::Beibei){
            // Two strokes for each B, one heart, five for 艾 and seven for 玛.
            assert(sheet.lines.size()==17 && sheet.lines[4].fill==0xf43250);
            for(double speed:{.94,1.062})for(int hz:{15,30,60,144}){
                Portfolio p;
                p.left=2;p.deck[1]=Picture::Beibei;p.deck[0]=Picture::Rabbit;
                int first=0,finished=0,turn=0;
                for(int frame=1;frame<=44*hz;++frame){
                    p.advance(1./hz,speed);
                    if(!first && p.age>=sheet.lines.front().start)first=frame;
                    if(!finished && p.age>=sheet.lines.back().end)finished=frame;
                    if(p.age>=turnAt){turn=frame;break;}
                }
                assert(first>0 && std::abs(finished-first-20*hz)<=1);
                assert(std::abs(turn-finished-20*hz)<=1);
            }
        }else{
            // Measure first contact through the final mark. Neither reaching
            // for the paper nor displaying the finished picture counts.
            for(double speed:{.94,1.062})for(int hz:{30,60}){
                Portfolio p;
                p.left=2;p.deck[1]=Picture(i);p.deck[0]=Picture::Beibei;
                int first=0,finished=0,turned=0;
                for(int frame=1;frame<=32*hz;++frame){
                    p.advance(1./hz,speed);
                    if(p.last!=Picture(i)){turned=frame;break;}
                    if(!first && p.age>=sheet.lines.front().start)first=frame;
                    if(!finished && p.age>=sheet.lines.back().end)finished=frame;
                }
                assert(first>0 && finished-first>=20*hz);
                assert(turned>finished && turned-finished<4*hz);
            }
        }
        V last=sketch::rest;
        for(int frame=0;frame<=int(60*sheetDuration);++frame){
            study::Pose p;p.mode=Drawing;p.picture=Picture(i);p.time=p.sheetAge=frame/60.f;
            auto q=studyGeometry(p,1,0);
            assert((q.tip-last).length()<14.f);
            assert((q.hand[0]-q.at(q.tip)-V{47,23}).length()<.01f);
            assert((q.hand[1]-q.palette()-V{15,24}).length()<.01f);
            for(int arm:{0,1}){
                auto wrist=q.paintingWrist(arm);
                auto elbow=q.paintingElbow(arm);
                auto back=wrist-q.hand[arm],forearm=elbow-wrist;
                assert(std::abs(back.length()-30)<.01f && forearm.length()>18);
                assert(back.x*forearm.x+back.y*forearm.y>0);
                assert(std::abs(back.x*forearm.y-back.y*forearm.x)<.01f);
            }
            if(q.brush.point){
                assert(q.tip.x>=-67 && q.tip.x<=63 && q.tip.y>=-86 && q.tip.y<=90);
                const auto& s=sheet.lines[q.brush.stroke];
                assert(q.phase>=s.start && q.phase<s.end && q.brush.point<s.points.size());
            }
            if(q.phase>=paintedAt+.56f){
                assert(q.brush.stroke==sheet.lines.size());
                assert((q.tip-sketch::rest).length()<.01f);
            }
            last=q.tip;
        }
    }
    Player actor;actor.start(Drawing,59);
    actor.portfolio.left=2;
    actor.portfolio.deck[1]=Picture::Beibei;
    actor.portfolio.deck[0]=Picture::Moon;
    for(int i=0;i<190;++i)actor.tick(1.f/60);
    const auto before=actor.p;
    actor.select(Drawing,Drawing,true);
    for(int i=0;i<1200;++i)actor.tick(1.f/60);
    assert(actor.p.time==before.time && actor.p.picture==before.picture);
    actor.select(Drawing,Phone,false);
    for(int i=0;i<900;++i)actor.tick(1.f/60);
    actor.select(Drawing,Drawing,false);
    while(actor.p.mode!=Drawing)actor.tick(1.f/60);
    assert(actor.p.picture==before.picture && actor.p.time==before.time);
    for(int i=0;i<1400 && !actor.portfolio.remaining;++i)actor.tick(1.f/60);
    const double hold=actor.portfolio.remaining;
    assert(hold>20.-1./60 && hold<=20. && actor.p.sheetAge>=paintedAt);
    actor.select(Drawing,Drawing,true);
    for(int i=0;i<2000;++i)actor.tick(.125f);
    assert(actor.portfolio.remaining==hold);
    actor.select(Drawing,Phone,false);
    for(int i=0;i<1500;++i)actor.tick(.125f);
    assert(actor.portfolio.remaining==hold);
    actor.select(Drawing,Drawing,false);
    while(actor.p.mode!=Drawing || actor.p.open<1)actor.tick(.125f);
    while(actor.portfolio.remaining>.125)actor.tick(.125f);
    assert(actor.p.picture==Picture::Beibei && actor.p.sheetAge==restAt);
    assert(actor.portfolio.remaining>0 && !actor.p.fast());
    actor.tick(.125f);
    assert(actor.p.sheetAge==turnAt && actor.portfolio.remaining==0 && actor.p.fast());
    for(int i=0;i<60 && actor.p.picture==before.picture;++i)actor.tick(1.f/60);
    assert(actor.p.picture==Picture::Moon && actor.p.sheetAge<.03f);
}
static void diary(){
    using namespace garden::study;
    for(int job=0;job<lessons;++job){
        Player actor;actor.start(Mode(job),59);
        for(int i=0;i<180;++i)actor.tick(1.f/60);
        auto clock=actor.work,age=actor.portfolio.age;
        actor.select(Mode(job),Mode(job),true);
        actor.openDiary();
        for(int i=0;i<180 && (actor.p.mode!=Book || actor.p.open<1);++i)actor.tick(1.f/60);
        assert(actor.p.mode==Book && actor.p.open==1 && actor.p.standing==0);
        actor.turnDiary();
        for(int i=0;i<36;++i)actor.tick(1.f/60);
        assert(actor.p.page>.45f && actor.p.page<.55f);
        actor.turnDiary(); // Another request must not snap the hand back.
        for(int i=0;i<40;++i)actor.tick(1.f/60);
        assert(actor.p.page==0);
        actor.diary=false;
        for(int i=0;i<220;++i)actor.tick(1.f/60);
        assert(actor.p.paused && actor.work==clock && actor.portfolio.age==age);
        assert(actor.p.mode==job && actor.p.open==1);
    }
}
static void seatedChanges(){
    for(int hz:{30,60,120}){
        const float dt=1.f/hz;
        for(float stop:{.16f,.46f,.73f,1.4f}){
            study::Player actor;
            actor.start(study::Book,42);actor.openDiary();
            float last=0;
            for(int i=0;i<hz*4;++i){
                if(i==int(stop*hz))actor.close();
                actor.tick(dt);
                assert(std::abs(actor.p.sit-last)<=1.29f*dt);
                if(stop<.5f)assert(actor.p.sit<.7f);
                if(actor.p.finish==1)assert(actor.p.sit==0);
                last=actor.p.sit;
            }
            assert(actor.p.finish==1 && last==0);
        }
        study::Player actor;actor.start(study::Book,42);
        for(int i=0;i<2*hz;++i)actor.tick(dt);
        actor.select(study::Drawing,study::Drawing,false);
        for(int i=0;i<hz;++i)actor.tick(dt);
        assert(actor.p.sit>0 && actor.p.sit<1);
        actor.select(study::Book,study::Book,false);
        for(int i=0;i<2*hz;++i)actor.tick(dt);
        assert(actor.p.standing==0 && actor.p.sit==1 && actor.p.open==1);
    }
}
static void transitions(){
    for(int k=0;k<study::lessons;++k){
        const auto job=study::Mode(k);
        study::Player p;p.start(job,10);
        for(int i=0;i<190;++i)p.tick(1.f/60);
        assert(p.p.open==1 && p.p.standing==(job==study::Drawing?1:0));
        p.select(job,job,true);
        float elapsed=p.p.time;
        for(int i=0;i<65;++i)p.tick(1.f/60);
        assert(p.p.time==elapsed);
        for(int j=study::Phone;j<study::None;++j){
            p.select(job,study::Mode(j),false);
            double before=p.work;
            while(p.p.mode==job){p.tick(.016f);assert(p.work==before);}
            assert(p.p.open==0);
            for(int i=0;i<200;++i)p.tick(.016f);
            assert(p.work==before && p.p.open==1);
            p.caught();p.select(job,job,false);
            for(int i=0;i<220;++i)p.tick(.016f);
            assert(p.p.mode==job && p.p.open==1 && p.work>before);
        }
        p.close();
        for(int i=0;i<180;++i)p.tick(1.f/60);
        assert(p.p.finish==1 && p.p.open==0);
    }
}
static void contacts(){
    study::Pose p;p.active=true;
    p.mode=study::Computer;
    for(int step=0;step<=100;++step){
        p.open=step*.01f;
        auto q=studyGeometry(p,1,0);
        assert((q.lid(73,0)-q.deck(73,72)).length()<.001f);
        if(step==0)assert((q.lid(0,133)-q.deck(0,-61)).length()<.001f);
        assert(q.lid(-92,133).y==q.lid(92,133).y && q.offset.x==0);
        if(step==100)assert(q.lid(0,133).y<q.deck(0,72).y-100);
        if(step>=35 && step<78)assert((q.hand[1]-q.at(q.lid(71,131))).length()<.01f);
    }
    p.open=1;
    for(int i=0;i<720;++i){
        p.time=i/60.f;
        p.mode=study::Drawing;
        p.sheetAge=std::fmod(p.time,study::sheetDuration);
        auto art=studyGeometry(p,1,0);
        assert((art.hand[0]-art.at(art.tip)-V{47,23}).length()<.01f);
        p.mode=study::Notes;
        auto notes=studyGeometry(p,1,0);
        assert((notes.hand[0]-notes.at(notes.tip+V{-14,-18})).length()<.01f);
        p.mode=study::Tablet;
        auto slate=studyGeometry(p,1,0);
        assert((slate.hand[0]-slate.at(slate.stylusGrip())).length()<.01f);
        assert((slate.hand[1]-slate.at({82,10})).length()<.01f);
        assert(slate.stylusGrip().x<-99);
        assert(slate.stylusGrip().y<slate.tip.y);
        assert(std::abs(slate.tip.x)<87 && std::abs(slate.tip.y)<47);
        p.mode=study::Cards;
        auto card=studyGeometry(p,1,0);
        assert((card.hand[0]-card.at({-49,0})).length()<.01f);
        assert((card.hand[1]-card.at({49,0})).length()<.01f);
        assert(card.phase>=0 && card.phase<=1);
        if(i==0 || i==552)assert(card.phase==0);
        if(i==260)assert(card.phase==1);
        p.mode=study::Book;p.page=i/719.f;
        auto q=studyGeometry(p,1,0);
        if(p.page>.20f && p.page<.75f)assert((q.hand[0]-q.at(q.pageEdge)).length()<5);
    }
}
static void compactClock(){
    using namespace Gdiplus;
    for(float dpi:{1.f,1.25f,1.5f,2.f})for(int sec:{0,9,1410,3599,3600,10800}){
        int w=int(std::ceil(study::Panel::compactWidth(sec)*dpi));
        int h=int(std::ceil(study::Panel::compactHeight*dpi));
        Bitmap image(w,h,PixelFormat32bppPARGB);
        {
            Graphics g(&image);g.ScaleTransform(dpi,dpi);
            study::Session s;s.paused=sec==9;
            study::Panel::draw(g,s,sec,-1,-1,false,sec==0);
            assert(g.GetLastStatus()==Ok);
        }
        int ink=0;
        for(int y=0;y<h;++y)for(int x=0;x<w;++x){
            Color pixel;assert(image.GetPixel(x,y,&pixel)==Ok);
            // No invisible gaps that would send the mouse through the clock.
            assert(pixel.GetAlpha()>0);
            if(!x || !y || x==w-1 || y==h-1)assert(pixel.GetAlpha()==1);
            if(pixel.GetAlpha()>32)++ink;
        }
        assert(ink>w*h/10 && ink<w*h/2);
    }
}
int main(){
    seatedChanges();transitions();contacts();easel();diary();
    assert(study::control(0,true,false)==study::Rest);
    assert(study::control(1,true,false)==study::Again);
    assert(study::control(2,true,false)==study::Dismiss);
    Gdiplus::GdiplusStartupInput input;
    ULONG_PTR token{};
    assert(Gdiplus::GdiplusStartup(&token,&input,nullptr)==Gdiplus::Ok);
    compactClock();
    {
        Gdiplus::Bitmap layer(240,181,PixelFormat32bppPARGB);
        Gdiplus::Graphics g(&layer);
        for(bool paused:{false,true})for(bool done:{false,true}){
            study::Session s;s.paused=paused;
            study::Panel::draw(g,s,done?0:1200,-1,0,true,done);
            assert(g.GetLastStatus()==Gdiplus::Ok);
        }
    }
    Gdiplus::GdiplusShutdown(token);
    puts("PASS: compact clock at four DPIs, six lessons, five interruptions each, pause and prop contacts");
}
