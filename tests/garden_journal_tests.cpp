#include "../src/pet.h"
#include "../src/garden/journal.h"
#include <cassert>
#include <cstdio>

using namespace garden::companion;
using namespace Gdiplus;
int main(int argc,char**){
    _set_error_mode(_OUT_TO_STDERR);
    HDESK desktop=nullptr;
    if(argc>1){
        auto name=std::wstring(L"Garden.Journal.Test.")+std::to_wstring(GetCurrentProcessId());
        desktop=CreateDesktopW(name.c_str(),nullptr,nullptr,0,GENERIC_ALL,nullptr);
        assert(desktop && SetThreadDesktop(desktop));
    }
    ULONG_PTR token{};GdiplusStartupInput init;
    assert(GdiplusStartup(&token,&init,nullptr)==Ok);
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
        assert(memory(s.days[0].entries.back()).find(L"芒果")!=std::wstring::npos);
        {
            Bitmap image(390,448,PixelFormat32bppPARGB);
            Graphics g(&image);
            Journal::draw(g,s,20818,p);
            CLSID png{0x557cf406,0x1a04,0x11d3,{0x9a,0x73,0x00,0x00,0xf8,0x1e,0xf3,0x2e}};
            assert(image.Save(L"build/garden-journal.png",&png)==Ok);
        }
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
                    SendMessageW(w,WM_LBUTTONUP,0,MAKELPARAM(54,202));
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
