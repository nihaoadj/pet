// Native pixel render. Run from project root. The reel writes BGRA to stdout.
#include "../src/garden/painter.h"
#include "../src/garden/study_panel.h"
#include "../src/garden/journal.h"
#include <cstdio>
#include <vector>
#include <fcntl.h>
#include <io.h>
#include <cstring>
using namespace Gdiplus;
using namespace garden;
namespace {
const CLSID png={0x557cf406,0x1a04,0x11d3,{0x9a,0x73,0,0,0xf8,0x1e,0xf3,0x2e}};
void render(Graphics& g,Painter& artist,Frame f,int x,int y,int n){
    auto restore=g.Save();
    g.TranslateTransform(float(x-n/2),float(y));
    g.ScaleTransform(n/float(canvas),n/float(canvas));
    artist.draw(g,f);g.Restore(restore);
}
bool sheet(Painter& artist,int n,bool check,bool gallery=false){
    int w=n*3/4,h=n,cols=check?6:3,rows=check?6:2;
    Bitmap pic(w*cols,h*rows,PixelFormat32bppPARGB);
    {
        Graphics g(&pic);
        for(int i=0;i<rows*cols;++i){
            int x=i%cols*w,y=i/cols*h;
            artist.costume(costumes[check?i/6:i%costumeCount]);
            auto saved=g.Save();g.SetClip(Rect(x,y,w,h));
            SolidBrush paper(Color((i+i/cols)%2?0xff244945:0xfffff1cf));
            g.FillRectangle(&paper,x,y,w,h);
            Frame f;f.focused=f.studying=true;f.scene=Scene::Read;
            f.pose.age=4;f.pose.time=1.4+i;
            f.studyPose.active=true;f.studyPose.mode=study::Mode(i%6);f.studyPose.time=i%6==5?1.45f:4.1f;
            if(gallery){
                f.studyPose.mode=study::Drawing;
                f.studyPose.picture=study::Picture(i%study::pictureCount);
            }
            f.studyPose.standing=f.studyPose.mode==study::Drawing?1.f:0.f;
            if(f.studyPose.mode==study::Drawing)f.studyPose.sheetAge=study::restAt;
            render(g,artist,f,x+w/2+(gallery?n/12:0),y,n);
            g.Restore(saved);
        }
    }
    return pic.Save(gallery?L"build/gardener-easel.png":check?L"build/study-check.png":L"build/gardener-study.png",&png)==Ok;
}
// Render the actual layered-window contents at 150% display scaling.
bool controls(Painter& artist){
    constexpr int w=294,h=344,n=252;
    constexpr float scale=1.5f;
    Bitmap pic(w*2,h,PixelFormat32bppPARGB);
    {
        Graphics g(&pic);
        artist.costume(Costume::Nymph);
        Frame f;f.focused=f.studying=true;f.scene=Scene::Read;
        f.pose.age=4;f.pose.time=1.4;
        f.studyPose.active=true;f.studyPose.mode=study::Book;f.studyPose.time=4;
        constexpr int seconds=23*60+30;
        for(int i=0;i<2;++i){
            SolidBrush paper(Color(i?0xff284c49:0xffeff3ec));
            g.FillRectangle(&paper,i*w,0,w,h);
            int x=i*w+w/2,y=h-n-8;
            render(g,artist,f,x,y,n);
            int width=int(std::ceil((i?156:study::Panel::compactWidth(seconds))*scale));
            int height=int(std::ceil((i?65:study::Panel::compactHeight)*scale));
            Bitmap panel(width,height,PixelFormat32bppPARGB);
            {
                Graphics pg(&panel);pg.ScaleTransform(scale,scale);
                study::Panel::draw(pg,{},seconds,-1,-1,i!=0,false);
            }
            g.DrawImage(&panel,x-width/2,y+int(std::round(artist.studyTop()*n))-height,width,height);
        }
    }
    if(pic.Save(L"build/gardener-study-clock.png",&png)!=Ok)return false;
    Bitmap menus(990,506,PixelFormat32bppPARGB);
    {
        Graphics g(&menus);
        g.Clear(Color(0xff375854));
        for(int i=0;i<4;++i){
            const bool picker=i==3;
            int width=picker?480:312,height=picker?362:130;
            Bitmap panel(width,height,PixelFormat32bppPARGB);
            {
                Graphics pg(&panel);pg.ScaleTransform(2,2);
                study::Session s;s.paused=i==1;
                study::Panel::draw(pg,s,i==2?0:757,picker?3:-1,-1,true,i==2);
            }
            g.DrawImage(&panel,picker?466:66,picker?70:38+i*150,width,height);
        }
    }
    return menus.Save(L"build/gardener-study-controls.png",&png)==Ok;
}
bool easel(Painter& artist){
    constexpr int w=420,h=540;
    std::vector<unsigned> px(w*h);
    Bitmap vid(w,h,w*4,PixelFormat32bppPARGB,reinterpret_cast<BYTE*>(px.data()));
    _setmode(_fileno(stdout),_O_BINARY);
    artist.costume(Costume::Classic);
    Garden pet(123);pet.pet.roam=false;
    pet.focused=true;pet.play(Scene::Read);pet.student.start(study::Drawing,431);
    // Show the full writing and display intervals before the next sheet.
    auto& deck=pet.student.portfolio;
    deck.left=2;deck.deck[1]=study::Picture::Beibei;deck.deck[0]=study::Picture::Rabbit;
    for(int i=0;i<46*60;++i){
        pet.tick(1./60,{0,0,w,h},520,0,0);
        {
            Graphics g(&vid);g.Clear(Color(0xffe5edda));
            Frame f=pet.frame();f.live=true;
            render(g,artist,f,253,3,520);
        }
        if(fwrite(px.data(),4,px.size(),stdout)!=px.size())return false;
    }
    return true;
}
bool diary(Painter& artist){
    constexpr int w=720,h=520;
    std::vector<unsigned> px(w*h);
    Bitmap vid(w,h,w*4,PixelFormat32bppPARGB,reinterpret_cast<BYTE*>(px.data()));
    _setmode(_fileno(stdout),_O_BINARY);
    artist.costume(Costume::Classic);
    Garden pet(123);pet.pet.roam=false;
    companion::State state;state.firstDay=20772;state.level=L"12";state.satiety=86;
    state.record(20816,companion::Kind::Reunion,0);
    state.record(20818,companion::Kind::Meal,3,int(Food::Pizza));
    state.touch(20818,0,2);state.touch(20818,1,0);
    companion::Page page;
    Bitmap paper(companion::Journal::width*3/2,companion::Journal::height*3/2,PixelFormat32bppPARGB);
    for(int i=0;i<450;++i){
        if(i==12){
            pet.focused=true;pet.play(Scene::Read);
            pet.student.start(study::Book,1);pet.student.openDiary();
        }
        if(i==121 || i==245){
            page.next(state,20818,i==121?-1:1);
            pet.student.turnDiary();
        }
        if(i==12 || i==121 || i==245){
            Graphics g(&paper);g.ScaleTransform(1.5f,1.5f);
            companion::Journal::draw(g,state,20818,page);
        }
        if(i==350)pet.student.close();
        pet.tick(1./60,{0,0,w,h},490,0,0);
        if(pet.focused && pet.student.p.finish>=1){pet.focused=false;pet.play(Scene::Idle);}
        {
            Graphics g(&vid);g.Clear(Color(0xffdce8e1));
            if(i>=12 && i<350)g.DrawImage(&paper,18,18);
            Frame f=pet.frame();f.live=true;render(g,artist,f,565,12,490);
        }
        if(fwrite(px.data(),4,px.size(),stdout)!=px.size())return false;
    }
    return true;
}
bool napPreview(Painter& artist,bool movie,int n){
    const int cell=n*2/3,w=cell*(movie?2:6),h=movie?n:3*n;
    std::vector<unsigned> px(w*h);
    Bitmap pic(w,h,w*4,PixelFormat32bppPARGB,reinterpret_cast<BYTE*>(px.data()));
    if(movie)_setmode(_fileno(stdout),_O_BINARY);
    constexpr float ages[]{.53f,.95f,1.29f,1.68f,2.04f,2.55f};
    for(int frame=0;frame<(movie?600:1);++frame){
        {
            Graphics g(&pic);
            for(int i=0;i<(movie?2:18);++i){
                int x=i%6*cell,y=i/6*n;
                auto saved=g.Save();g.SetClip(Rect(x,y,cell,n));
                SolidBrush bg(Color((i+i/6)%2?0xff244945:0xfffff1cf));
                g.FillRectangle(&bg,x,y,cell,n);
                artist.costume(movie?(i?Costume::Chuqing:Costume::Classic):
                    i<12?costumes[i%6]:Costume::Chuqing);
                Frame f;f.scene=Scene::Sleep;f.pose.action=Action::Sleep;
                f.restPose=!movie && i<6?RestPose(i%2):RestPose::Desk;
                f.pose.time=movie?frame/60.:3.;
                f.pose.age=movie?std::max(0.,std::min(f.pose.time,(9.92-f.pose.time)*1.42)):
                    i<12?3.:ages[i%6];
                render(g,artist,f,x+cell/2,y,n);
                g.Restore(saved);
            }
        }
        if(movie && fwrite(px.data(),4,px.size(),stdout)!=px.size())return false;
    }
    return movie || pic.Save(L"build/gardener-rest.png",&png)==Ok;
}
bool reel(Painter& artist){
    constexpr int w=720,h=440,n=425;
    std::vector<unsigned> px(w*h);
    Bitmap vid(w,h,w*4,PixelFormat32bppPARGB,reinterpret_cast<BYTE*>(px.data()));
    _setmode(_fileno(stdout),_O_BINARY);
    for(int cut=0;cut<3;++cut){
        Painter second(L"resources/garden/emma.png");second.pixelStyle(true);
        artist.costume(costumes[2*cut]);second.costume(costumes[2*cut+1]);
        Garden a(123),b(343);a.pet.roam=b.pet.roam=false;
        for(int i=0;i<840;++i){
            {
                Graphics g(&vid);
                LinearGradientBrush bg(Point(0,0),Point(0,h),Color(0xff223f40),Color(0xff47786a));
                g.FillRectangle(&bg,0,0,w,h);
                for(int j=0;j<2;++j){
                    Garden& pet=j?b:a;
                    auto mode=study::Mode(2*cut+j);
                    if(i==8){
                        pet.focused=true;pet.play(Scene::Read);pet.student.start(mode,431+j);
                        pet.student.next=1.3;
                    }
                    if(i==350)pet.student.select(mode,study::Mode(study::Phone+(cut*2+j)%5),false);
                    if(i==500){pet.student.caught();pet.student.select(mode,mode,false);}
                    if(i==655)pet.student.close();
                    if(pet.student.p.finish>=1 && pet.focused){pet.focused=false;pet.play(Scene::Stretch);}
                    pet.tick(1./60,{0,0,w,h},n,0,0);
                    Frame f=pet.frame();f.live=true;
                    int x=180+j*360;
                    SolidBrush shadow(Color(0x48203639));g.FillEllipse(&shadow,x-80,406,160,15);
                    render(g,j?second:artist,f,x,0,n);
                }
            }
            if(fwrite(px.data(),4,px.size(),stdout)!=px.size())return false;
        }
    }
    return true;
}
}
int main(int argc,char** argv){
    GdiplusStartupInput input;ULONG_PTR token=0;
    if(GdiplusStartup(&token,&input,nullptr)!=Ok)return 1;
    bool ok=false;
    {
        Painter artist(L"resources/garden/emma.png");artist.pixelStyle(true);
        if(artist.ready()){
            if(argc==1)ok=sheet(artist,510,false) && controls(artist) && sheet(artist,460,false,true);
            else if(!std::strcmp(argv[1],"reel"))ok=reel(artist);
            else if(!std::strcmp(argv[1],"rest"))ok=napPreview(artist,false,argc>2?std::atoi(argv[2]):360);
            else if(!std::strcmp(argv[1],"nap"))ok=napPreview(artist,true,480);
            else if(!std::strcmp(argv[1],"easel"))ok=easel(artist);
            else if(!std::strcmp(argv[1],"diary"))ok=diary(artist);
            else if(!std::strcmp(argv[1],"gallery"))ok=sheet(artist,argc>2?std::atoi(argv[2]):460,false,true);
            else ok=sheet(artist,std::atoi(argv[1]),true);
        }
    }
    GdiplusShutdown(token);return ok?0:1;
}
