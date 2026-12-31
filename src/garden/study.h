#pragma once
#include <array>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <random>

namespace garden::study {
enum Mode { Book, Notes, Computer, Drawing, Tablet, Cards, Phone, Doze, Daydream, Cookie, Console, None };
inline constexpr int lessons=Phone;
inline constexpr const wchar_t* labels[]{L"阅读书籍",L"书写笔记",L"电脑学习",L"绘画练习",L"平板学习",L"背诵卡片"};
static_assert(sizeof(labels)/sizeof(labels[0])==lessons);

enum class Picture { Flower, Strawberry, Rabbit, Moon, Cottage, Beibei, Count };
constexpr int pictureCount=int(Picture::Count);
constexpr float paintedAt=6.25f,restAt=paintedAt+.55f,turnAt=8.45f,sheetDuration=9.25f;
constexpr double paintingSeconds=24.,writingSeconds=20.,dedicationSeconds=20.;
constexpr float firstMark=.375f;

// The deck belongs to one gardener. Drawing never advances the generator
// that schedules work, interruptions or reading.
struct Portfolio {
    std::minstd_rand random;
    std::array<Picture,pictureCount> deck{};
    Picture last=Picture::Count;
    int left=0;
    bool fresh=true;
    double age=0,remaining=0;
    Picture next(){
        if(!left){
            for(int i=0;i<pictureCount;++i)deck[i]=Picture(i);
            do std::shuffle(deck.begin(),deck.end(),random); while(deck.back()==last);
            left=pictureCount;
        }
        last=deck[--left];
        return last;
    }
    void advance(double dt,double speed){
        if(fresh){age=remaining=0;next();fresh=false;}
        if(dt<=0)return;
        // The final mark starts the display clock. Lift the brush during
        // the first part of the hold, even at the slow idle refresh rate.
        if(last==Picture::Beibei && age<turnAt){
            if(age<paintedAt){
                constexpr double rate=(paintedAt-firstMark)/writingSeconds;
                age+=dt*rate;
                if(age<paintedAt)return;
                dt=(age-paintedAt)/rate;
                remaining=dedicationSeconds;
            }
            remaining=std::max(0.,remaining-dt);
            age=remaining==0?turnAt:std::min(double(restAt),paintedAt+(dedicationSeconds-remaining));
            return;
        }
        age+=dt*speed*(age<paintedAt?paintedAt/paintingSeconds:1.);
        if(age>=sheetDuration){age-=sheetDuration;next();}
    }
};

// Hide the old prop before changing hands. A diversion owns a separate
// playhead, so a caught student can resume the interrupted stroke.
struct Pose {
    Mode mode=Book;
    float time=0,open=1,page=0,finish=0,startle=0,standing=0;
    bool active=false,paused=false;
    Picture picture=Picture::Flower;
    float sheetAge=0;
    // Raw bend phase. Static preview frames may derive it from scene age.
    float sit=-1;
    bool fast()const{
        if(open<1 || finish>0 || startle>0)return true;
        if(paused)return false;
        if(mode==Book)return page>0 && page<1;
        if(mode==Drawing)return sheetAge<restAt || sheetAge>=turnAt;
        if(mode==Doze || mode==Daydream)return false;
        return mode!=Cards || std::fmod(time,4.6f)>2.7f;
    }
};
struct Player {
    Pose p;
    Mode want=Book,lesson=Book;
    double work=0,other=0,next=30;
    float travel=0,alarm=0,sitSpeed=0;
    unsigned seed=0;
    Portfolio portfolio;
    // The diary borrows the hands, leaving the lesson clock and drawing intact.
    bool diary=false;
    double diaryTime=0,turnPageAt=0;
    void openDiary(){
        diary=true;diaryTime=0;turnPageAt=2.3;
        if(p.mode==Book && p.page>0 && p.page<1)turnPageAt=-1.2*p.page;
    }
    void turnDiary(){
        if(diary && (diaryTime<turnPageAt || diaryTime>=turnPageAt+1.2))
            turnPageAt=diaryTime;
    }
    float interval(){seed=1664525u*seed+1013904223u;return 25.f+float((seed>>9)%2000)*.01f;}
    void start(Mode job,unsigned noise){
        *this={};seed=noise;want=lesson=p.mode=job;
        portfolio.random.seed(noise);
        p.active=true;p.open=0;p.sit=0;p.standing=job==Drawing?1.f:0.f;next=interval();
    }
    void select(Mode job,Mode visible,bool pause){
        if(lesson!=job){lesson=job;work=0;portfolio.fresh=true;next=interval();}
        want=visible;p.paused=pause;
    }
    void close(){diary=false;want=None;p.paused=false;}
    void caught(){alarm=.64f;}
    void tick(float dt){
        if(!p.active)return;
        alarm=std::max(0.f,alarm-dt);
        p.startle=std::sin(3.14159265f*alarm/.64f);
        const Mode target=diary?Book:want;
        // Start transferring weight during the last part of closing a book.
        // A laptop needs the whole hinge stroke before we lift it away.
        const float release=target==None && p.mode==Book?.42f:0.f;
        const bool folding=p.mode!=target && travel>release;
        const bool rise=target==Drawing || target==None;
        // If interrupted halfway down, brake and reverse from the current bend.
        const bool wait=folding && (p.mode==Drawing || p.sit==1);
        if(!wait){
            const float speed=rise?-1.28f:1.20f;
            sitSpeed+=std::clamp(speed-sitSpeed,-10*dt,10*dt);
            p.sit=std::clamp(p.sit+dt*sitSpeed,0.f,1.f);
            if(p.sit==0 || p.sit==1)sitSpeed=0;
        }
        if(target!=None)p.finish=std::max(0.f,p.finish-dt*1.2f);
        else if(!folding)p.finish=std::min(1.f,p.finish+dt*1.14f);
        if(p.mode!=target){
            travel=std::max(0.f,travel-dt*(p.mode==Computer?.62f:alarm>0?2.8f:1.75f));
            if(travel<=0){
                if(target==None){p.open=0;return;}
                p.open=0;
                float goal=target==Drawing?1.f:0.f;
                if(p.standing!=goal){
                    p.standing=1-p.sit;return;
                }
                other=0;p.mode=target;
            }
        }else {
            if(p.standing!=(p.mode==Drawing?1.f:0.f)){
                p.standing=1-p.sit;return;
            }
            travel=std::min(1.f,travel+dt*(p.mode==Computer?.54f:1.52f));
        }
        p.open=p.mode==Computer?travel:travel*travel*(3-2*travel);
        if(p.mode!=target)return;
        if(diary){
            if(travel==1)diaryTime+=dt;
            if(diaryTime>=turnPageAt+1.2)turnPageAt=diaryTime+12;
            p.time=float(work+diaryTime);
            p.page=std::clamp(float((diaryTime-turnPageAt)/1.2),0.f,1.f);
            return;
        }
        double& clock=p.mode<Phone?work:other;
        const double active=!p.paused && travel==1?dt:0;
        const double speed=.94+double(seed%123)*.001;
        clock+=active*speed;
        p.time=float(clock);
        if(p.mode==Drawing){
            portfolio.advance(active,speed);
            p.picture=portfolio.last;p.sheetAge=float(portfolio.age);
        }
        if(p.mode==Book && clock>next+1.2)next+=interval();
        p.page=p.mode==Book?std::clamp(float((clock-next)/1.2),0.f,1.f):0;
    }
};

struct Session {
    uint64_t id=0;
    bool paused=false,rest=false;
    int minutes=25,slacker=-1;
    Mode diversion=None;
    std::array<Mode,8> jobs{};
    int64_t total()const{return minutes*60000LL;}
    Mode mode(int i)const{return slacker==i?diversion:jobs[i];}
};
}
