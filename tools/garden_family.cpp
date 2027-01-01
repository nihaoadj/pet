// The desktop and the preview use the same two models and depth comparison.
#include "../src/garden/family_approach.h"
#include "../src/garden/painter.h"
#include <vector>
#include <io.h>
#include <fcntl.h>
#include <cstdio>
#include <chrono>
#include <cstring>

using namespace garden;
using namespace Gdiplus;
namespace {
const CLSID png={0x557cf406,0x1a04,0x11d3,{0x9a,0x73,0,0,0xf8,0x1e,0xf3,0x2e}};
constexpr int n=608;
struct Pair {
    Painter emma{L"resources/garden/emma.png"},leo{L"resources/garden/emma.png"};
    std::vector<unsigned> pixels;
    Pair(){
        emma.pixelStyle(true);emma.costume(Costume::Classic);
        leo.pixelStyle(true);leo.costume(Costume::Leo);
    }
    bool render(int size,float frame,bool fromRight=false,family::View camera={}){
        pixels.resize(size*size);
        return emma.embrace(leo,pixels.data(),size,family::seconds(frame),fromRight,camera);
    }
    bool place(Graphics& g,int size,int x,int y,float frame){
        if(!render(size,frame))return false;
        Bitmap sprite(size,size,4*size,PixelFormat32bppPARGB,reinterpret_cast<BYTE*>(pixels.data()));
        g.DrawImage(&sprite,x,y,size,size);
        return true;
    }
    // Both canvases follow the very same physical coordinates used by
    // the layered desktop windows. Keep the camera fixed through release.
    bool approach(bool mirror){
        constexpr int width=944,height=424;
        const family::Approach plan({0,0,width,height},
            {mirror?686:6,142,252},{mirror?65:564,79,315});
        emma.costume(mirror?Costume::Classic:Costume::Tulip);
        std::vector<unsigned> screen(width*height);
        _setmode(_fileno(stdout),_O_BINARY);
        std::fprintf(stderr,"Arrival %.3fs, beside %.3fs\n",plan.arrival,plan.length());
        for(int i=0;i<int(std::ceil((plan.length()+.58f)*60));++i){
            float t=i/60.f;
            Bitmap board(width,height,4*width,PixelFormat32bppPARGB,reinterpret_cast<BYTE*>(screen.data()));
            {
                Graphics g(&board);
                g.Clear(Color(mirror?0xff28393b:0xfff6eddb));
                if(plan.together(t)){
                    auto b=plan.stage;
                    if(!render(b.size,family::frame(plan.motion(t)),plan.mirror,plan.view))return false;
                    Bitmap frame(b.size,b.size,4*b.size,PixelFormat32bppPARGB,reinterpret_cast<BYTE*>(pixels.data()));
                    g.DrawImage(&frame,b.x,b.y,b.size,b.size);
                }else for(bool parent:{true,false}){
                    auto step=plan.sample(t,parent);
                    auto b=step.box;
                    pixels.resize(b.size*b.size);
                    if(!(parent?leo:emma).approach(pixels.data(),step))return false;
                    Bitmap frame(b.size,b.size,4*b.size,PixelFormat32bppPARGB,reinterpret_cast<BYTE*>(pixels.data()));
                    g.DrawImage(&frame,b.x,b.y,b.size,b.size);
                }
            }
            if(std::fwrite(screen.data(),4,screen.size(),stdout)!=screen.size())return false;
        }
        return true;
    }
    bool checks(){
        std::vector<double> times;
        int clips=0,empty=0;
        auto inspect=[&](const char* label,Costume skin,float at,int w,double maxBlank=.88){
            if(std::count(pixels.begin(),pixels.end(),0u)>w*w*maxBlank)++empty;
            for(int j=0;j<w;++j)if(pixels[j] || pixels[j*w] || pixels[j*w+w-1] || pixels[w*(w-1)+j]){
                if(clips++<6)std::fprintf(stderr,"%s clipped: skin %d %.2f px %d edge %d\n",label,int(skin),at,w,j);
                break;
            }
        };
        for(auto skin:costumes){
            emma.costume(skin);
            for(int w:{118,235,353,470})for(int i=0;i<=378;i+=skin==Costume::Classic?2:14){
                float f=family::first+i*.5f;
                auto start=std::chrono::steady_clock::now();
                if(!render(w,f))return false;
                if(w==235)times.push_back(std::chrono::duration<double,std::milli>(
                       std::chrono::steady_clock::now()-start).count());
                inspect("Family",skin,f,w);
            }
        }
        std::sort(times.begin(),times.end());
        std::fprintf(stderr,"Family: %zu frames, %d clipped, %d empty. 235px median %.2f ms p95 %.2f ms\n",
                     times.size()*4,clips,empty,times[times.size()/2],times[times.size()*95/100]);
        if(clips || empty)return false;
        int checked=0,reversed=0,invitations=0;
        for(auto skin:costumes){
            emma.costume(skin);
            for(int size:{126,168,252,336})for(bool right:{false,true}){
                // Include the bottom edge, where the shared window has
                // to use part of its transparent margin to keep feet level.
                family::Approach path({0,0,1920,1080},{right?1500:90,300,size},{820,right?765:535,315});
                float end=path.end();
                // The father has his own window while the daughter
                // runs. Exercise his full reach before the shared shot.
                if(skin==Costume::Classic){
                    for(float t:{0.f,.12f,.24f,.36f,.48f,path.arrival-1.4f,path.arrival-1.f,
                                 path.arrival-.8f,path.arrival-.6f,path.arrival-.4f,
                                 path.arrival-.2f,path.arrival-.01f,end,end+.20f,path.length()}){
                        auto step=path.sample(std::max(0.f,t),true);
                        int w=step.box.size;
                        pixels.resize(w*w);
                        if(!leo.approach(pixels.data(),step))return false;
                        ++invitations;
                        inspect("Invitation",Costume::Leo,t,w,.99);
                    }
                }
                if(right){
                    int w=path.stage.size;
                    for(float f:{801.f,827.f,842.f,848.f,852.f,856.f,865.f,879.f,904.f,944.f,958.f,990.f}){
                        if(!render(w,f,true,path.view))return false;
                        ++reversed;
                        inspect("Reverse",skin,f,w);
                    }
                }
                for(float t:{0.f,.12f,.22f,.35f,.45f,.56f,.67f,path.arrival-.50f,
                             path.arrival-.43f,path.arrival-.23f,path.arrival-.01f,
                             end,end+.17f,end+.37f,end+.44f,end+.55f,path.length()}){
                    auto step=path.sample(t,false);
                    int w=step.box.size;
                    pixels.resize(w*w);
                    if(!emma.approach(pixels.data(),step))return false;
                    ++checked;
                    inspect("Approach",skin,t,w,.97);
                }
            }
        }
        std::fprintf(stderr,"Approach: %d runner, %d invitation and %d reversed pair frames, %d clipped, %d empty.\n",
                     checked,invitations,reversed,clips,empty);
        return !clips && !empty;
    }
    bool run(int argc,char** argv){
        if(argc>=2 && !std::strcmp(argv[1],"approach"))return approach(argc>2);
        if(argc>=2 && !std::strcmp(argv[1],"check"))return checks();
        if(argc>=2 && !std::strcmp(argv[1],"movie")){
            _setmode(_fileno(stdout),_O_BINARY);
            for(int i=0;i<378;++i){
                if(!render(n,family::first+i*.5f))return false;
                for(auto& c:pixels)if(!c)c=0xfff6eddb;
                if(std::fwrite(pixels.data(),4,n*n,stdout)!=n*n)return false;
            }
            return true;
        }
        if(argc>2){
            int skin=std::atoi(argv[1]);
            emma.costume(costumeFrom(skin));
            for(int j=2;j<argc;++j){
                Bitmap board(n,n,PixelFormat32bppPARGB);
                Graphics g(&board);g.Clear(Color(0xfff6eddb));
                int f=std::atoi(argv[j]);
                if(!place(g,n,0,0,float(f)))return false;
                wchar_t path[256]{};
                swprintf_s(path,L"build/hug/f%d-%d.png",f,skin);
                if(board.Save(path,&png)!=Ok)return false;
            }
            return true;
        }
        Bitmap board(1216,608,PixelFormat32bppPARGB);
        Graphics g(&board);
        g.Clear(Color(0xfff6eddb));
        SolidBrush dark(Color(0xff28393b)),cream(Color(0xfff6eddb));
        g.FillRectangle(&dark,608,0,608,608);
        g.SetTextRenderingHint(TextRenderingHintAntiAliasGridFit);
        Font label(L"Microsoft YaHei UI",18,FontStyleRegular,UnitPixel);
        g.DrawString(L"家人的拥抱",-1,&label,PointF(24,17),&dark);
        if(!place(g,n,0,0,904))return false;
        constexpr int key[]{828,856,879,958};
        const wchar_t* caption[]{L"张开双臂",L"迎上前",L"抱紧",L"松手起身"};
        for(int j=0;j<4;++j){
            int x=608+(j%2)*304,y=j/2*304;
            if(!place(g,270,x+17,y+4,float(key[j])))return false;
            g.DrawString(caption[j],-1,&label,PointF(float(x+150-wcslen(caption[j])*9),float(y+264)),&cream);
        }
        if(board.Save(L"build/gardener-hug.png",&png)!=Ok)return false;
        Bitmap skins(1200,600,PixelFormat32bppPARGB);
        Graphics strip(&skins);strip.Clear(Color(0xfff6eddb));
        strip.FillRectangle(&dark,0,300,1200,300);
        for(int i=0;i<8;++i){
            emma.costume(costumes[i%costumeCount]);
            if(!place(strip,300,(i%4)*300,i/4*300,i==7?949.f:897.f))return false;
        }
        return skins.Save(L"build/gardener-hug-costumes.png",&png)==Ok;
    }
};
}
int main(int argc,char** argv){
    GdiplusStartupInput startup;ULONG_PTR token{};
    if(GdiplusStartup(&token,&startup,nullptr)!=Ok)return 1;
    bool ok=Pair{}.run(argc,argv);
    GdiplusShutdown(token);
    return ok?0:1;
}
