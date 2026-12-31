#include "../src/pet.h"
#include "../src/garden/journal.h"
#include <cassert>
#include <cstdio>

using namespace garden::companion;
using namespace Gdiplus;
int main(int argc,char**){
    _set_error_mode(_OUT_TO_STDERR);
    const wchar_t* expected[]{L"艾玛·伍兹",L"PerVade.Emma",L"长夏永不凋落",L"异想Hello Kitty",
                              L"维丽斯",L"初晴",L"旧装扮",L"郁金香之梦"};
    for(int id=0;id<int(std::size(expected));++id)assert(std::wstring(outfit(id))==expected[id]);
    assert(std::wstring(outfit(-1))==L"旧装扮");
    HDESK desktop=nullptr;
    if(argc>1){
        auto name=std::wstring(L"Garden.Journal.Test.")+std::to_wstring(GetCurrentProcessId());
        desktop=CreateDesktopW(name.c_str(),nullptr,nullptr,0,GENERIC_ALL,nullptr);
        assert(desktop && SetThreadDesktop(desktop));
    }
    ULONG_PTR token{};GdiplusStartupInput init;
    assert(GdiplusStartup(&token,&init,nullptr)==Ok);
    {
        State s;Meals meals;
        s.remember(42,{Kind::Meal,0,0,{0}});
        auto order=meals.begin(s,garden::Food::MilkTea,0,1,{{1,0}});
        assert(meals.bite(s,order.id,1,1,42).completed);
        auto& entries=s.days.front().entries;
        assert(entries.size()==2 && memory(entries.back())==L"你喂我吃了糖果");
        assert(memory(entries.front())==L"你给我喝了奶茶");
    }
    {
        State s;s.firstDay=20772;s.level=L"27";s.xp=56;
        s.record(20816,Kind::Reunion,0);
        s.record(20818,Kind::Gift,2,int(garden::Food::Cake),47);
        s.touch(20818,0,1);s.focus(20818,0);
        Page p;p.next(s,20818,-1);
        assert(p.date==20816);
        s.touch(20818,1,0);assert(p.current(s,20818)->day==20816);
        p.next(s,20818,1);
        assert(p.date==20818);
        assert(itemName(s.days[0].entries.back())==L"芒果蛋糕");
        assert(!p.adjacent(s,20818,1));
        p.select(s,20818,230,247+summaryHeight);
        assert(p.row==3);
        p.select(s,20818,120,95+summaryHeight);
        assert(p.detail && p.detail->recipe==47);
        p.select(s,20818,195,16);
        assert(!p.detail && p.row==3);
        p.select(s,20818,196,16);
        assert(!p.detail && p.row==3);
        p.select(s,20818,22,54+summaryHeight);
        assert(p.date==20816 && !p.row);
        p.select(s,20818,133,54+summaryHeight);
        assert(p.date==20816);
        p.select(s,20818,132,246+summaryHeight);
        assert(!p.date && !p.row);
        auto preview=[&](Page pg,const wchar_t* path,float zoom){
            Bitmap image(int(Journal::width*zoom),int(Journal::height*zoom),PixelFormat32bppPARGB);
            Graphics g(&image);
            g.ScaleTransform(zoom,zoom);
            Journal::draw(g,s,20818,pg);
            CLSID png{0x557cf406,0x1a04,0x11d3,{0x9a,0x73,0x00,0x00,0xf8,0x1e,0xf3,0x2e}};
            assert(image.Save(path,&png)==Ok);
        };
        preview(p,L"build/garden-journal.png",1.5f);
        p.detail=s.days.front().entries.back();
        preview(p,L"build/garden-journal-detail.png",1.f);
        auto group=p;
        group.detail->kind=Kind::Meal;
        group.detail->costumes={1,3,2,7,5,0,4,1};
        group.detail->count=2;
        preview(group,L"build/garden-journal-group.png",1.5f);
        if(desktop){
            HWND owner=CreateWindowW(L"STATIC",L"",WS_POPUP,0,0,100,100,nullptr,nullptr,nullptr,nullptr);
            assert(owner);
            {
                Journal j;
                auto state=std::make_shared<State>(s);
                DWORD objects=0;
                for(int i=0;i<=50;++i){
                    j.open(owner,state,20818,{0,0,1280,720},650,670);
                    assert(j.visible());
                    auto w=FindWindowW(L"EmmaWoods.Pixel.Journal",nullptr);
                    assert(w && IsWindowVisible(w));
                    RECT r{};assert(GetWindowRect(w,&r));
                    assert(r.right-r.left==MulDiv(Journal::width,GetDpiForWindow(owner),96));
                    assert(r.bottom-r.top==int(std::ceil(Journal::height*GetDpiForWindow(owner)/96.f)));
                    auto turns=j.pageTurns();
                    SendMessageW(w,WM_MOUSEWHEEL,MAKEWPARAM(0,-WHEEL_DELTA),0);
                    assert(j.pageTurns()==turns+1);
                    SendMessageW(w,WM_LBUTTONUP,0,MAKELPARAM(22,MulDiv(55+summaryHeight,GetDpiForWindow(owner),96)));
                    assert(j.pageTurns()==turns+2);
                    j.update(std::make_shared<State>(s),20818);
                    j.close();assert(!j.visible());
                    if(!i)objects=GetGuiResources(GetCurrentProcess(),GR_GDIOBJECTS);
                }
                assert(GetGuiResources(GetCurrentProcess(),GR_GDIOBJECTS)<=objects+2);
            }
            DestroyWindow(owner);
        }
    }
    GdiplusShutdown(token);
    puts("PASS: journal calendar navigation, facts, layout and resource lifetime");
}
