#include "../src/garden/painter.h"
#include "../src/garden/pixel.h"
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
#include "garden_icon.h"
// Render through the desktop pixel path. Keeping the same canvas bottom
// makes the relative size and planted feet easy to check next to Emma.
bool leoPreview(Painter& artist,const char* mode) {
    constexpr int w=960,h=600;
    const bool movie=mode && !std::strcmp(mode,"reel");
    Painter emma(L"resources/garden/emma.png");
    emma.pixelStyle(true);emma.costume(Costume::Classic);
    auto render=[](Painter& painter,Graphics& dest,int x,int y,int size,Frame f){
        std::vector<unsigned> buf(size*size);
        Bitmap square(size,size,4*size,PixelFormat32bppPARGB,reinterpret_cast<BYTE*>(buf.data()));
        Graphics g(&square);
        g.ScaleTransform(float(size)/canvas,float(size)/canvas);
        painter.draw(g,f,buf.data());
        dest.DrawImage(&square,x,y,size,size);
    };
    if(!movie){
        Bitmap sprite(1008,1008,PixelFormat32bppPARGB);
        Graphics ctx(&sprite);
        render(artist,ctx,0,0,1008,{{},Scene::Still});
        if(sprite.Save(L"build/garden-leo-stand.png",&png)!=Ok)return false;
        constexpr int sizes[]{16,20,24,32,40,48,64,96,128,256};
        if(!icon("build/garden-leo.ico",[&](Graphics& g,int n){
            g.SetInterpolationMode(InterpolationModeHighQualityBicubic);
            g.SetPixelOffsetMode(PixelOffsetModeHalf);
            g.DrawImage(&sprite,Rect(0,0,n,n),398,38,225,225,UnitPixel);
        },sizes))return false;
        Bitmap poses(2016,1008,PixelFormat32bppPARGB);
        Graphics sheet(&poses);
        sheet.Clear(Color(0xfff4e9d6));
        SolidBrush ink(Color(0xff25323a));
        sheet.FillRectangle(&ink,0,504,2016,504);
        for(int i=0;i<8;++i) {
            Frame f{};f.pose.time=f.pose.age=i==1?.78:i==2?.96:i==3?.6:1.54;
            f.pose.facing=i%2?1:-1;
            f.scene=i<2?Scene::Idle:i==2?Scene::Nod:i==3?Scene::Carry:Scene::Walk;
            if(i>=4)f.pose.age=i<6?.94:1.4;
            if(i==3)f.pose.lean=.75;
            render(artist,sheet,i%4*504,504*(i/4),504,f);
        }
        if(poses.Save(L"build/garden-leo-poses.png",&png)!=Ok)return false;
        Bitmap sizesSheet(960,352,PixelFormat32bppPARGB);
        Graphics samples(&sizesSheet);
        samples.Clear(Color(0xfffff2d9));
        samples.FillRectangle(&ink,480,0,480,352);
        for(int i=0;i<4;++i) {
            int n=i%2?210:158;
            if(i>1)n=i==2?236:315;
            render(artist,samples,120+240*i-n/2,332-n,n,{});
        }
        if(sizesSheet.Save(L"build/garden-leo-sizes.png",&png)!=Ok)return false;
    }else _setmode(_fileno(stdout),_O_BINARY);
    std::vector<unsigned> pixels(w*h);
    Bitmap frame(w,h,4*w,PixelFormat32bppPARGB,reinterpret_cast<BYTE*>(pixels.data()));
    for(int i=0;i<(movie?300:1);++i){
        Graphics g(&frame);
        g.Clear(Color(0xfff7edda));
        SolidBrush dark(Color(0xff29383c)),pale(Color(0xffefe2cb));
        g.FillRectangle(&dark,462,0,w-462,h);
        g.FillRectangle(&dark,39,564,384,1);
        g.FillRectangle(&pale,496,564,430,1);
        Font font(L"Microsoft YaHei UI",17,FontStyleRegular,UnitPixel);
        g.SetTextRenderingHint(TextRenderingHintAntiAliasGridFit);
        g.DrawString(L"厂长   /   里奥·贝克",-1,&font,PointF(39,17),&dark);
        g.DrawString(L"同屏比例   /   经典园丁",-1,&font,PointF(496,17),&pale);
        Frame f{};f.pose.time=f.pose.age=i/30.;
        if(i>=180 && i<237){f.scene=Scene::Nod;f.pose.age-=6;}
        render(artist,g,-16,41,540,f);
        Frame right{};right.pose.time=i/30.;
        render(emma,g,660,240,336,right);
        render(artist,g,423,156,420,right);
        if(movie && std::fwrite(pixels.data(),4,pixels.size(),stdout)!=pixels.size())return false;
    }
    return movie || frame.Save(L"build/gardener-leo.png",&png)==Ok;
}
bool pixelArt(Painter& artist,Costume skin) {
    const bool detailed=skin!=Costume::Classic,nymph=skin==Costume::Nymph;
    const bool wilis=skin==Costume::Wilis;
    const bool kitty=skin==Costume::Kitty;
    const bool qing=skin==Costume::Chuqing;
    const bool tulip=skin==Costume::Tulip;
    std::string base=tulip?"build/garden-tulip":qing?"build/garden-chuqing":wilis?"build/garden-wilis":kitty?"build/garden-kitty":nymph?"build/garden-nymph":detailed?"build/garden-idol":"build/garden-pixel";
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
        if(tulip) {
            g.Clear(Color(0xfffff4de));
            SolidBrush garden(Color(0xff1b363c));
            g.FillRectangle(&garden,0,n,n*3,n);
            for(int i=3;i<6;++i)scenes[i]=Scene::TulipEntry;
            times[3]=4.54;times[4]=7.16;times[5]=12.96;
        }
        if(qing) {
            g.Clear(Color(0xfff4efdc));
            SolidBrush lake(Color(0xff274544));
            g.FillRectangle(&lake,0,n,n*3,n);
            scenes[3]=Scene::ChuqingEntry;times[3]=10.23;
            scenes[4]=Scene::ChuqingEntry;times[4]=13.22;
            scenes[5]=Scene::ChuqingChase;times[5]=11.68;
        }
        if(kitty) {
            for(int i=3;i<6;++i)scenes[i]=Scene::KittyEntry;
            times[3]=1.68;times[4]=5.83;times[5]=7.77;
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
        if(tulip) {
            ctx.Clear(Color(0xff234141));
            ctx.TranslateTransform(-.5f*1840+376,-175);
            ctx.ScaleTransform(1840.f/1512,1840.f/1512);
        } else ctx.TranslateTransform(-381,-21);
        ctx.ScaleTransform(1512.f/canvas,1512.f/canvas);
        artist.draw(ctx,{{},Scene::Still});
        if(portrait.Save((path+L"-face.png").c_str(),&png)!=Ok)return false;
    }
    if(skin==Costume::Classic){
        // Frame the straw hat and apron tightly in the 1008px standing pose.
        // Supply exact small Windows sizes so scaling keeps the buttons even.
        constexpr int sizes[]{16,20,24,32,40,48,64,96,128,256};
        return icon((base+".ico").c_str(),[&](Graphics& ctx,int n){
            if(n==16)return classicIcon::paint(ctx,classicIcon::pixels16);
            if(n==20)return classicIcon::paint(ctx,classicIcon::pixels20);
            if(n==24)return classicIcon::paint(ctx,classicIcon::pixels24);
            ctx.SetInterpolationMode(n>=128?InterpolationModeNearestNeighbor:InterpolationModeHighQualityBicubic);
            ctx.SetPixelOffsetMode(PixelOffsetModeHalf);
            ctx.DrawImage(&sprite,Rect(0,0,n,n),333,55,318,318,UnitPixel);
        },sizes);
    }
    return icon((base+".ico").c_str(),[&](Graphics& ctx,int n){
        ctx.SetInterpolationMode(InterpolationModeNearestNeighbor);
        ctx.SetPixelOffsetMode(PixelOffsetModeHalf);
        constexpr int crop=8;
        if(tulip)ctx.DrawImage(&sprite,Rect(0,0,n,n),362,114,267,267,UnitPixel);
        else ctx.DrawImage(&sprite,Rect(0,0,n,n),38*crop,0,48*crop,48*crop,UnitPixel);
    });
}
// Keep the close-up at the model's native sampling density. The first
// shot is the complete turn. The second is the end of the entrance
// (9.85 to 14.75 s), including the two-frame squeeze of the button eyes.
bool tulipPortrait(Painter& artist,bool wings=false) {
    _setmode(_fileno(stdout),_O_BINARY);
    constexpr int n=1800,w=840,h=680,fps=60;
    std::vector<unsigned> image(n*n),paper(w*h),frame(w*h);
    Bitmap source(n,n,n*4,PixelFormat32bppPARGB,reinterpret_cast<BYTE*>(image.data()));
    {
        Bitmap bg(w,h,w*4,PixelFormat32bppPARGB,reinterpret_cast<BYTE*>(paper.data()));
        Graphics g(&bg);
        LinearGradientBrush sky(Point(0,0),Point(0,h+1),Color(0xff142835),Color(0xff37564e));
        g.FillRectangle(&sky,0,0,w,h);
        for(int i=0;i<43;++i){
            SolidBrush light(Color(3,248,200,123));
            g.FillEllipse(&light,-86+9*i,-284+10*i,1012-18*i,1044-16*i);
        }
    }
    Graphics g(&source);
    g.ScaleTransform(float(n)/canvas,float(n)/canvas);
    auto capture=[&](const Garden& role,int start,unsigned white=0){
        artist.draw(g,role.frame(),image.data());
        for(int y=0;y<h;++y)for(int x=0;x<w;++x){
            unsigned p=image[(start+y)*n+470+x],a=255-(p>>24),bg=paper[y*w+x];
            auto ch=[&](int s){
                unsigned value=(bg>>s)&255;
                value+=((255-value)*white+127)/255;
                return (((p>>s)&255)+value*a/255)<<s;
            };
            frame[y*w+x]=0xff000000|ch(16)|ch(8)|ch(0);
        }
        return std::fwrite(frame.data(),w*4,h,stdout)==h;
    };
    if(wings){
        // Check the pale wing over white at normal speed, then follow
        // the actual turn at half speed with both tips in the frame.
        Garden role(12);
        role.pet.roam=false;
        role.play(Scene::Idle);
        for(int i=0;i<96;++i){
            if(!capture(role,386,unsigned(255*smooth((96-i)/30.f))))return false;
            role.tick(1./fps,{0,0,1600,900},600,0,0);
        }
        role.play(Scene::Toolbox);
        for(int i=0;i<516;++i){
            if(!capture(role,386))return false;
            role.tick(.5/fps,{0,0,1600,900},600,0,0);
        }
        return true;
    }
    for(bool finale:{false,true}){
        Garden role(12);
        role.pet.roam=false;
        role.play(finale?Scene::TulipEntry:Scene::Toolbox);
        for(int i=0;i<(finale?885:306);++i) {
            if(!finale || i>=591){
                // Tilt the camera up as she leans towards the viewer.
                int start=finale?int(135*(1-smooth((i-582)/52.f)+smooth((i-810)/72.f))):132;
                if(!capture(role,start))return false;
            }
            role.tick(1./fps,{0,0,1600,900},600,0,0);
        }
    }
    return true;
}
bool entryPreview(Painter& artist,Scene scene) {
    const bool wilis=scene==Scene::WilisBloom,qing=scene==Scene::ChuqingEntry || chuqingGesture(scene);
    _setmode(_fileno(stdout),_O_BINARY);
    constexpr int n=600;
    std::vector<unsigned> rgba(n*n);
    Bitmap image(n,n,n*4,PixelFormat32bppPARGB,reinterpret_cast<BYTE*>(rgba.data()));
    Garden role(12);
    role.pet.roam=false;
    role.play(scene);
    constexpr int fps=60;
    int frames=int(std::round((duration(scene)+.8)*fps));
    std::vector<unsigned> paper(n*n);
    const bool tulip=scene==Scene::TulipEntry;
    const bool stageBackground=idolScene(scene) || scene==Scene::Toolbox;
    if(tulip) {
        Bitmap bg(n,n,n*4,PixelFormat32bppPARGB,reinterpret_cast<BYTE*>(paper.data()));
        Graphics g(&bg);
        LinearGradientBrush sky(Point(0,0),Point(0,n+1),Color(0xff11222e),Color(0xff39604c));
        g.FillRectangle(&sky,0,0,n,n);
        for(int j=0;j<30;++j){
            SolidBrush glow(Color(4,247,210,138));
            g.FillEllipse(&glow,9+7*j,-242+9*j,584-14*j,745-18*j);
        }
        for(int j=0;j<9;++j){
            SolidBrush shade(Color(15,10,29,27));
            g.FillEllipse(&shade,194+j*8,555+j*2,203-j*16,37-j*4);
        }
    } else if(nymphScene(scene)){
        Bitmap bg(n,n,n*4,PixelFormat32bppPARGB,reinterpret_cast<BYTE*>(paper.data()));
        Graphics g(&bg);
        LinearGradientBrush sky(Point(0,0),Point(0,n),Color(0xff0d101b),Color(0xff213631));
        g.FillRectangle(&sky,0,0,n,n);
        for(int j=0;j<20;++j){
            SolidBrush glow(Color(5,130,160,102));
            g.FillEllipse(&glow,6*j,526+j*2,n-12*j,143-j*4);
        }
    } else if(stageBackground) {
        Bitmap bg(n,n,n*4,PixelFormat32bppARGB,reinterpret_cast<BYTE*>(paper.data()));
        Graphics g(&bg);
        LinearGradientBrush sky(Point(0,0),Point(0,n),Color(0xff161631),Color(0xff503658));
        g.FillRectangle(&sky,0,0,n,n);
    } else if(qing) {
        Bitmap bg(n,n,n*4,PixelFormat32bppPARGB,reinterpret_cast<BYTE*>(paper.data()));
        Graphics g(&bg);
        LinearGradientBrush lake(Point(0,0),Point(0,n),Color(0xff162e34),Color(0xff5e8982));
        g.FillRectangle(&lake,0,0,n,n);
        for(int j=0;j<14;++j){
            SolidBrush haze(Color(8,235,228,189));
            g.FillEllipse(&haze,48+9*j,4+13*j,504-18*j,606-26*j);
        }
        SolidBrush shadow(Color(48,19,47,45));
        g.FillEllipse(&shadow,210,566,172,12);
    }
    for(int i=0;i<frames;++i) {
        {
            Graphics g(&image);
            g.ScaleTransform(float(n)/canvas,float(n)/canvas);
            artist.draw(g,role.frame(),rgba.data());
        }
        for(int y=0;y<n;++y)for(int x=0;x<n;++x) {
            auto& p=rgba[y*n+x];
            if((tulip || nymphScene(scene)) && (p>>24)<255) {
                unsigned bg=paper[y*n+x],a=255-(p>>24);
                auto ch=[&](int shift){return (((p>>shift)&255)+((bg>>shift)&255)*a/255)<<shift;};
                p=0xff000000|ch(16)|ch(8)|ch(0);
            }
            if(!p && (qing || stageBackground))p=paper[y*n+x];
            if(!p && wilis)p=0xff182343;
            if(!p)p=y<535?0xfffbdde6:((x/60+(y-535)/36)%2?0xfffff5f6:0xfff4c9da);
        }
        if(std::fwrite(rgba.data(),n*4,n,stdout)!=n)return false;
        role.tick(1./fps,{0,0,1600,900},n,0,0);
    }
    return true;
}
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
bool gaitPreview(Painter& artist) {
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
                g.DrawString(L"Gardener",-1,&font,PointF(24,20),&ink);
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
        bool qing=argc>1 && !std::strcmp(argv[1],"chuqing");
        bool tulip=argc>1 && !std::strcmp(argv[1],"tulip");
        if(argc>1 && !std::strcmp(argv[1],"leo")){
            artist.pixelStyle(true);artist.costume(Costume::Leo);
            ok=leoPreview(artist,argc>2?argv[2]:nullptr);
        }else if(argc==1 || tulip || qing || wilis || idol || nymph || kitty || !std::strcmp(argv[1],"pixel")) {
            artist.pixelStyle(true);
            auto skin=tulip?Costume::Tulip:qing?Costume::Chuqing:wilis?Costume::Wilis:kitty?Costume::Kitty:nymph?Costume::Nymph:idol?Costume::Idol:Costume::Classic;
            artist.costume(skin);
            ok=argc<=2?pixelArt(artist,skin):
                idol && !std::strcmp(argv[2],"entry")?entryPreview(artist,Scene::IdolEntry):
                nymph && !std::strcmp(argv[2],"entry")?entryPreview(artist,Scene::NymphEntry):
                nymph && !std::strcmp(argv[2],"swing")?entryPreview(artist,Scene::NymphSwing):
                nymph && !std::strcmp(argv[2],"ward")?entryPreview(artist,Scene::NymphWard):
                (idol || kitty) && !std::strcmp(argv[2],"turn")?entryPreview(artist,Scene::Toolbox):
                idol && !std::strcmp(argv[2],"bloom")?entryPreview(artist,Scene::IdolBloom):
                tulip && !std::strcmp(argv[2],"entry")?entryPreview(artist,Scene::TulipEntry):
                tulip && !std::strcmp(argv[2],"turn")?tulipPortrait(artist):
                tulip && !std::strcmp(argv[2],"wings")?tulipPortrait(artist,true):
                qing && !std::strcmp(argv[2],"breeze")?entryPreview(artist,Scene::ChuqingBreeze):
                qing && !std::strcmp(argv[2],"chase")?entryPreview(artist,Scene::ChuqingChase):
                (qing || wilis || kitty) && !std::strcmp(argv[2],"entry")?
                    entryPreview(artist,qing?Scene::ChuqingEntry:wilis?Scene::WilisBloom:Scene::KittyEntry):
                !std::strcmp(argv[2],"gait")?gaitPreview(artist):pixelReel(artist);
        }
    }
    GdiplusShutdown(token);
    return ok?0:1;
}
