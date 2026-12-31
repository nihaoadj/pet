// Render the same layout, icons and hit targets as the layered popup.
#include "../src/garden/garden_main.cpp"
#include <cassert>

int main(){
    using namespace garden;
    using namespace garden::interaction;
    using namespace Gdiplus;
    GdiplusStartupInput input;ULONG_PTR token{};
    if(GdiplusStartup(&token,&input,nullptr)!=Ok)return 1;
    {
        Faces faces;
        auto portrait=[&](int i){return faces.get(i,roleIcons[i]);};
        for(int i=0;i<costumeCount;++i)assert(portrait(i));
        Info info;info.count=3;info.canFeed=info.readable=info.roam=info.top=true;
        info.days=47;info.unread=true;info.focusMinutes=12*60+35;
        companion::State state;state.level=L"12";state.xp=72;state.satiety=89;
        for(float scale:{1.f,1.25f,1.5f,2.f}){
            int w=int(std::ceil(width*scale)),h=int(std::ceil(height*scale));
            RECT work{-1440,-100,0,800};
            for(int x:{-1440,-840,-252})for(int y:{-100,200,548}){
                RECT pet{x,y,x+252,y+252};
                auto pt=beside(pet,work,w,h,6);
                assert(pt.x>=work.left && pt.y>=work.top && pt.x+w<=work.right && pt.y+h<=work.bottom);
                assert(pt.x>=pet.right || pt.x+w<=pet.left || pt.y>=pet.bottom || pt.y+h<=pet.top);
            }
        }
        for(auto entry:{Scene::Idle,Scene::IdolEntry,Scene::ChuqingEntry,Scene::NymphEntry,Scene::TulipEntry})for(int i=Main;i<Close;++i){
            info.entry=entry;
            auto view=layout(i,info,state);
            for(auto& b:view.items){
                assert(b.x>=0 && b.y>=0 && b.x+b.w<=width && b.y+b.h<=height);
                int k=view.hit(b.x+b.w/2.f,b.y+b.h/2.f);
                if(b.enabled)assert(k>=0 && &b==&view.items[k]);
            }
        }
        info.entry=Scene::Idle;
        const CLSID png={0x557cf406,0x1a04,0x11d3,{0x9a,0x73,0,0,0xf8,0x1e,0xf3,0x2e}};
        auto render=[&](const wchar_t* path,float scale,int cols,int dx,int dy,std::initializer_list<UINT> pages){
            int w=int(width*scale),h=int(height*scale),rows=int(pages.size())/cols;
            Bitmap board(cols*(w+dx)+dx,rows*(h+dy)+dy,PixelFormat32bppPARGB);
            Graphics bg(&board);bg.Clear(Color(0xffdce8e1));
            int j=0;
            for(auto page:pages){
                Bitmap tile(w,h,PixelFormat32bppPARGB);
                {
                    Graphics g(&tile);g.ScaleTransform(scale,scale);
                    Art(g).draw(layout(page,info,state),portrait);
                }
                bg.DrawImage(&tile,dx+j%cols*(w+dx),dy+j/cols*(h+dy));
                ++j;
            }
            return board.Save(path,&png)==Ok;
        };
        if(!render(L"build/gardener-interaction-pages.png",1,3,16,20,{Main,Closet,Daily,Study,Settings,Add}) ||
           !render(L"build/gardener-interaction.png",2,1,0,0,{Main}))return 2;
        info.skin=costumeIndex(int(Costume::Nymph));
        if(!render(L"build/gardener-wardrobe.png",1.5f,1,0,0,{Closet}) ||
           !render(L"build/gardener-wardrobe-125.png",1.25f,1,0,0,{Closet}) ||
           !render(L"build/gardener-wardrobe-200.png",2.f,1,0,0,{Closet}))return 2;
        info.skin=costumeIndex(int(Costume::Tulip));
        info.entry=info.scene=Scene::TulipEntry;
        for(auto page:{Closet,Add}){
            auto view=layout(page,info,state);
            for(int i=0;i<costumeCount;++i){
                assert(costumeIndex(int(costumes[i]))==i);
                const auto& tile=view.items.at(i);
                assert(tile.kind==Kind::Portrait && tile.art==i && tile.id==(page==Add?AddClassic:Classic)+i);
                auto selected=info;selected.skin=i;
                assert(tile.label==roleNames[i] && tile.label.find(L"园丁")==std::wstring::npos);
                assert(layout(Main,selected,state).heading==tile.label);
                assert(tile.chosen==(page==Closet && i==info.skin));
                assert(tile.w==76 && tile.h==76);
            }
            if constexpr(costumeCount%3==1){
                const auto& last=view.items.at(costumeCount-1);
                float y=last.y+last.h/2.f;
                assert(last.x==view.items.at(1).x && view.hit(134,y)==costumeCount-1);
                assert(view.hit(52,y)<0 && view.hit(216,y)<0);
            }
        }
        auto special=layout(Special,info,state);
        int replay=special.hit(126,124);
        assert(replay>=0 && special.items[replay].id==ReplayEntry && special.items[replay].label==L"采露献花");
        if(!render(L"build/gardener-tulip-menu.png",1.5f,3,16,16,{Closet,Special,Add}))return 2;
        info.entry=info.scene=Scene::Idle;
        info.skin=costumeIndex(int(Costume::Idol));info.days=1;info.unread=false;state.level=L"1";
        info.focusMinutes=0;assert(layout(Main,info,state).focusTime==L"0 分钟");
        info.focusMinutes=59;assert(layout(Main,info,state).focusTime==L"59 分钟");
        info.focusMinutes=60;assert(layout(Main,info,state).focusTime==L"1 小时 0 分");
        info.focusMinutes=95;
        if(!render(L"build/gardener-focus-total.png",1.5f,1,0,0,{Main}))return 2;
        info.entry=info.scene=Scene::IdolEntry;
        if(!render(L"build/gardener-idol-menu.png",1,3,16,20,{Main,Daily,Special}))return 2;
        info.entry=info.scene=Scene::Idle;
        info.skin=costumeIndex(int(Costume::Chuqing));info.count=1;info.days=1;info.unread=false;
        state.level=L"1";state.xp=26;state.satiety=84;
        info.focusMinutes=25;
        if(!render(L"build/gardener-settings.png",1.5f,2,12,12,{Main,Settings}))return 2;
        if(!render(L"build/gardener-data.png",1.5f,2,12,12,{Settings,Data}))return 2;
        {
            auto& u=info.update;
            u.phase=updates::Phase::Ready;u.next.code=updates::current+1;
            u.next.version=std::to_wstring(GARDEN_MAJOR)+L"."+std::to_wstring(GARDEN_MINOR)+
                           L"."+std::to_wstring(GARDEN_PATCH+1);
            u.next.notes[0]=L"优化园丁的挥手动作";u.next.notes[1]=L"改善同屏互动";
            auto main=layout(Main,info,state);
            assert(std::any_of(main.items.begin(),main.items.end(),[](const auto& item){return item.id==Settings && item.dot;}));
            Bitmap board(1260,512,PixelFormat32bppPARGB);
            Graphics g(&board);g.Clear(Color(0xffdce8e1));
            auto paint=[&](Layout view,int x,int y){
                Bitmap tile(402,view.page==News?newsHeight*3/2:462,PixelFormat32bppPARGB);
                { Graphics part(&tile);part.ScaleTransform(1.5f,1.5f);Art(part).draw(view,portrait); }
                g.DrawImage(&tile,x,y);
            };
            paint(layout(Updates,info,state),15,25);
            paint(layout(Restart,info,state),429,25);
            paint(greeting(false,updates::Feature::General,info.skin,u),843,54);
            paint(greeting(true,updates::Feature::General,info.skin,u),843,284);
            if(board.Save(L"build/gardener-updates.png",&png)!=Ok)return 2;
            auto confirm=layout(Restart,info,state);
            assert(confirm.items[confirm.hit(60,269)].id==InstallUpdate);
            assert(confirm.items[confirm.hit(205,269)].id==Close);
            assert(parentPage(Restart)==Updates && parentPage(Changes)==Data);
            for(auto flag:{&info.focus,&info.feeding,&info.interacting}){
                *flag=true;
                assert(layout(Restart,info,state).hit(60,269)==-1);
                assert(layout(Updates,info,state).hit(60,190)==-1);
                *flag=false;
            }
            for(auto kind:{updates::Feature::General,updates::Feature::Skin,updates::Feature::Action}){
                auto notice=greeting(false,kind,0,u),welcome=greeting(true,kind,0,u);
                assert(notice.items.front().id==Updates && notice.version==L"v"+u.next.version);
                assert(welcome.version==L"v" GARDEN_LABEL);
                assert(welcome.items.front().id==(kind==updates::Feature::Skin?Closet:
                    kind==updates::Feature::Action?Daily:Changes));
                assert(notice.items.back().id==Close && welcome.items.back().id==Close);
            }
            u={};
            assert(layout(Restart,info,state).hit(60,269)==-1);
        }
        state.lastMinutes=53;
        if(!render(L"build/gardener-focus-slider.png",1.5f,2,12,12,{Main,Study}))return 2;
        assert(minuteAt(-99)==1 && minuteAt(999)==180);
        for(int m=1;m<=180;++m)
            assert(minuteAt(float(trackLeft+((m-1)*(trackRight-trackLeft)+89)/179))==m);
        for(int count:{1,2,8}){
            info.count=count;
            info.update.next.code=updates::current+1;
            auto main=layout(Main,info,state);
            constexpr UINT foot[]{Add,Nap,Hide,RemoveRole,Settings};
            static_assert(std::size(foot)+1==std::size(footerEdges));
            for(int i=0;i<int(std::size(foot));++i){
                int hit=main.hit((footerEdges[i]+footerEdges[i+1])*.5f,284);
                if(!i && count==int(Roster::capacity))assert(hit<0);
                else assert(hit>=0 && main.items[hit].id==foot[i]);
            }
            for(int edge:footerEdges)assert(main.hit(float(edge),284)<0);
            int actions=0;
            for(auto& b:layout(Settings,info,state).items){
                assert(b.id!=Home);
                if(b.id==Updates){assert(b.dot && b.label==L"检查更新");actions|=1;}
                if(b.id==Data){assert(!b.dot);actions|=2;}
                if(b.id==RemoveRole)actions|=4;
            }
            assert(actions==(count>1?7:3));
            for(auto& b:layout(Data,info,state).items)assert(b.id!=Updates);
        }
        assert(parentPage(Updates)==Settings && parentPage(Data)==Settings);
        info.count=1;info.update={};
        info.tray=false;
        info.scene=Scene::Sleep;
        auto asleep=layout(Main,info,state);
        assert(asleep.hit(136,281)<0);
        int exitButton=asleep.hit(187,281);
        assert(exitButton>=0 && asleep.items[exitButton].id==RemoveRole);
        info.tray=true;
        if(!render(L"build/gardener-footer.png",1.5f,1,0,0,{Main}))return 2;
    }
    GdiplusShutdown(token);
    puts("PASS: interaction panel artwork, embedded portraits and control bounds");
}
