#include "../src/garden/painter.h"
#include "../src/garden/feeding_panel.h"
#include <cstdio>
#include <vector>
#include <fcntl.h>
#include <io.h>
#include <cstring>

using namespace Gdiplus;
using namespace garden;
namespace {
const CLSID png={0x557cf406,0x1a04,0x11d3,{0x9a,0x73,0,0,0xf8,0x1e,0xf3,0x2e}};
Frame serving(float t,Food food) {
    Frame f;
    f.scene=t<0?Scene::Offer:Scene::Eat;
    f.pose.age=t<0?t+1:t;f.pose.time=2+t;
    f.serving.lead=t<0?0.f:1.f;
    f.serving.food=food;
    f.serving.selected=true;
    f.serving.x.value=.45f;f.serving.y.value=.32f;f.serving.nearby.value=.9f;
    f.serving.dropX=.63f;f.serving.dropY=.49f;
    return f;
}
void pose(Graphics& g,Painter& artist,Frame f,int x,int y,int size) {
    GraphicsState saved=g.Save();
    g.TranslateTransform(float(x-size/2),float(y));
    g.ScaleTransform(float(size)/canvas,float(size)/canvas);
    artist.draw(g,f);
    g.Restore(saved);
}
bool check(Painter& artist) {
    constexpr int width=224*int(std::size(treats)),height=1360;
    Bitmap sheet(width,height,PixelFormat32bppPARGB);
    {
        Graphics g(&sheet);
        g.Clear(Color(0xfff3f1e1));
        for(int i=0;i<5;++i) {
            artist.costume(Costume(i));
            for(int j=0;j<int(std::size(treats));++j) {
                int x=224*j,y=272*i;
                GraphicsState saved=g.Save();
                g.SetClip(Rect(x,y,224,272));
                SolidBrush bg(Color(i%2?0xff305654:0xfff3f1e1));
                g.FillRectangle(&bg,x,y,224,272);
                const float time=float(feeding::duration(Food(j)))*(.16f+.17f*i);
                pose(g,artist,serving(time,Food(j)),x+112,y,480);
                g.Restore(saved);
            }
        }
    }
    return sheet.Save(L"build/check.png",&png)==Ok;
}
void background(Graphics& g,int w,int h) {
    LinearGradientBrush sky(Point(0,0),Point(0,h),Color(0xff284747),Color(0xff548476));
    g.FillRectangle(&sky,0,0,w,h);
    g.SetSmoothingMode(SmoothingModeAntiAlias);
    SolidBrush light(Color(0x5fffe1ac));
    for(int i=0;i<26;++i) {
        int x=(53+i*641)%w,y=(i*i*29+172)%h;
        int k=2+i%3;
        g.FillEllipse(&light,x,y,k,k);
    }
}
void shadow(Graphics& g,int x,int y) {
    SolidBrush shade(Color(0x4b0c2629));
    g.FillEllipse(&shade,x-66,y-9,132,18);
}
void panelAt(Graphics& g,int x,int y,const feeding::TrayView& view,int active,bool moved=false,bool ready=false) {
    auto saved=g.Save();
    g.TranslateTransform(x-feeding::panelWidth*.5f,float(y));
    feeding::TrayPainter(g,view,active).draw(moved,ready);
    g.Restore(saved);
}
bool traySheet(){
    Bitmap picture(1098,592,PixelFormat32bppPARGB);
    {
        Graphics g(&picture);
        g.Clear(Color(0xff335554));
        for(int i=0;i<6;++i){
            feeding::TrayView view;
            view.available=0x7f;
            view.slot=1;
            view.guests=7;
            view.names={L"经典园丁",L"异想Hello Kitty",L"宁芙奖园丁",L"维丽斯",L"偶像园丁",
                        L"维丽斯",L"经典园丁",L"宁芙奖园丁"};
            view.draft=47;
            view.favorites.set(47);
            if(i==1)view.page=feeding::Page::Recipe;
            if(i==2)view.page=feeding::Page::Guests;
            if(i==3){view.page=feeding::Page::Saved;view.favorites.set();view.offset=30;}
            if(i==4){view.page=feeding::Page::Recipe;view.favorites.set();view.sharing=true;view.draft=91;}
            if(i==5){view.page=feeding::Page::Guests;view.food=Food::Pizza;view.guests=255;}
            panelAt(g,183+(i%3)*366,7+(i/3)*296,view,i==0?int(Food::Strawberry):-1);
        }
    }
    return picture.Save(L"build/tray.png",&png)==Ok;
}
bool sheet(Painter& artist) {
    const int w=1280,h=800;
    Bitmap picture(w,h,PixelFormat32bppPARGB);
    {
        Graphics g(&picture);
        background(g,w,h);
        feeding::TrayView menu;
        panelAt(g,224,24,menu,int(Food::Strawberry));
        menu.page=feeding::Page::Recipe;
        menu.draft=47;
        menu.favorites.set(47);
        panelAt(g,w/2,24,menu,-1);
        menu.page=feeding::Page::Guests;
        menu.available=31;menu.guests=7;
        menu.names={L"经典园丁",L"偶像园丁",L"宁芙奖园丁",L"异想Hello Kitty",L"维丽斯"};
        panelAt(g,w-224,24,menu,-1);
        constexpr Food menuItems[]{Food::Strawberry,Food::Milk,Food::Cake,Food::Chicken,Food::Pizza};
        constexpr float times[]{1.25f,1.43f,2.01f,1.35f,1.99f};
        for(int i=0;i<5;++i) {
            artist.costume(Costume(i));
            int x=140+250*i;
            shadow(g,x,760);
            auto f=serving(times[i],menuItems[i]);
            f.serving.recipe=menu.draft;
            pose(g,artist,f,x,295,482);
        }
    }
    return picture.Save(L"build/gardener-feeding.png",&png)==Ok;
}
void pointer(Graphics& g,float x,float y) {
    auto saved=g.Save();g.TranslateTransform(x,y);
    Point points[]{{0,0},{1,30},{9,23},{15,36},{21,33},{15,20},{26,19}};
    SolidBrush fill(Color(0xffffffff));Pen pen(Color(0xff1e3441),2);
    g.FillPolygon(&fill,points,7);g.DrawPolygon(&pen,points,7);
    g.Restore(saved);
}
bool reel(Painter& artist,bool proofs) {
    constexpr int w=800,h=800,n=500,top=290;
    const feeding::TrayView menu;
    std::vector<unsigned> pixels(w*h);
    Bitmap video(w,h,w*4,PixelFormat32bppPARGB,reinterpret_cast<BYTE*>(pixels.data()));
    if(!proofs)_setmode(_fileno(stdout),_O_BINARY);
    for(auto suit:{Costume::Classic,Costume::Nymph,Costume::Wilis}) {
        artist.costume(suit);
        Food food=suit==Costume::Wilis?Food::Milk:suit==Costume::Classic?Food::Cookie:Food::Strawberry;
        const bool click=suit==Costume::Classic;
        const int drop=click?73:145;
        Garden a(941);a.pet.roam=false;
        for(int i=0;i<drop+242;++i) {
            float progress=feeding::ease((i-68)/77.f);
            auto center=feeding::tileCenter(int(food));
            float x=400.f-feeding::panelWidth*.5f+center.x;
            float y=10.f+center.y;
            bool drag=!click && i>=69 && i<drop;
            if(!click) {
                float side=food==Food::Milk?1.f:-1.f;
                x+=(400+56*side-x)*progress+side*372*progress*(1-progress);
                y+=(top+n*.31f-y)*progress;
            }
            auto dx=(x-400)/n,dy=(y-top)/n-.5f;
            if(i==10)a.offer();
            if(i==68)a.select(food);
            if(i==drop) {
                if(!a.feed(dx+.5f,dy+.5f,40.f/n,click))return false;
                a.serving.external=true;
            }
            if(i!=drop)a.tick(1./60,{0,0,w,h},n,dx,dy);
            if(proofs && i!=119&&i!=drop+75)continue;
            {
                Graphics g(&video);
                background(g,w,h);shadow(g,400,770);
                pose(g,artist,a.frame(),400,top,n);
                if(i>=10&&i<drop) {
                    panelAt(g,400,10,menu,i>=36?int(food):-1,drag,drag && feeding::hit(dx+.5f,dy+.5f));
                    if(drag)feeding::icon(g,food,x,y,40);
                    if(i>=36)pointer(g,x+6,y+8);
                } else if(a.scene==Scene::Eat && a.pet.pose.age<feeding::catchTime) {
                    auto p=feeding::flight(a.serving,float(a.pet.pose.age));
                    feeding::icon(g,food,400+(p.x-.5f)*n,top+p.y*n,p.width*n);
                }
            }
            if(proofs) {
                std::wstring path=L"build/proof-"+std::to_wstring(int(food))+L"-"+std::to_wstring(i)+L".png";
                if(video.Save(path.c_str(),&png)!=Ok)return false;
            } else if(fwrite(pixels.data(),4,pixels.size(),stdout)!=pixels.size())return false;
        }
    }
    return true;
}
}
int main(int argc,char** argv){
    GdiplusStartupInput in;ULONG_PTR token=0;
    if(GdiplusStartup(&token,&in,nullptr)!=Ok)return 1;
    bool ok=false;
    if(argc>1 && std::strcmp(argv[1],"tray")==0)ok=traySheet();
    else {
        Painter artist(L"resources/garden/emma.png");artist.pixelStyle(true);
        ok=artist.ready() && (argc==1?sheet(artist):
            std::strcmp(argv[1],"check")==0?check(artist):reel(artist,std::strcmp(argv[1],"proofs")==0));
    }
    GdiplusShutdown(token);
    return ok?0:1;
}
