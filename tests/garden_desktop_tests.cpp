// Native integration on a private desktop. Route only the menu selection
// and mouse device through scripted values. No tray icons or user profiles.
#define GARDENER_PIXEL
#include <windows.h>
#include <shellapi.h>
#include <psapi.h>
#include <cassert>
#include <atomic>
#include <thread>
#include <cstdio>
#include <algorithm>
#include <vector>
#include "../src/desktop.h"
namespace {
std::atomic<UINT> selection{};
std::atomic<bool> held{};
std::atomic<long> mouseX{},mouseY{};
POINT testPosition(){return {mouseX.load(),mouseY.load()};}
BOOL testPopup(HMENU menu,UINT,int,int,int,HWND,LPCRECT){
    UINT id=selection.exchange(0);
    assert(id && !(GetMenuState(menu,id,MF_BYCOMMAND)&MF_GRAYED));
    return int(id);
}
SHORT testKey(int key){return key==VK_LBUTTON && held?SHORT(-32768):0;}
BOOL testTray(DWORD,PNOTIFYICONDATAW){return TRUE;}
std::atomic<bool> captureFrames{};
thread_local std::vector<double> stamps;
BOOL presentFrame(HWND h,HDC dc,POINT* pos,SIZE* size,HDC source,POINT* p,COLORREF c,BLENDFUNCTION* blend,DWORD flags){
    if(captureFrames && size->cx==168 && size->cy==168)stamps.push_back(secondsNow());
    return UpdateLayeredWindow(h,dc,pos,size,source,p,c,blend,flags);
}
}
#define TrackPopupMenu testPopup
#define Shell_NotifyIconW testTray
#define GetAsyncKeyState testKey
#define cursor() testPosition()
#define UpdateLayeredWindow presentFrame
#include "../src/garden/garden_main.cpp"
#undef cursor
#undef UpdateLayeredWindow
#undef TrackPopupMenu
#undef Shell_NotifyIconW
#undef GetAsyncKeyState
using namespace garden;

static void choose(HWND w,UINT id){
    selection=id;
    SendMessageW(w,WM_RBUTTONUP,0,0);
    assert(!selection);
}
static void click(HWND panel,int x,int y){
    RECT r{};assert(GetWindowRect(panel,&r));
    auto pt=MAKELPARAM(MulDiv(x,r.right-r.left,352),MulDiv(y,r.bottom-r.top,282));
    held=true;
    SendMessageW(panel,WM_LBUTTONDOWN,MK_LBUTTON,pt);
    SendMessageW(panel,WM_LBUTTONUP,0,pt);
    held=false;
}
static double cpu(){
    FILETIME created,end,k,u;assert(GetProcessTimes(GetCurrentProcess(),&created,&end,&k,&u));
    return (double(k.dwLowDateTime)+u.dwLowDateTime+(double(k.dwHighDateTime)+u.dwHighDateTime)*4294967296.)/1.e7;
}
int main(int argc,char** argv){
    _set_error_mode(_OUT_TO_STDERR);_set_abort_behavior(0,_WRITE_ABORT_MSG|_CALL_REPORTFAULT);
    auto name=std::wstring(L"Garden.Session.Test.")+std::to_wstring(GetCurrentProcessId());
    auto desktop=CreateDesktopW(name.c_str(),nullptr,nullptr,0,GENERIC_ALL,nullptr);
    assert(desktop && SetThreadDesktop(desktop));
    int count=argc>1?std::atoi(argv[1]):2;
    assert(count>0 && count<=8);
    auto instance=GetModuleHandleW(nullptr);
    Gdiplus::GdiplusStartupInput input;
    ULONG_PTR token{};assert(Gdiplus::GdiplusStartup(&token,&input,nullptr)==Gdiplus::Ok);
    assert(App::registerClass(instance));
    wchar_t temp[MAX_PATH];GetTempPathW(MAX_PATH,temp);
    std::wstring root=std::wstring(temp)+name;
    assert(CreateDirectoryW(root.c_str(),nullptr));
    MSG msg{};PeekMessageW(&msg,nullptr,0,0,PM_NOREMOVE);
    DWORD owner=GetCurrentThreadId();
    HWND windows[8]{};
    std::thread threads[8];
    std::vector<double> frames[8];
    {
#ifndef BASELINE
        companion::Dispatch dispatch;
        assert(dispatch.open(root)==companion::Load::Fresh);
#endif
        for(int i=0;i<count;++i){
#ifndef BASELINE
            dispatch.ports[i].reset(owner);
#endif
            threads[i]=std::thread([&,i]{
                assert(SetThreadDesktop(desktop));
                Preferences s;
                s.directory=root+L"\\Role"+std::to_wstring(i);
                s.costume=0;s.roam=false;s.pinned=true;s.x=10+i*175;s.y=450;
                App app(i);
#ifndef BASELINE
                app.attach(dispatch.ports[i]);
#endif
                assert(app.run(instance,s,owner)==0);
                frames[i]=stamps;
                assert(PostThreadMessageW(owner,finished,i,0));
            });
        }
        int ready=0,done=0;
        auto drive=[&](int ms){
            auto end=GetTickCount64()+ms;
            do{
                while(PeekMessageW(&msg,nullptr,0,0,PM_REMOVE)){
                    int i=int(msg.wParam);
                    if(msg.message==joined){
                        ++ready;windows[i]=reinterpret_cast<HWND>(msg.lParam);
#ifndef BASELINE
                        dispatch.join(i,windows[i]);dispatch.pump();
#endif
                    }else if(msg.message==finished){
                        ++done;
#ifndef BASELINE
                        dispatch.leave(i);
#endif
                    }
#ifndef BASELINE
                    else if(msg.message==companion::incoming || msg.message==WM_TIMER)dispatch.pump();
#endif
                    else DispatchMessageW(&msg);
                }
                Sleep(4);
            }while(GetTickCount64()<end);
        };
        for(int i=0;i<150 && ready<count;++i)drive(100);
        assert(ready==count);drive(550);
        if(argc>1){
            captureFrames=true;
            const double start=cpu(),wall=secondsNow();
            drive(4200);
            captureFrames=false;
            PROCESS_MEMORY_COUNTERS_EX info{};info.cb=sizeof(info);
            assert(GetProcessMemoryInfo(GetCurrentProcess(),reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&info),sizeof(info)));
            printf("%d pets idle, %.2f MiB private, %.2f logical CPUs, ",count,info.PrivateUsage/1048576.,(cpu()-start)/(secondsNow()-wall));
        }
#ifndef BASELINE
        else {
            auto inspect=[&](){return dispatch.ports[0].view->state;};
            choose(windows[0],Feed);
            auto panel=FindWindowW(L"EmmaWoods.Pixel.FoodTray.v1",nullptr);
            assert(panel && IsWindowVisible(panel));
            click(panel,255,20);click(panel,133,68);click(panel,180,250);drive(650);
            assert(!IsWindowVisible(panel));
            choose(windows[0],Hide);drive(3600);
            assert(inspect()->satiety==62 && !inspect()->totalMeals);
            SendMessageW(windows[0],restore,0,0);drive(4000);
            assert(inspect()->satiety==65 && inspect()->totalMeals==1 && inspect()->xp==12);
            choose(windows[1],Diary);
            HWND book=FindWindowW(L"EmmaWoods.Pixel.Journal",nullptr);assert(book && IsWindowVisible(book));
            SendMessageW(book,WM_RBUTTONUP,0,0);
            choose(windows[0],Focus);drive(350);
            assert(dispatch.ports[1].view->reader==0);
            choose(windows[1],Focus);drive(350);
            assert(!dispatch.ports[0].view->remaining);
            RECT r{};GetWindowRect(windows[1],&r);
            mouseX=r.left+(r.right-r.left)/2;mouseY=r.top+(r.bottom-r.top)/7;
            held=true;SendMessageW(windows[1],WM_LBUTTONDOWN,MK_LBUTTON,0);
            drive(680);SendMessageW(windows[1],WM_LBUTTONUP,0,0);held=false;drive(200);
            assert(inspect()->totalTouches==1 && inspect()->xp==18);
            puts("PASS: two App windows, shared strawberry, hidden pause/resume, journal, focus, real head hit");
        }
#endif
        for(int i=0;i<count;++i)PostMessageW(windows[i],WM_CLOSE,0,0);
        for(int i=0;i<150 && done<count;++i)drive(100);
        assert(done==count);
        for(int i=0;i<count;++i)threads[i].join();
#ifndef BASELINE
        dispatch.close();
#endif
    }
    if(argc>1){
        std::vector<double> dt;
        for(const auto& list:frames)for(size_t j=1;j<list.size();++j)dt.push_back(1000*(list[j]-list[j-1]));
        assert(!dt.empty());std::sort(dt.begin(),dt.end());
        printf("%zu frames, median %.2f ms, p95 %.2f ms\n",dt.size(),dt[dt.size()/2],dt[dt.size()*95/100]);
    }
    for(int i=0;i<count;++i){
        auto dir=root+L"\\Role"+std::to_wstring(i);
        DeleteFileW((dir+L"\\settings.ini").c_str());RemoveDirectoryW(dir.c_str());
    }
    for(auto file:{L"\\companion.dat",L"\\companion.lock"})DeleteFileW((root+file).c_str());
    assert(RemoveDirectoryW(root.c_str()));
    Gdiplus::GdiplusShutdown(token);
}
