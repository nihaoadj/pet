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
        for(int i=0;i<characterCount;++i)assert(portrait(i));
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
        assert(parentPage(Stage)==Main && parentPage(Playroom)==Main);
        for(bool custom:{false,true}){
            info.custom=custom;
            for(auto id:{Playroom,Stage}){
                auto has=[id](const Layout& view){
                    return std::any_of(view.items.begin(),view.items.end(),[id](const auto& b){return b.id==id;});
                };
                assert(has(layout(Main,info,state))==!custom && !has(layout(Daily,info,state)));
            }
            auto games=layout(Playroom,info,state);
            assert((games.hit(100,120)>=0)==!custom);
        }
        info.custom=false;
        assert(layout(Stage,info,state).hit(120,160)<0);
        assert(layout(Stage,info,state).hit(120,242)<0);
        info.familyPartner=L"厂长";
        const auto family=layout(Stage,info,state);
        assert(family.items.at(family.hit(120,242)).id==FamilyHug && family.hit(120,160)<0);
        info.familyBusy=true;assert(layout(Stage,info,state).hit(120,242)<0);info.familyBusy=false;
        assert(layout(Playroom,info,state).hit(120,250)<0);
        info.partner=L"初晴";
        assert(layout(Stage,info,state).hit(120,160)>=0);
        const auto games=layout(Playroom,info,state);
        for(int i=0;i<3;++i)
            assert(games.items.at(games.hit(120,float(117+50*i))).id==TossBall+i);
        assert(games.hit(120,250)<0);
        const CLSID png={0x557cf406,0x1a04,0x11d3,{0x9a,0x73,0,0,0xf8,0x1e,0xf3,0x2e}};
        {
            const auto hello=dialogue::timeOfDay(20);
            auto drawChat=[&](Bitmap& board,const Layout& page,int hot=-1){
                Graphics g(&board);
                g.ScaleTransform(2.f,2.f);
                Art(g).draw(page,portrait,hot);
            };
            Bitmap strip(width*2,chatHeight*6+32,PixelFormat32bppPARGB);
            Graphics bg(&strip);bg.Clear(Color(0xffdce8e1));
            for(int i=0;i<3;++i){
                Bitmap tile(width*2,chatHeight*2,PixelFormat32bppPARGB);
                auto view=i==0?chatPage(hello):i==1?chatPage(hello,&hello.second):
                    chatPage(dialogue::checkIn(dialogue::Feeling::Tired));
                for(auto& b:view.items){
                    auto hit=view.hit(b.x+b.w/2.f,b.y+b.h/2.f);
                    assert(b.y+b.h<=chatHeight && hit>=0 && &view.items[hit]==&b);
                }
                drawChat(tile,view,i==0?1:-1);
                if(!i && tile.Save(L"build/gardener-chat.png",&png)!=Ok)return 2;
                bg.DrawImage(&tile,0,i*(chatHeight*2+16));
            }
            if(strip.Save(L"build/gardener-chat-follow.png",&png)!=Ok)return 2;
        }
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
        if(!render(L"build/gardener-play-menu.png",1.5f,3,14,16,{Main,Playroom,Stage}))return 2;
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
            const int count=page==Add?characterCount:costumeCount;
            for(int i=0;i<count;++i){
                assert(characterIndex(int(characterAt(i)))==i);
                const auto& tile=view.items.at(i);
                assert(tile.kind==Kind::Portrait && tile.art==i && tile.id==(page==Add?AddClassic:Classic)+i);
                auto selected=info;selected.skin=i;
                assert(tile.label==characterName(i) && tile.label.find(L"园丁")==std::wstring::npos);
                assert(layout(Main,selected,state).heading==tile.label);
                assert(tile.chosen==(page==Closet && i==info.skin));
                assert(tile.w==76 && tile.h==76);
            }
            if(count%3==1){
                const auto& last=view.items.at(count-1);
                float y=last.y+last.h/2.f;
                assert(last.x==view.items.at(1).x && view.hit(134,y)==count-1);
                assert(view.hit(52,y)<0 && view.hit(216,y)<0);
            }else if(count%3==2){
                const auto& left=view.items.at(count-2);
                const auto& right=view.items.at(count-1);
                float y=right.y+right.h/2.f;
                assert(left.x==width-right.x-right.w && view.hit(134,y)<0);
                assert(view.hit(93,y)==count-2 && view.hit(175,y)==count-1);
            }
            assert(std::count_if(view.items.begin(),view.items.end(),[](const Button& b){return b.id==AddLeo;})
                   ==(page==Add?1:0));
        }
        auto special=layout(Special,info,state);
        int replay=special.hit(126,124);
        assert(replay>=0 && special.items[replay].id==ReplayEntry && special.items[replay].label==L"采露献花");
        if(!render(L"build/gardener-tulip-menu.png",1.5f,3,16,16,{Closet,Special,Add}))return 2;
        info.entry=info.scene=Scene::Idle;
        info.skin=leoIndex;
        info.familyPartner=L"艾玛·伍兹";
        const auto leo=layout(Main,info,state);
        assert(leo.avatar==leoIndex && leo.level.empty() && leo.days.empty() && leo.focusTime.empty());
        for(auto page:{Main,Settings,Add}){
            auto view=layout(page,info,state);
            for(const auto& b:view.items){
                assert(b.id!=Talk && b.id!=Feed && b.id!=Closet && b.id!=Study && b.id!=Diary &&
                       b.id!=Care && b.id!=Social && b.id!=Stage && b.id!=Playroom && b.id!=Data);
                const int hit=view.hit(b.x+b.w*.5f,b.y+b.h*.5f);
                assert(hit>=0 && &b==&view.items[hit]);
            }
        }
        assert(leo.items.at(leo.hit(120,110)).id==LeoNod && leo.items.at(leo.hit(120,152)).id==LeoWalk);
        assert(leo.items.at(leo.hit(120,194)).id==LeoIdle && leo.items.at(leo.hit(32,282)).id==Add);
        assert(leo.items.at(leo.hit(120,236)).id==FamilyHug);
        info.focus=true;assert(layout(Main,info,state).hit(120,236)<0);info.focus=false;
        if(!render(L"build/gardener-leo-menu.png",1.5f,3,14,16,{Add,Main,Settings}))return 2;
        info.familyPartner.clear();assert(layout(Main,info,state).hit(120,236)<0);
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
