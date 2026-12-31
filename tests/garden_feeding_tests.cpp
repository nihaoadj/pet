#include "../src/garden/feeding_window.h"
#include "../src/garden/model.h"
#include "../src/garden/painter.h"
#include <cassert>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <set>

using namespace garden;
namespace {
constexpr Area area{-1920,0,0,1032};
bool closeEnough(float a,float b,float eps=.00005f){return std::abs(a-b)<eps;}

void interaction() {
    Garden a(175,2),b(175,5);
    a.pet.roam=false;a.pet.x=-1140;a.pet.y=850;
    assert(!a.feed(.5f,.3f,.14f));
    for(auto s:{Scene::Sleep,Scene::Still,Scene::Toss,Scene::Slide,Scene::Carry,Scene::Land,Scene::Jump}) {
        a.play(s);assert(!a.offer());
    }
    for(auto s:{Scene::Run,Scene::Toolbox,Scene::Cheer,Scene::Read,Scene::KittyEntry,Scene::WilisBloom,
                Scene::ChuqingEntry,Scene::ChuqingBreeze,Scene::ChuqingChase,Scene::TulipEntry,
                Scene::NymphEntry,Scene::NymphSwing,Scene::NymphWard}) {
        a.play(s);a.pet.pose.age=1.2;
        auto top=a.frame().lift();
        assert(a.offer() && !a.offer());
        assert(std::abs(a.frame().lift()-top)<1.e-6);
        a.select(Food::Milk);
        a.tick(.09,area,168,.2,-.3);
        auto before=a.frame().meal();
        assert(!a.feed(.03f,.4f,.15f));
        auto after=a.frame().meal();
        assert(a.scene==Scene::Withdraw && closeEnough(before.amount,after.amount) && closeEnough(before.reach,after.reach));
        for(int i=0;i<40;++i)a.tick(1./60,area,168,0,0);
        assert(a.scene==Scene::Idle && a.pet.x==-1140 && a.pet.y==850);
    }
    assert(a.offer());
    a.select(Food(99));
    assert(!a.feed(.5f,.3f,.14f));
    a.select(Food::MilkTea);
    assert(b.offer());b.select(Food::Cookie);
    assert(a.feed(-1,-2,.21f,true) && b.feed(.5f,.1f,.16f));
    assert(a.serving.food==Food::MilkTea && b.serving.food==Food::Cookie);
    a.notify(garden::Status::Working);
    assert(a.scene==Scene::Eat && !a.feed(.5f,.55f,.14f));
    for(int i=0;i<3610;++i)a.tick(1./60,area,168,0,0);
    assert(a.frame().studying && b.scene==Scene::Eat);
    b.play(Scene::Carry);b.release({},168);
    assert(!b.frame().feedingNow());
    for(int i=0;i<8;++i){
        auto p=feeding::tileCenter(i);
        assert(feeding::choiceAt(float(p.x),float(p.y))==i);
    }
    assert(feeding::choiceAt(330,21)==feeding::closeButton && feeding::choiceAt(5,63)<0);
    puts("PASS: release outside, click, interruption, independent pets and work status");
}

void continuity() {
    for(int hz:{30,60,90,120,144}) {
        feeding::Follow direction;
        for(int i=0;i<hz;++i)direction.track(i<hz/2?1.f:-1.f,1.f/hz);
        feeding::Follow reference;
        reference.track(1,.5f);reference.track(-1,.5f);
        assert(closeEnough(direction.value,reference.value));
        for(int index=0;index<int(std::size(treats));++index)for(int delay:{0,2,hz}) {
            Garden a(41);
            a.pet.roam=false;
            assert(a.offer());a.select(Food(index));
            for(int j=0;j<delay;++j)a.tick(1./hz,area,168,.07,-.22);
            auto initial=a.frame().meal();
            auto original=solve(a.frame());
            assert(a.feed(.54f,.28f,.14f));
            auto prev=a.frame().meal();
            assert(closeEnough(initial.reach,prev.reach)&&closeEnough(initial.followX,prev.followX));
            assert(closeEnough(solve(a.frame()).tilt,original.tilt));
            auto start=feeding::flight(a.serving,0),end=feeding::flight(a.serving,feeding::catchTime);
            assert(closeEnough(start.x,.54f)&&closeEnough(start.y,.28f)&&closeEnough(start.width,.14f));
            assert(closeEnough(end.x,feeding::palmX)&&closeEnough(end.y,feeding::palmY)&&closeEnough(end.width,feeding::portion));
            constexpr int seconds[]{60,6,15,22,40,50,90,120};
            int swallowed=0,quiet=0;
            double t=0;
            while(a.scene==Scene::Eat && t<seconds[index]+1) {
                if(a.rate()==30)++quiet;
                else assert(a.rate()==120);
                a.tick(1./hz,area,168,.07,-.22);t+=1./hz;
                if(a.scene!=Scene::Eat)break;
                auto m=a.frame().meal();
                if(t<=feeding::catchTime)assert(m.reach>=prev.reach-.00001f);
                assert(std::abs(m.reach-prev.reach)*hz<6);
                assert(std::abs(m.lift-prev.lift)*hz<3);
                assert(std::abs(m.bite-prev.bite)*hz<8);
                assert(m.bites>=swallowed && m.bites<=swallowed+1);
                swallowed=m.bites;
                prev=m;
            }
            assert(swallowed==feeding::bites(Food(index),1));
            if(seconds[index]>=15)assert(quiet>0);
            assert(std::abs(t-seconds[index])<1.01/hz && a.scene==Scene::Idle && a.rate()==30);
            assert(prev.amount<.002f && prev.reach<.002f && prev.size==0);
        }
    }
    puts("PASS: 30/60/90/120/144 Hz, no reach reversal, continuous release and recovery");
}

// Exercise actual layered windows on a private, non-interactive desktop.
// No pointer movement, changes to the user's settings or tray icons.
struct WindowTest {
    Garden garden{56};
    FoodTray tray;
    static constexpr int size=168;
    static LRESULT CALLBACK route(HWND h,UINT msg,WPARAM w,LPARAM l) {
        if(msg==FoodTray::event) {
            auto* app=reinterpret_cast<WindowTest*>(GetWindowLongPtrW(h,GWLP_USERDATA));
            app->tray.input(app->garden,UINT(w),l,size);
            app->tray.follow(h,app->garden,size);
            return 0;
        }
        return DefWindowProcW(h,msg,w,l);
    }
    void run() {
        auto instance=GetModuleHandleW(nullptr);
        WNDCLASSW wc{};wc.lpfnWndProc=route;wc.hInstance=instance;
        wc.lpszClassName=L"Garden.Test.Feeding";
        assert(RegisterClassW(&wc) && FoodTray::registerClass(instance));
        HWND h=CreateWindowExW(WS_EX_NOACTIVATE,wc.lpszClassName,L"",WS_POPUP,
                               0,0,size,size,nullptr,nullptr,instance,nullptr);
        assert(h);
        SetWindowLongPtrW(h,GWLP_USERDATA,reinterpret_cast<LONG_PTR>(this));
        garden.pet.roam=false;
        for(int i=0;i<7;++i) {
            garden.pet.x=i%2?-1920:-168;
            garden.pet.y=i%2?0:864;
            assert(tray.open(h,garden,area,size));
            HWND panel=FindWindowW(L"EmmaWoods.Pixel.FoodTray.v1",nullptr);
            RECT r{};assert(panel && GetWindowRect(panel,&r));
            assert(r.left>=area.left&&r.right<=area.right&&r.top>=area.top&&r.bottom<=area.bottom);
            float scale=(r.right-r.left)/float(feeding::panelWidth);
            auto tile=feeding::tileCenter(int(Food::Cake));
            LPARAM start=MAKELPARAM(int(tile.x*scale),int(tile.y*scale));
            if(i==4)SendMessageW(panel,WM_RBUTTONDOWN,0,start);
            else if(i==5)SendMessageW(panel,WM_LBUTTONDOWN,0,MAKELPARAM(int(330*scale),int(21*scale)));
            else {
                SendMessageW(panel,WM_LBUTTONDOWN,MK_LBUTTON,start);
                assert(garden.serving.selected && garden.serving.food==Food::Cake && GetCapture()==panel);
                LPARAM drop=MAKELPARAM(int(garden.pet.x)-r.left+84,garden.pet.y-r.top+70);
                if(i==2)ReleaseCapture();
                else if(i==6)SendMessageW(panel,WM_CANCELMODE,0,0);
                else SendMessageW(panel,WM_LBUTTONUP,0,i==0?start:i==1?drop:MAKELPARAM(-200,-200));
            }
            assert(!IsWindowVisible(panel) && GetCapture()!=panel);
            assert(garden.scene==(i<2?Scene::Eat:Scene::Withdraw));
            if(i==1)assert(closeEnough(garden.serving.dropX,.5f));
            if(i<2)assert(garden.serving.external);
            for(int j=0;j<910 && garden.scene!=Scene::Idle;++j) {
                garden.tick(.1,area,size,0,0);
                tray.follow(h,garden,size);
            }
            assert(!garden.serving.external && garden.scene==Scene::Idle);
        }
        DestroyWindow(h);
        puts("PASS: native tray, four edges, click, signed drag coordinates, lost capture, outside, right-click, X and cancel");
    }
};

void drinksAndPasses(){
    using namespace feeding;
    for(int n=1;n<=8;++n)for(int j=0;j<n;++j){
        Serving s{};
        s.food=Food::MilkTea;s.people=n;s.index=j;s.leftGuests=0xaa;
        const auto end=duration(s.food,n);
        assert(std::abs(end*n-60)<.001);
        int swallowed=0;
        float prev=0;
        for(int frame=0;frame<=int(end*60);++frame){
            const float t=frame/60.f;
            auto m=sample(s,t,true,false);
            assert(m.tilt==0 && m.bites>=swallowed && m.bites<=swallowed+1);
            assert(m.progress>=prev && m.progress<=1 && m.taken==m.bites);
            assert(std::abs(m.lift-sample(s,t-.016f,true,false).lift)<.04f);
            if(t>=2.6f && t<=end-1.7)assert(m.lift==1 && m.hold==1 && m.resting);
            if(n>1 && t<servedAt)assert(m.lift==0 && !m.bites);
            prev=m.progress;swallowed=m.bites;
            auto milk=s;milk.food=Food::Milk;
            assert(sample(milk,t,true,false).tilt==0);
        }
        assert(swallowed==bites(s.food,n));
        if(!j)continue;
        auto host=s;host.index=0;
        for(int frame=0;frame<=96;++frame){
            const float t=frame/60.f;
            const auto a=pass(host,j,t),b=pass(s,j,t);
            assert(closeEnough(a.width+b.width,1) && a.x*b.x<=0);
            if(t<=cutAt)assert(a.width==1 && b.width==0);
            if(t>=servedAt)assert(a.width==0 && b.width==1);
            const auto m=sample(s,t,true,false);
            assert(m.exchange*passDirection(s,j)<=0);
            assert(m.extend[1-j%2]==0);
        }
    }
    for(auto f:{Food::MilkTea,Food::IceCream,Food::Chicken}){
        Appearance a{f,0,1,0,bites(f)};
        const auto full=sprite(a).pixels;
        a.used=a.total/2;
        const auto half=sprite(a).pixels;
        a.used=a.total-1;
        assert(full!=half && half!=sprite(a).pixels);
    }
    puts("PASS: upright milk, continuous 60s tea, directional passes and visible portions");
}

void cakeDecorations(){
    using namespace feeding;
    std::set<std::array<unsigned,32*32>> shapes;
    for(int fruit=0;fruit<5;++fruit){
        const int recipe=fruit*25;
        auto shape=sprite({Food::Cake,recipe,1,0,1,Piece::Fruit}).pixels;
        if(fruit==cakeArt::Durian){
            // She should still be holding layers at the last bite, never a pod.
            assert(shape==sprite({Food::Cake,recipe,1,0,1,Piece::Bite}).pixels);
        }
        for(auto& color:shape)color=unsigned(color!=0);
        shapes.insert(shape);
        for(int people=1;people<=8;++people){
            Appearance serving{Food::Cake,recipe,people,0,bites(Food::Cake,people),
                               people==1?Piece::Whole:Piece::Portion};
            const auto& fruitArt=cakeArt::fruits[fruit];
            const auto decorated=[&](const Sprite& image){
                if(fruit==cakeArt::Durian){
                    // A narrow slice must still have distinct golden crêpes.
                    for(int x=0;x<Sprite::n;++x){
                        int layers=0;
                        for(int y=0;y<Sprite::n;++y){
                            const unsigned c=image.at(x,y)&0xffffff;
                            if(c==fruitArt.ink || c==fruitArt.shadow)++layers;
                        }
                        if(layers>=4)return true;
                    }
                    return false;
                }
                for(int y=0;y<14;++y)for(int x=0;x<32;++x)
                    if(image.at(x,y)==(0xff000000|fruitArt.ink))return true;
                return false;
            };
            for(int i=0;i<people;++i){
                serving.sector=i;
                assert(decorated(sprite(serving)));
            }
            serving.sector=0;
            const auto bare=sprite({Food::Cake,recipe,1,1,1}).pixels;
            for(int i=0;i<=serving.total;++i){
                serving.used=i;
                const auto& img=sprite(serving);
                const bool empty=people==1?img.pixels==bare:
                    std::none_of(img.pixels.begin(),img.pixels.end(),[](unsigned p){return p!=0;});
                assert(empty==(i==serving.total));
            }
        }
    }
    // The five forkfuls should be distinct even without colour.
    assert(shapes.size()==5);
    puts("PASS: five distinct forkfuls, fruit and crepe slices for 1-8 people, empty plates");
}

void portions() {
    using namespace feeding;
    static_assert(bites(Food::Pizza)%pizzaSlices==0);
    int previousArea=1025;
    for(int removed=1;removed<=pizzaSlices;++removed){
        const auto& art=sprite({Food::Pizza,0,pizzaSlices,removed,pizzaSlices,Piece::Platter});
        const auto empty=sprite({Food::Pizza,0,1,1,1}).pixels;
        int covered=0;
        for(size_t i=0;i<empty.size();++i)covered+=art.pixels[i]!=empty[i];
        assert(covered<previousArea && (covered==0)==(removed==pizzaSlices));
        previousArea=covered;
    }
    for(int n=1;n<=8;++n)for(int f=0;f<int(Food::Count);++f){
        Serving s{};
        s.food=Food(f);s.people=n;s.index=n-1;
        double end=duration(s.food,n);
        assert(end>=3.5);
        if(s.food==Food::Cake)assert(std::abs(end*n-90)<.001);
        if(s.food==Food::Pizza)assert(std::abs(end*n-120)<.001);
        int swallowed=0;
        for(double t=0;t<=end;t+=.19){
            auto m=sample(s,float(t),true,false);
            assert(m.bites>=swallowed && m.bites<=swallowed+1 && m.bites<=m.taken);
            swallowed=m.bites;
        }
        assert(swallowed==bites(s.food,n));
    }
    std::set<std::array<unsigned,32*32>> cakes;
    for(int i=0;i<125;++i) cakes.insert(sprite(Food::Cake,false,i).pixels);
    assert(cakes.size()==125);
    for(auto f:{Food::Pizza,Food::Cake}){
        std::set<std::array<unsigned,32*32>> cuts;
        for(int n=2;n<=8;++n){
            cuts.insert(sprite(f,false,0,n).pixels);
            Serving host{};
            host.food=f;host.people=n;host.leftGuests=0xAA;
            for(int i=1;i<n;++i){
                Serving guest=host;guest.index=i;
                assert(pass(host,i,.87f).width==1 && !pass(guest,i,.87f).width);
                assert(!pass(host,i,1.55f).width && pass(guest,i,1.55f).width==1);
                for(int frame=0;frame<94;++frame){
                    auto a=pass(host,i,frame/60.f),b=pass(guest,i,frame/60.f);
                    assert(a.x*b.x<=0 && a.width+b.width<=1.001f);
                }
            }
            // Each slice has its own silhouette and the last mouthful
            // leaves only the separately rendered plate.
            std::set<std::array<unsigned,32*32>> pieces;
            Appearance piece{f,0,n,0,bites(f,n),Piece::Portion};
            for(int i=0;i<n;++i){
                piece.sector=i;
                pieces.insert(sprite(piece).pixels);
            }
            assert(pieces.size()==size_t(n));
            piece.sector=0;
            int previous=1025;
            for(;piece.used<=piece.total;++piece.used){
                const auto& pixels=sprite(piece).pixels;
                int covered=int(std::count_if(pixels.begin(),pixels.end(),[](unsigned p){return p!=0;}));
                assert(covered<=previous && (covered==0)==(piece.used==piece.total));
                previous=covered;
            }
        }
        assert(cuts.size()==7);
    }
    Garden a(91);
    a.pet.roam=false;
    a.focused=true;a.play(Scene::Read);
    for(int i=0;i<100;++i)a.tick(.1,area,168,0,0);
    assert(a.frame().studying && solve(a.frame()).seat==1 && a.rate()==30);
    a.focused=false;
    a.serving={};a.serving.food=Food::Cake;a.play(Scene::Present);
    for(int i=0;i<100;++i)a.tick(.1,area,168,0,0);
    assert(a.scene==Scene::Present && a.rate()==30 && !a.frame().meal().bites);
    a.play(Scene::Accept);
    for(int i=0;i<25;++i){
        a.tick(.1,area,168,0,0);
        assert(!a.frame().meal().bites);
    }
    assert(a.scene==Scene::Idle);
    puts("PASS: 125 recipe images, 1-8 portions, focus pose and gift without swallow events");
}

void trajectory() {
    using namespace Gdiplus;
    // Joint positions do not depend on the colour atlas. Use neutral
    // texels and the actual depth renderer to measure post-IK positions.
    std::vector<unsigned> neutral(std::max({Model::wilisWidth*Model::wilisHeight,
        Model::qingWidth*Model::qingHeight,Model::tulipWidth*Model::tulipHeight}),0xff998877);
    Bitmap src(L"resources/garden/emma.png");
    Model model;model.init(src);model.detailMap=neutral.data();
    PixelArt art;art.begin(168);
    const int n=art.resolution();
    Bitmap target(n,n,PixelFormat32bppPARGB);Graphics g(&target);
    for(int test=0;test<costumeCount+3;++test) {
        const int skin=test%costumeCount;
        art.skin=costumes[skin];
        Garden a(283);
        a.pet.roam=false;
        a.perform(skin%2?Scene::Run:Scene::Wave,area,168);
        a.pet.pose.age=.76;
        auto draw=[&]() {
            auto f=a.frame();
            model.draw(g,solve(f),f,float(n),art.source.data(),{},&art);
        };
        draw();
        const auto item=test==costumeCount?Food::MilkTea:test==costumeCount+1?Food::Chicken:
                        test==costumeCount+2?Food::IceCream:skin==4?Food::Milk:Food::Strawberry;
        assert(a.offer());a.select(item);
        if(item==Food::IceCream){
            a.serving.people=4;a.serving.index=3;a.serving.leftGuests=0xA;
        }
        float peak=0,accel=0;int peakAt=0,accelAt=0;
        V speed[2]{};
        for(int frame=0;frame<=300;++frame) {
            V prev[]{model.grip[0],model.grip[1]};
            if(frame==66)assert(a.feed(.47f,.34f,.15f));
            else if(frame)a.tick(1./60,area,168,frame<40?.31:-.03,-.16);
            draw();
            for(int j=0;j<2;++j) {
                V delta=(model.grip[j]-prev[j])*(168.f/canvas);
                assert(std::isfinite(delta.length()));
                if(frame==0||frame==66)assert(delta.length()<.01f);
                if(delta.length()>peak){peak=delta.length();peakAt=frame;}
                const float change=(delta-speed[j]).length();
                if(change>accel){accel=change;accelAt=frame;}
                speed[j]=delta;
            }
        }
        std::printf("Skin %d food %d at 60Hz: max grip step %.2f px @ %d, max change %.2f px/frame @ %d\n",
                    skin,int(item),peak,peakAt,accel,accelAt);
        std::fflush(stdout);
        assert(peak<7 && accel<1.1f);
        // A touch can interrupt a seated meal at the top of the fork arc.
        // Entering the next pose must not pop either wrist into neutral.
        model.live=true;
        a.serving={};a.serving.food=Food::Cake;
        a.play(Scene::Eat);a.pet.pose.age=7.4;
        draw();
        auto left=model.grip[0],right=model.grip[1];
        a.play(Scene::Nod);
        draw();
        assert((model.grip[0]-left).length()<.1f && (model.grip[1]-right).length()<.1f);
        for(int j=0;j<26;++j){
            left=model.grip[0];right=model.grip[1];
            a.tick(1./60,area,168,0,0);draw();
            assert(std::max((model.grip[0]-left).length(),(model.grip[1]-right).length())*168/canvas<7);
        }
        model.live=false;
    }
}

void frames() {
    using namespace Gdiplus;
    Painter artist(L"resources/garden/emma.png");
    assert(artist.ready());
    artist.pixelStyle(true);
    std::vector<double> times;
    for(int i=0;i<costumeCount;++i) {
        artist.costume(costumes[i]);
        for(int n:{168,420}) {
            std::vector<unsigned> pixels(n*n);
            Bitmap image(n,n,n*4,PixelFormat32bppPARGB,reinterpret_cast<BYTE*>(pixels.data()));
            Graphics graphics(&image);
            graphics.ScaleTransform(float(n)/canvas,float(n)/canvas);
            for(int j=0;j<int(std::size(treats));++j) {
                Garden a(736);
                auto draw=[&]{
                    auto start=std::chrono::steady_clock::now();
                    artist.draw(graphics,a.frame(),pixels.data());
                    if(n==168)times.push_back(std::chrono::duration<double,std::milli>(
                        std::chrono::steady_clock::now()-start).count());
                    for(int k=0;k<n;++k)
                        assert(!(pixels[k]|pixels[k*n]|pixels[k*n+n-1]|pixels[(n-1)*n+k]));
                };
                if(j==0){
                    a.serving.food=Food::Cake;
                    a.play(Scene::Present);
                    a.pet.pose.age=.71;
                    draw();
                    assert(artist.contact(.494f,.41f)!=3);
                    a.pet.pose.age=2;
                    draw();
                    assert(artist.contact(.494f,.41f)==3);
                    assert(artist.contact(.5f,.24f)==1 && artist.contact(.5f,.14f)==0);
                    a.play(Scene::Accept);
                    a.pet.pose.age=.65;
                    draw();
                    assert(artist.contact(.494f,.41f)!=3);
                }
                a.play(j%2?Scene::Run:Scene::Wave);
                a.pet.pose.age=.92;draw();
                assert(a.offer());a.select(Food(j));draw();
                a.tick(.12,area,n,.06,-.22);
                assert(a.feed(.56f,.34f,.13f));
                for(float t:{.01f,.24f,.54f,.57f,.81f,1.21f,1.55f,2.06f,2.38f,2.95f,3.55f}) {
                    a.pet.pose.age=t;a.pet.pose.time=t+1;
                    draw();
                    if(t==.57f && n==420) {
                        int found=0;
                        const auto& icon=feeding::sprite(Food(j));
                        for(int y=148;y<192;++y)for(int x=187;x<229;++x) {
                            unsigned c=pixels[y*n+x];
                            if(c && std::find(icon.pixels.begin(),icon.pixels.end(),c)!=icon.pixels.end())++found;
                        }
                        assert(found>95);
                    }
                }
            }
        }
    }
    std::sort(times.begin(),times.end());
    std::printf("PASS: %d costumes x 8 foods x 2 sizes, handoff and bounds; 168px CPU render median %.2f ms, p95 %.2f ms\n",
                costumeCount,times[times.size()/2],times[times.size()*95/100]);
}
}
int main(int argc,char** argv) {
    _set_abort_behavior(0,_WRITE_ABORT_MSG|_CALL_REPORTFAULT);
    _set_error_mode(_OUT_TO_STDERR);
    HDESK desktop=nullptr;
    if(argc>1 && std::strcmp(argv[1],"--windows")==0) {
        wchar_t name[80];
        swprintf_s(name,L"Garden.Feeding.Test.%lu",GetCurrentProcessId());
        desktop=CreateDesktopW(name,nullptr,nullptr,0,GENERIC_ALL,nullptr);
        assert(desktop && SetThreadDesktop(desktop));
    } else {interaction();continuity();portions();drinksAndPasses();cakeDecorations();}
    Gdiplus::GdiplusStartupInput input;
    ULONG_PTR token;
    assert(Gdiplus::GdiplusStartup(&token,&input,nullptr)==Gdiplus::Ok);
    if(desktop)WindowTest{}.run();
    else {
        trajectory();
        if(argc==1)frames();
    }
    Gdiplus::GdiplusShutdown(token);
}
