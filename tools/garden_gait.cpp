// Render a repeatable throw, followed by the two daily locomotion actions.
// The rig, ground contact and palm samples follow the live desktop path.
#include "../src/garden/painter.h"
#include "../src/garden/play_window.h"
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <fcntl.h>
#include <io.h>
#include <string>
#include <vector>
using namespace garden;
namespace {
constexpr int width=944,height=292;
constexpr CLSID png={0x557cf406,0x1a04,0x11d3,{0x9a,0x73,0,0,0xf8,0x1e,0xf3,0x2e}};
enum class Click {None,Timed,Early};
bool render(std::wstring path,int skin,int dir,int n,bool movie,Click click){
    using namespace Gdiplus;
    Painter artist{L"resources/garden/emma.png"};
    artist.pixelStyle(true);artist.costume(costumeFrom(skin));
    play::Round r;
    r.start(play::Mode::Ball,57,{-3,4,-1});
    std::vector<unsigned> dst(width*height),img(n*n);
    Bitmap page(width,height,width*4,PixelFormat32bppPARGB,reinterpret_cast<BYTE*>(dst.data()));
    Bitmap sprite(n,n,n*4,PixelFormat32bppPARGB,reinterpret_cast<BYTE*>(img.data()));
    const int cell=n*3/4;
    Bitmap sheet(8*cell,5*n,PixelFormat32bppPARGB);
    Graphics grid(&sheet);
    grid.Clear(Color(0xffe7f2e9));
    std::vector<double> timings;
    if(movie)_setmode(_fileno(stdout),_O_BINARY);
    constexpr int keys[]{72,81,88,95,101,108,114,131, 138,148,157,164,172,185,198,220,
                         236,275,300,379,429,516,909,963, 9,20,26,32,38,45,52,68, 14,31,40,49,58,68,90,118};
    int index=0;
    for(int seq=0;seq<3;++seq){
        const bool run=seq==1;
        for(int j=0;j<(seq==0?1040:run?108:198);++j){
            float t=j/60.f;
            Frame f;f.live=true;f.pose.age=t;f.pose.time=t+.5;f.pose.facing=dir;
            float x=0;
            if(!seq){
                if(j==45 && !r.press(r.palms.hand[0],t))return false;
                if(j>=45 && j<=70){
                    float u=play::span(t,.75f,.99f);
                    auto p=play::mix({.34f,.45f},{.5f+dir*1.94f,.61f},u);
                    r.move(p,t);
                    if(j==70)r.release(p,t);
                }
                if(r.phase==play::Phase::Return && !r.missed){
                    if(click==Click::Early && r.age>=.47f)r.catchAt(r.ring);
                    if(click==Click::Timed && r.age>=play::throwTime)r.catchAt(r.ring);
                }
                r.tick(1.f/60);
                f.playPose=r.pose;
                x=dir<0?width/2.f+(.88f+r.offset.x)*n:width/2.f+(-.88f+r.offset.x)*n;
            }else{
                f.scene=run?Scene::Run:Scene::Walk;
                if(t>=gait::length(run))f.scene=Scene::Idle;
                x=width/2.f+float(dir*(gait::travel(run,t)-gait::travel(run,5)*.5))*n;
            }
            float delta=x-std::round(x);
            {
                Graphics g(&sprite);
                g.TranslateTransform(delta,0);g.ScaleTransform(float(n)/canvas,float(n)/canvas);
                auto start=std::chrono::steady_clock::now();
                artist.draw(g,f,img.data());
                timings.push_back(std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count());
            }
            play::Sprites props;
            if(!seq){
                auto palms=artist.palms();
                for(auto& h:palms.hand)h.x-=delta/n;
                r.presented(palms);
                props.sample(r,{});
            }
            if(movie){
                Graphics g(&page);
                g.Clear(Color(seq==1?0xff234642:0xffedf3e8));
                const int y=(height-n)/2;
                g.DrawImage(&sprite,int(std::round(x))-n/2,y,n,n);
                props.draw(g,{n*.5f+dir*.88f*n-width/2.f,-float(y)},float(n));
                g.Flush(FlushIntentionSync);
                if(fwrite(dst.data(),4,dst.size(),stdout)!=dst.size())return false;
            }
            if(index<int(std::size(keys)) && j==keys[index] && seq==(index<24?0:index<32?1:2)){
                auto saved=grid.Save();
                int px=(index%8)*cell,py=(index/8)*n;
                grid.SetClip(Rect(px,py,cell,n));
                if(index/8%2)grid.Clear(Color(0xff234642));
                grid.DrawImage(&sprite,px+(cell-n)/2,py,n,n);
                props.draw(grid,{float((n-cell)/2-px)+n*r.offset.x,float(-py)},float(n));
                grid.Restore(saved);++index;
            }
        }
    }
    std::sort(timings.begin(),timings.end());
    fprintf(stderr,"skin %d, dir %d, %dpx, %zu poses median %.3f p95 %.3f ms\n",skin,dir,n,timings.size(),
            timings[timings.size()/2],timings[timings.size()*95/100]);
    if(!r.picked || r.count!=1 || r.caught!=(click==Click::Timed))return false;
    if(!r.finished || (!r.caught && !r.retrieving) || r.missed!=(click==Click::Early))return false;
    return movie || (index==std::size(keys) && sheet.Save(path.c_str(),&png)==Ok);
}
}
int wmain(int argc,wchar_t** argv){
    Gdiplus::GdiplusStartupInput init;ULONG_PTR token{};
    if(Gdiplus::GdiplusStartup(&token,&init,nullptr)!=Gdiplus::Ok)return 1;
    bool movie=argc>1 && std::wstring(argv[1])==L"movie";
    const std::wstring input=argc>5?argv[5]:L"";
    bool ok=render(argc>1?argv[1]:L"build/gardener-gait.png",argc>2?_wtoi(argv[2]):3,
                   argc>3 && _wtoi(argv[3])>0?1:-1,argc>4?std::clamp(_wtoi(argv[4]),84,movie?252:504):252,
                   movie,input==L"click"?Click::Timed:input==L"early"?Click::Early:Click::None);
    Gdiplus::GdiplusShutdown(token);return ok?0:1;
}
