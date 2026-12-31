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
    constexpr int width=224*int(std::size(treats)),height=272*costumeCount;
    Bitmap sheet(width,height,PixelFormat32bppPARGB);
    {
        Graphics g(&sheet);
        g.Clear(Color(0xfff3f1e1));
        for(int i=0;i<costumeCount;++i) {
            artist.costume(costumes[i]);
            for(int j=0;j<int(std::size(treats));++j) {
                int x=224*j,y=272*i;
                GraphicsState saved=g.Save();
                g.SetClip(Rect(x,y,224,272));
                SolidBrush bg(Color(i%2?0xff305654:0xfff3f1e1));
                g.FillRectangle(&bg,x,y,224,272);
                const float time=float(feeding::duration(Food(j)))*(.16f+.70f*i/(costumeCount-1));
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
    Bitmap menu(feeding::panelWidth*3/2,feeding::panelHeight*3/2,PixelFormat32bppPARGB);
    {
        Graphics g(&menu);
        g.Clear(Color(0u));g.ScaleTransform(1.5f,1.5f);
        feeding::TrayView view;
        feeding::TrayPainter(g,view,-1).draw();
    }
    if(menu.Save(L"build/gardener-food-order.png",&png)!=Ok)return false;
    Bitmap rewards(1098,592,PixelFormat32bppPARGB);
    {
        Graphics g(&rewards);g.Clear(Color(0xffe6ecde));
        for(int i=0;i<6;++i){
            feeding::TrayView view;
            view.recipe=view.draft=view.favoriteRecipe=47;
            constexpr int levels[]{20,60,100,94,99,60};
            view.satiety=levels[i];
            if(i==3)view.page=feeding::Page::Recipe;
            if(i==5){
                view.page=feeding::Page::Guests;view.food=Food::Pizza;
                view.available=view.guests=7;
                for(int j=0;j<3;++j)view.names[j]=roleNames[j];
            }
            panelAt(g,183+(i%3)*366,7+(i/3)*296,view,i==1?int(Food::Cake):i==4?int(Food::Strawberry):-1);
        }
    }
    if(rewards.Save(L"build/gardener-meal-rewards.png",&png)!=Ok)return false;
    Bitmap picture(1098,592,PixelFormat32bppPARGB);
    {
        Graphics g(&picture);
        g.Clear(Color(0xff335554));
        for(int i=0;i<6;++i){
            feeding::TrayView view;
            view.available=0x7f;
            view.slot=1;
            view.guests=7;
            constexpr int guests[]{0,3,2,4,1,4,0,2};
            for(size_t j=0;j<std::size(guests);++j)view.names[j]=roleNames[guests[j]];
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
    const int w=184*costumeCount,h=800;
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
        menu.available=(1u<<costumeCount)-1;menu.guests=7;
        for(int i=0;i<costumeCount;++i)menu.names[i]=roleNames[i];
        panelAt(g,w-224,24,menu,-1);
        constexpr Food menuItems[]{Food::MilkTea,Food::Chicken,Food::Cake,Food::Milk,Food::Pizza,Food::Cookie,Food::IceCream};
        constexpr float times[]{2.1f,1.52f,2.01f,1.5f,1.99f,1.62f,1.25f};
        static_assert(std::size(times)==costumeCount && std::size(menuItems)==costumeCount);
        for(int i=0;i<costumeCount;++i) {
            artist.costume(costumes[i]);
            int x=(2*i+1)*w/(2*costumeCount);
            shadow(g,x,760);
            auto f=serving(times[i],menuItems[i]);
            f.serving.recipe=menu.draft;
            pose(g,artist,f,x,295,482);
        }
    }
    return picture.Save(L"build/gardener-feeding.png",&png)==Ok;
}
constexpr int cakeRecipes[]{0,32,63,91,124};
bool cakes(Painter& artist){
    // Keep the same five recipes, crop and clock across art revisions.
    constexpr int w=200,h=486;
    Bitmap sheet(w*5,h,PixelFormat32bppPARGB);
    {
        Graphics g(&sheet);
        background(g,w*5,h);
        SolidBrush paper(Color(0xfffff2d9)),ink(Color(0xff234e42));
        g.FillRectangle(&paper,0,0,w*5,194);
        Font font(L"Microsoft YaHei UI",17,FontStyleBold,UnitPixel);
        StringFormat centered;
        centered.SetAlignment(StringAlignmentCenter);
        for(int i=0;i<5;++i){
            const int recipe=cakeRecipes[i],x=i*w+w/2;
            feeding::icon(g,Food::Cake,float(x),82,144,recipe);
            std::wstring label=std::wstring(ingredients[0][i])+treats[int(Food::Cake)].name;
            g.DrawString(label.c_str(),-1,&font,PointF(float(x),155),&centered,&ink);
            auto state=g.Save();
            g.SetClip(Rect(i*w,194,w,h-194));
            artist.costume(costumes[i]);
            auto f=serving(i%2?2.56f:1.85f,Food::Cake);
            f.serving.recipe=recipe;
            pose(g,artist,f,x,157,482);
            g.Restore(state);
        }
    }
    return sheet.Save(L"build/gardener-cakes.png",&png)==Ok;
}
enum class Preview { Snacks, Sharing, CakeReel };
bool snacks(Painter& artist,Preview preview) {
    constexpr Food items[]{Food::Milk,Food::MilkTea,Food::Chicken,Food::IceCream};
    constexpr Costume outfits[]{Costume::Kitty,Costume::Classic,Costume::Idol,Costume::Nymph};
    if(preview==Preview::Snacks){
        Bitmap still(960,336,PixelFormat32bppPARGB);
        {
            Graphics g(&still);background(g,960,336);
            for(int i=0;i<4;++i){
                artist.costume(outfits[i]);
                pose(g,artist,serving(i==1?2.8f:i==3?1.1f:1.54f,items[i]),120+240*i,-7,636);
            }
        }
        return still.Save(L"build/gardener-snacks.png",&png)==Ok;
    }
    constexpr int w=768,h=432;
    std::vector<unsigned> pixels(w*h);
    Bitmap picture(w,h,w*4,PixelFormat32bppPARGB,reinterpret_cast<BYTE*>(pixels.data()));
    _setmode(_fileno(stdout),_O_BINARY);
    const bool dessert=preview==Preview::CakeReel;
    for(int scene=0;scene<4;++scene)for(int frame=0;frame<240;++frame){
        const bool group=scene==2 || (!dessert && scene==3);
        const bool finish=dessert && scene==3;
        const int n=group?3:2;
        {
            Graphics g(&picture);background(g,w,h);
            for(int i=0;i<n;++i){
                const int id=group?i:finish?3*i:scene*2+i;
                artist.costume(dessert?costumes[id]:outfits[id]);
                const Food food=dessert?Food::Cake:group?(scene==2?Food::IceCream:Food::Pizza):items[id];
                const float start=finish?float(feeding::duration(food))-4:0;
                auto f=serving(start+frame/60.f,food);
                if(dessert)f.serving.recipe=cakeRecipes[group?4:finish?id+1:id];
                if(group){
                    f.serving.people=3;f.serving.index=i==1?0:i==0?1:2;
                    f.serving.leftGuests=2;
                    if(f.serving.index)f.serving.lead=f.serving.nearby.value=0;
                }
                // Keep the plate in view as the seated pose lowers both hands.
                const int y=dessert?-25:group?10:-14;
                const int size=dessert?(group?646:676):group?666:814;
                pose(g,artist,f,w/2+(2*i+1-n)*(group?119:175),y,size);
            }
        }
        if(fwrite(pixels.data(),4,pixels.size(),stdout)!=pixels.size())return false;
    }
    return true;
}
void pointer(Graphics& g,float x,float y) {
    auto saved=g.Save();g.TranslateTransform(x,y);
    Point points[]{{0,0},{1,30},{9,23},{15,36},{21,33},{15,20},{26,19}};
    SolidBrush fill(Color(0xffffffff));Pen pen(Color(0xff1e3441),2);
    g.FillPolygon(&fill,points,7);g.DrawPolygon(&pen,points,7);
    g.Restore(saved);
}
// Exercise the same joint history used by the live desktop. Three cuts,
// each sampled at real speed, with no time compression within a shot.
bool companionReel(Painter& artist) {
    constexpr int w=480,h=400,n=382;
    std::vector<unsigned> pixels(w*h);
    Bitmap video(w,h,w*4,PixelFormat32bppPARGB,reinterpret_cast<BYTE*>(pixels.data()));
    _setmode(_fileno(stdout),_O_BINARY);
    for(auto skin:{Costume::Classic,Costume::Nymph,Costume::Idol}){
        artist.costume(skin);
        Garden app(941);
        app.pet.roam=false;
        auto& s=app.serving;
        const bool read=skin==Costume::Idol,eat=skin==Costume::Classic;
        double pause=0;
        for(int i=0;i<(eat?468:324);++i){
            if(i==12){
                if(read){app.focused=true;app.play(Scene::Read);}
                else if(eat){
                    app.offer();app.select(Food::Cake);s.recipe=47;s.people=3;
                }else{
                    s.food=Food::Cake;s.recipe=47;app.play(Scene::Present);
                }
            }
            if(eat && i==54)app.feed(.5f,.43f,.115f,true);
            if(eat && i==225){pause=app.pet.pose.age;app.play(Scene::Nod);}
            if(eat && pause>0 && app.scene==Scene::Idle){
                s.resumeAge=float(pause);app.play(Scene::Eat);app.pet.pose.age=pause;pause=0;
            }
            if(!eat && i==138){
                app.focused=false;
                app.play(read?Scene::Stretch:Scene::Accept);
            }
            app.tick(1./60,{0,0,w,h},n,0,0);
            auto frame=app.frame();frame.live=true;
            {
                Graphics g(&video);
                background(g,w,h);shadow(g,w/2,376);
                pose(g,artist,frame,w/2,10,n);
            }
            if(fwrite(pixels.data(),4,pixels.size(),stdout)!=pixels.size())return false;
        }
    }
    return true;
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
            std::strcmp(argv[1],"cakes")==0?cakes(artist):
            std::strcmp(argv[1],"snacks")==0?snacks(artist,Preview::Snacks):
            std::strcmp(argv[1],"sharing")==0?snacks(artist,Preview::Sharing):
            std::strcmp(argv[1],"cake-reel")==0?snacks(artist,Preview::CakeReel):
            std::strcmp(argv[1],"companion")==0?companionReel(artist):
            std::strcmp(argv[1],"check")==0?check(artist):reel(artist,std::strcmp(argv[1],"proofs")==0));
    }
    GdiplusShutdown(token);
    return ok?0:1;
}
