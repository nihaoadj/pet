#include "../src/garden/painter.h"
#include "../src/garden/pixel.h"
#include "garden_export.h"
#include <cstdio>
#include <vector>
#include <fcntl.h>
#include <io.h>
#include <cstring>

using namespace Gdiplus;
using namespace garden;
namespace {
const CLSID png={0x557cf406,0x1a04,0x11d3,{0x9a,0x73,0,0,0xf8,0x1e,0xf3,0x2e}};
#include "icon.h"
bool stand(Painter& artist) {
    constexpr int size=1080;
    Bitmap portrait(436,size,PixelFormat32bppPARGB);
    Graphics g(&portrait);
    LinearGradientBrush paper(Point(0,0),Point(436,size),
                              Color(255,252,242,218),Color(255,194,212,197));
    g.FillRectangle(&paper,0,0,436,size);
    g.TranslateTransform((436-size)*.5f+9,-31);
    g.ScaleTransform(float(size)/canvas,float(size)/canvas);
    artist.draw(g,{{},Scene::Still});
    return portrait.Save(L"build/garden-stand.png",&png)==Ok;
}
bool pixelArt(Painter& artist,Costume skin) {
    const bool detailed=skin!=Costume::Classic,nymph=skin==Costume::Nymph;
    const bool wilis=skin==Costume::Wilis;
    const bool kitty=skin==Costume::Kitty;
    std::string base=wilis?"build/garden-wilis":kitty?"build/garden-kitty":nymph?"build/garden-nymph":detailed?"build/garden-idol":"build/garden-pixel";
    std::wstring path(base.begin(),base.end());
    constexpr int n=PixelArt::size*2;
    Bitmap sheet(n*3,n*2,PixelFormat32bppPARGB);
    Graphics g(&sheet);
    g.Clear(Color(255,253,240,205));
    SolidBrush forest(Color(255,46,72,69));
    g.FillRectangle(&forest,0,n,n*3,n);
    Scene scenes[]{Scene::Still,Scene::Run,Scene::Toolbox,Scene::Read,Scene::Lantern,Scene::Gift};
    double times[]{0,1.083,1.60,1.8,3.5,1.45};
    if(detailed) {
        g.Clear(nymph?Color(255,237,246,224):Color(255,255,237,238));
        SolidBrush velvet(nymph?Color(255,26,64,65):Color(255,47,41,77));
        g.FillRectangle(&velvet,0,n,n*3,n);
        times[2]=1.96;
        if(nymph) {scenes[3]=Scene::Jump;times[3]=.56;}
        if(wilis) {
            g.Clear(Color(255,239,242,253));
            SolidBrush dusk(Color(255,24,35,67));
            g.FillRectangle(&dusk,0,n,n*3,n);
            for(int i=3;i<6;++i)scenes[i]=Scene::WilisBloom;
            times[3]=2.05;times[4]=4;times[5]=6.2;
        }
        if(kitty) {
            for(int i=3;i<6;++i)scenes[i]=Scene::KittyEntry;
            times[3]=.46;times[4]=1.83;times[5]=3.77;
        }
    }
    for(int i=0;i<6;++i) {
        g.ResetTransform();
        g.TranslateTransform(float(i%3*n),float(i/3*n));
        g.ScaleTransform(float(n)/canvas,float(n)/canvas);
        artist.draw(g,{{Action::Idle,times[i]+.5,times[i],0,0,i==1?-1:1},scenes[i]});
    }
    if(sheet.Save((path+L".png").c_str(),&png)!=Ok)return false;
    const int edge=PixelArt::size*4;
    Bitmap sprite(edge,edge,PixelFormat32bppPARGB);
    {
        Graphics ctx(&sprite);
        ctx.ScaleTransform(float(edge)/canvas,float(edge)/canvas);
        artist.draw(ctx,{{},Scene::Still});
    }
    if(sprite.Save((path+L"-stand.png").c_str(),&png)!=Ok)return false;
    {
        Bitmap portrait(732,510,PixelFormat32bppPARGB);
        Graphics ctx(&portrait);
        ctx.Clear(nymph?Color(255,237,246,224):detailed?Color(255,255,239,242):Color(255,236,242,249));
        ctx.TranslateTransform(-381,-21);
        ctx.ScaleTransform(1512.f/canvas,1512.f/canvas);
        artist.draw(ctx,{{},Scene::Still});
        if(portrait.Save((path+L"-face.png").c_str(),&png)!=Ok)return false;
    }
    return icon((base+".ico").c_str(),[&](Graphics& ctx,int n){
        ctx.SetInterpolationMode(InterpolationModeNearestNeighbor);
        ctx.SetPixelOffsetMode(PixelOffsetModeHalf);
        constexpr int crop=8;
        ctx.DrawImage(&sprite,Rect(0,0,n,n),38*crop,0,48*crop,48*crop,UnitPixel);
    });
}
bool entryPreview(Painter& artist,bool wilis) {
    _setmode(_fileno(stdout),_O_BINARY);
    constexpr int n=600;
    std::vector<unsigned> rgba(n*n);
    Bitmap image(n,n,n*4,PixelFormat32bppPARGB,reinterpret_cast<BYTE*>(rgba.data()));
    Garden role(12);
    role.pet.roam=false;
    role.play(wilis?Scene::WilisBloom:Scene::KittyEntry);
    for(int i=0;i<(wilis?672:384);++i) {
        {
            Graphics g(&image);
            g.ScaleTransform(float(n)/canvas,float(n)/canvas);
            artist.draw(g,role.frame(),rgba.data());
        }
        for(int y=0;y<n;++y)for(int x=0;x<n;++x) {
            auto& p=rgba[y*n+x];
            if(!p && wilis)p=0xff182343;
            if(!p)p=y<535?0xfffbdde6:((x/60+(y-535)/36)%2?0xfffff5f6:0xfff4c9da);
        }
        if(std::fwrite(rgba.data(),n*4,n,stdout)!=n)return false;
        role.tick(1./60,{0,0,1600,900},n,0,0);
    }
    return true;
}
bool artwork(Painter& artist) {
    constexpr int n=320;
    Bitmap sheet(n*4,n*3,PixelFormat32bppPARGB);
    Graphics g(&sheet);
    g.Clear(Color(255,255,248,228));
    SolidBrush spruce(Color(255,35,80,75));
    g.FillRectangle(&spruce,0,n,n*4,n);
    const Scene scenes[]{
        Scene::Still,Scene::Lantern,Scene::Think,Scene::Gift,Scene::Run,Scene::Wave,
        Scene::Read,Scene::Cheer,Scene::Toolbox,Scene::Dance,Scene::Kiss,Scene::Lookout};
    const double ages[]{0,3.6,1.49,1.4,.288,.88,1.2,1.23,1.60,1.54,2.23,2.14};
    for(int i=0;i<12;++i) {
        g.ResetTransform();
        g.TranslateTransform(float(i%4*n),float(i/4*n));
        g.ScaleTransform(float(n)/canvas,float(n)/canvas);
        Frame f{{Action::Idle,ages[i]+.22,ages[i]},scenes[i]};
        artist.draw(g,f);
    }
    return sheet.Save(L"build/garden.png",&png)==Ok && stand(artist) && exportStandingModel(png) &&
        icon("build/garden.ico",[&](Graphics& ctx,int edge) {
            float s=edge/263.f;ctx.ScaleTransform(s,s);
            ctx.TranslateTransform(-358,-61);
            artist.draw(ctx,{{},Scene::Still});
        });
}
bool animate(Painter& artist) {
    _setmode(_fileno(stdout),_O_BINARY);
    constexpr int w=720,h=720,size=616,fps=60;
    Area a{0,0,w,h-20};
    Garden garden(12);garden.pet.x=(w-size)*.5;garden.pet.y=a.bottom-size;garden.pet.roam=false;
    Bitmap frame(w,h,PixelFormat32bppPARGB);
    LinearGradientBrush sky(Point(0,0),Point(w,h),Color(255,252,242,218),Color(255,194,212,197));
    for(Scene scene:{Scene::Idle,Scene::Lookout,Scene::Toolbox,Scene::Kiss,Scene::Shy,Scene::Call,Scene::Lantern,
                     Scene::Dance,Scene::Jump,Scene::Think,Scene::Idle}) {
        garden.perform(scene,a,size);
        int count=int((duration(scene)+(scene==Scene::Idle?1.9:scene==Scene::Jump?.46:.26))*fps);
        for(int i=0;i<count;++i) {
            {
                Graphics g(&frame);
                g.FillRectangle(&sky,0,0,w,h);
                auto f=garden.frame();
                for(int j=0;j<10;++j){
                    SolidBrush shadow(Color(BYTE(6*(1-3*f.lift())),31,47,32));
                    g.FillEllipse(&shadow,w/2-112+j*9,656+j,224-18*j,29-2*j);
                }
                g.TranslateTransform(float(garden.pet.x),float(garden.pet.y-size*f.lift()));
                g.ScaleTransform(float(size)/canvas,float(size)/canvas);
                artist.draw(g,f);
            }
            Rect r(0,0,w,h);
            BitmapData data{};
            if(frame.LockBits(&r,ImageLockModeRead,PixelFormat32bppPARGB,&data)!=Ok)return false;
            bool ok=std::fwrite(data.Scan0,w*4,h,stdout)==h;
            frame.UnlockBits(&data);
            if(!ok)return false;
            garden.tick(1./fps,a,size,.25,-.25);
        }
    }
    return true;
}
// One complete trip each way followed by a half-speed pass. Use the same
// position integrator as the pet, including acceleration and the final step.
// A desktop-size run, then all remaining actions grouped by duration.
// The desktop window keeps the same physical size across editions.
bool pixelReel(Painter& artist) {
    _setmode(_fileno(stdout),_O_BINARY);
    constexpr int w=1320,h=432,size=378,fps=60;
    constexpr Area area{0,0,w,h};
    std::vector<unsigned> bgra(w*h);
    Bitmap image(w,h,w*4,PixelFormat32bppPARGB,reinterpret_cast<BYTE*>(bgra.data()));
    SolidBrush paper(Color(255,251,240,210)),mint(Color(255,215,231,204)),
               shade(Color(255,42,73,66)),shadow(Color(40,44,74,56));
    Font font(L"Microsoft YaHei UI",18,FontStyleBold,UnitPixel);
    StringFormat center;center.SetAlignment(StringAlignmentCenter);
    auto show=[&](Graphics& g,Garden& pet,int middle) {
        auto frame=pet.frame();
        int lift=std::min(37,int(std::round(size*frame.lift())));
        g.ResetTransform();
        g.FillEllipse(&shadow,middle-68+lift/2,377,136-lift,12);
        g.TranslateTransform(float(middle-size/2),float(18-lift));
        g.ScaleTransform(float(size)/canvas,float(size)/canvas);
        artist.draw(g,frame);
    };
    auto label=[&](Graphics& g,Scene scene,int x) {
        g.ResetTransform();
        g.SetTextRenderingHint(TextRenderingHintAntiAliasGridFit);
        for(auto item:choices)if(item.scene==scene)
            g.DrawString(item.label,-1,&font,PointF(float(x),397),&center,&shade);
    };
    auto send=[&]() {
        return std::fwrite(bgra.data(),sizeof(unsigned),bgra.size(),stdout)==bgra.size();
    };
    Garden moving(43);moving.pet.x=24;moving.pet.roam=false;
    for(Scene s:{Scene::Run,Scene::Run,Scene::Walk}) {
        if(s==Scene::Walk)moving.pet.x=(w-size-size*gait::travel(false,10))*.5;
        for(int j=0;j<int(std::round(duration(s)*fps))+36;++j) {
            if(j==18) {
                moving.perform(s,area,size);
                if(s==Scene::Walk)moving.pet.pose.facing=1;
            }
            {
                Graphics g(&image);
                g.FillRectangle(&paper,0,0,w,h);
                show(g,moving,int(std::round(moving.pet.x))+size/2);
                label(g,s,w/2);
            }
            if(!send())return false;
            moving.tick(1./fps,area,size,0,0);
        }
    }
    using S=Scene;
    constexpr Scene groups[][3]{
        {S::Wave,S::Gift,S::Read},{S::Nod,S::Puzzled,S::Jump},
        {S::Think,S::Shy,S::Bow},{S::Photo,S::Forward,S::Beckon},
        {S::Kiss,S::Call,S::Cheer},{S::Toolbox,S::Mourn,S::Sparkler},
        {S::Dance,S::Lookout,S::Lantern}
    };
    for(auto& row:groups) {
        Garden group[]{Garden(3),Garden(4),Garden(5)};
        double length=0;
        for(int i=0;i<3;++i) {
            group[i].pet.roam=false;
            group[i].perform(row[i],area,size);
            length=std::max(length,duration(row[i]));
        }
        for(int j=0;j<int(std::round((length+.32)*fps));++j) {
            {
                Graphics g(&image);
                g.FillRectangle(&paper,0,0,w,h);
                g.FillRectangle(&mint,w/3,0,w/3,h);
                for(int i=0;i<3;++i) {
                    int x=w/6+i*w/3;
                    show(g,group[i],x);
                    label(g,row[i],x);
                    group[i].tick(1./fps,area,size,.18,-.24);
                }
            }
            if(!send())return false;
        }
    }
    return true;
}
bool gaitPreview(Painter& artist,bool pixel=false) {
    _setmode(_fileno(stdout),_O_BINARY);
    constexpr int w=1440,h=432,size=412;
    Area area{0,0,w,h};
    Garden garden(43);
    garden.pet.roam=false;
    garden.pet.x=26;
    garden.pet.y=0;
    Bitmap frame(w,h,PixelFormat32bppPARGB);
    LinearGradientBrush bg(Point(0,0),Point(0,h),Color(255,250,246,231),Color(255,209,224,212));
    SolidBrush ink(Color(255,40,75,66)),tick(Color(100,70,102,86));
    Font font(L"Microsoft YaHei UI",18,FontStyleRegular,UnitPixel);
    for(int pass=0;pass<3;++pass) {
        int slow=pass==2?2:1;
        for(int i=0;i<99*slow+36;++i) {
            if(i==18){
                garden.perform(Scene::Run,area,size);
                garden.pet.pose.facing=pass==1?-1:1;
            }
            {
                Graphics g(&frame);
                g.FillRectangle(&bg,0,0,w,h);
                g.SetTextRenderingHint(TextRenderingHintAntiAliasGridFit);
                g.DrawString(pixel?L"新版":L"调整后",-1,&font,PointF(24,20),&ink);
                g.DrawString(slow==2?L"0.5 ×":L"1.0 ×",-1,&font,PointF(w-84,20),&ink);
                g.FillRectangle(&tick,0,407,w,1);
                for(int x=0;x<w;x+=32)g.FillRectangle(&tick,x,408,1,x%128?4:8);
                for(int j=0;j<9;++j) {
                    SolidBrush shade(Color(6,31,47,32));
                    g.FillEllipse(&shade,int(garden.pet.x)+117+7*j,398+j,174-14*j,18-2*j);
                }
                g.TranslateTransform(float(garden.pet.x),9);
                g.ScaleTransform(float(size)/canvas,float(size)/canvas);
                artist.draw(g,garden.frame());
            }
            Rect r(0,0,w,h);
            BitmapData data{};
            if(frame.LockBits(&r,ImageLockModeRead,PixelFormat32bppPARGB,&data)!=Ok)return false;
            bool ok=std::fwrite(data.Scan0,w*4,h,stdout)==h;
            frame.UnlockBits(&data);
            if(!ok)return false;
            garden.tick(1./(60*slow),area,size,0,0);
        }
    }
    return true;
}
}
int main(int argc,char** argv) {
    ULONG_PTR token{};
    GdiplusStartupInput input;
    if(GdiplusStartup(&token,&input,nullptr)!=Ok)return 1;
    bool ok=false;
    {
        Painter artist(L"resources/garden/emma.png");if(!artist.ready())return 2;
        bool idol=argc>1 && !std::strcmp(argv[1],"idol");
        bool nymph=argc>1 && !std::strcmp(argv[1],"nymph");
        bool kitty=argc>1 && !std::strcmp(argv[1],"kitty");
        bool wilis=argc>1 && !std::strcmp(argv[1],"wilis");
        if(wilis || idol || nymph || kitty || (argc>1 && !std::strcmp(argv[1],"pixel"))) {
            artist.pixelStyle(true);
            auto skin=wilis?Costume::Wilis:kitty?Costume::Kitty:nymph?Costume::Nymph:idol?Costume::Idol:Costume::Classic;
            artist.costume(skin);
            ok=argc==2?pixelArt(artist,skin):(wilis || kitty) && !std::strcmp(argv[2],"entry")?entryPreview(artist,wilis):
                !std::strcmp(argv[2],"gait")?gaitPreview(artist,true):pixelReel(artist);
        }
        else if(argc>1 && !std::strcmp(argv[1],"gait"))ok=gaitPreview(artist);
        else ok=argc>1?animate(artist):artwork(artist);
    }
    GdiplusShutdown(token);
    return ok?0:1;
}
