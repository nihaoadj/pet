// Native integration on a private desktop. Route only the menu selection
// and mouse device through scripted values. No tray icons or user profiles.
#include <windows.h>
#include <shellapi.h>
#include <commdlg.h>
#include <psapi.h>
#include <tlhelp32.h>
#include <string>
#include <cassert>
#include <atomic>
#include <thread>
#include <cstdio>
#include <algorithm>
#include <vector>
#include "../src/desktop.h"
#include "garden_profile_cleanup.h"
namespace {
std::atomic<UINT> selection{},firstChoice{},checkedChoice{};
std::atomic<bool> held{};
std::atomic<long> mouseX{},mouseY{};
POINT testPosition(){return {mouseX.load(),mouseY.load()};}
BOOL testPopup(HMENU menu,UINT,int,int,int,HWND,LPCRECT){
    UINT id=selection.exchange(0);
    if(UINT base=firstChoice.exchange(0)){
        checkedChoice=0;
        for(UINT command=base;command<base+25;++command){
            UINT flags=GetMenuState(menu,command,MF_BYCOMMAND);
            if(flags!=UINT(-1) && (flags&MF_CHECKED))checkedChoice=command;
        }
    }
    assert(id && !(GetMenuState(menu,id,MF_BYCOMMAND)&MF_GRAYED));
    return int(id);
}
SHORT testKey(int key){return key==VK_LBUTTON && held?SHORT(-32768):0;}
BOOL testTray(DWORD,PNOTIFYICONDATAW){return TRUE;}
std::atomic<bool> captureFrames{};
std::atomic<int> saves{};
// Only the system file pickers and confirmation are scripted. Exercise
// native panel navigation, command routing and the actual locked profile.
std::wstring profileUnderTest;
BOOL chooseSave(OPENFILENAMEW* dialog){
    assert(!profileUnderTest.empty() && dialog->Flags&OFN_NOCHANGEDIR);
    auto name=profileUnderTest+L"\\sample.dat";
    if(dialog->lpstrInitialDir){
        assert(dialog->lpstrInitialDir==profileUnderTest+L"\\backups");
        name.clear();
        for(auto& f:std::filesystem::directory_iterator(dialog->lpstrInitialDir))
            if(f.path().filename().wstring().find(L"before-")==0)name=f.path();
        assert(!name.empty());
    }
    assert(!wcscpy_s(dialog->lpstrFile,dialog->nMaxFile,name.c_str()));
    return TRUE;
}
int confirmData(HWND owner,LPCWSTR body,LPCWSTR title,UINT flags){
    if(profileUnderTest.empty())return MessageBoxW(owner,body,title,flags);
    assert((flags&MB_YESNO)==MB_YESNO && flags&MB_DEFBUTTON2);
    return IDYES;
}
BOOL trackSave(LPCWSTR source,LPCWSTR dest,DWORD flags){
    BOOL ok=MoveFileExW(source,dest,flags);
    if(ok && dest && wcsstr(dest,L"companion.dat"))++saves;
    return ok;
}
int threadCount(){
    auto snapshot=CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD,0);
    THREADENTRY32 entry{};entry.dwSize=sizeof(entry);
    int count=0;
    assert(snapshot!=INVALID_HANDLE_VALUE && Thread32First(snapshot,&entry));
    do{if(entry.th32OwnerProcessID==GetCurrentProcessId())++count;}while(Thread32Next(snapshot,&entry));
    CloseHandle(snapshot);
    return count;
}
thread_local std::vector<double> stamps;
BOOL presentFrame(HWND h,HDC dc,POINT* pos,SIZE* size,HDC source,POINT* p,COLORREF c,BLENDFUNCTION* blend,DWORD flags){
    // Exclude the square food token and speech layers from the pet's frame times.
    if(captureFrames && size->cx==size->cy && !GetWindow(h,GW_OWNER))stamps.push_back(secondsNow());
    return UpdateLayeredWindow(h,dc,pos,size,source,p,c,blend,flags);
}
}
#define MoveFileExW trackSave
#ifndef BASELINE
// Exercise a successful welcome draw without changing the app clock.
#define GetTickCount64() GetCurrentProcessId()
#include "../src/garden/dispatch.h"
#undef GetTickCount64
#endif
#define TrackPopupMenu testPopup
#define GetSaveFileNameW chooseSave
#define GetOpenFileNameW chooseSave
#define MessageBoxW confirmData
#define Shell_NotifyIconW testTray
#define GetAsyncKeyState testKey
// A private desktop receives leave events for the real system pointer,
// even though the synthetic pointer is over a control.
#define TrackMouseEvent(evt) ((void)(evt),TRUE)
#define cursor() testPosition()
#define UpdateLayeredWindow presentFrame
#include "../src/garden/garden_main.cpp"
#undef MessageBoxW
#undef GetOpenFileNameW
#undef GetSaveFileNameW
#undef MoveFileExW
#undef cursor
#undef TrackMouseEvent
#undef UpdateLayeredWindow
#undef TrackPopupMenu
#undef Shell_NotifyIconW
#undef GetAsyncKeyState
using namespace garden;

static void choose(HWND w,UINT id){
    selection=id;
    SendMessageW(w,trayEvent,0,WM_RBUTTONUP);
    assert(!selection);
}
#ifndef BASELINE
static HWND openInteraction(HWND owner){
    SendMessageW(owner,WM_RBUTTONUP,0,0);
    HWND h=FindWindowW(interaction::Panel::name,nullptr);
    while(h && GetWindow(h,GW_OWNER)!=owner)h=FindWindowExW(nullptr,h,interaction::Panel::name,nullptr);
    assert(h && IsWindowVisible(h));
    return h;
}
static void tapInteraction(HWND panel,int x,int y){
    RECT r{};assert(GetWindowRect(panel,&r));
    auto pos=MAKELPARAM(MulDiv(x,r.right-r.left,interaction::width),MulDiv(y,r.bottom-r.top,interaction::height));
    SendMessageW(panel,WM_MOUSEMOVE,0,pos);
    SendMessageW(panel,WM_LBUTTONDOWN,MK_LBUTTON,pos);
    SendMessageW(panel,WM_LBUTTONUP,0,pos);
}
#endif
static void click(HWND panel,int x,int y){
    RECT r{};assert(GetWindowRect(panel,&r));
    auto pt=MAKELPARAM(MulDiv(x,r.right-r.left,352),MulDiv(y,r.bottom-r.top,282));
    mouseX=r.left+LOWORD(pt);mouseY=r.top+HIWORD(pt);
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
    const std::string mode=argc>2?argv[2]:"idle";
    int count=argc>1?std::atoi(argv[1]):2;
    assert(count>0 && count<=8);
    auto instance=GetModuleHandleW(nullptr);
    Gdiplus::GdiplusStartupInput input;
    ULONG_PTR token{};assert(Gdiplus::GdiplusStartup(&token,&input,nullptr)==Gdiplus::Ok);
    assert(App::registerClass(instance));
    wchar_t temp[MAX_PATH];GetTempPathW(MAX_PATH,temp);
    std::wstring root=std::wstring(temp)+name;
    assert(CreateDirectoryW(root.c_str(),nullptr));
    if(mode=="data")profileUnderTest=root;
    MSG msg{};PeekMessageW(&msg,nullptr,0,0,PM_NOREMOVE);
    DWORD owner=GetCurrentThreadId();
    HWND windows[8]{};
    std::thread threads[8];
    std::vector<double> frames[8];
    {
#ifndef BASELINE
        companion::Dispatch dispatch;
        auto updateChannel=std::make_shared<updates::Channel>();
        const bool fullPizza=mode=="full-pizza";
        const bool pizza=mode=="pizza" || fullPizza;
        const Food shared=pizza?Food::Pizza:mode=="share-cake"?Food::Cake:mode=="share-ice"?Food::IceCream:
                          mode=="share-chicken"?Food::Chicken:mode=="share-tea"?Food::MilkTea:Food::Count;
        const bool shareMeal=shared!=Food::Count;
        if(mode=="gift" || fullPizza){
            companion::Store store;
            companion::State initial;
            assert(store.open(root,initial)==companion::Load::Fresh);
            initial.firstDay=companion::clockPoint().day;
            initial.satiety=100;initial.favorites.set(47);
            if(fullPizza)initial.care=false;
            assert(store.save(initial));
        }
        assert(dispatch.open(root)==(mode=="gift" || fullPizza?companion::Load::Loaded:companion::Load::Fresh));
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
                if(mode=="tulip" && i==0)s.costume=int(Costume::Tulip);
                if(mode=="retired" && i==0)s.costume=6;
                app.attach(dispatch.ports[i],updateChannel);
#endif
                int result=app.run(instance,s,owner);
                assert(result==(mode=="exit-role" && i==0?2:0));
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
            int span=mode=="exit-role"?600:4200;
            if(mode=="sleep" || mode=="still" || mode=="hidden"){
                for(int i=0;i<count;++i)choose(windows[i],mode=="sleep"?UINT(Nap):
                    mode=="hidden"?UINT(Hide):Move+UINT(std::size(choices))-1);
                drive(950);
            }
#ifndef BASELINE
            if(mode=="showcase"){
                static_assert(updates::resolve("skin:Tulip").costume==7);
                static_assert(updates::resolve("action:Gift").scene==Scene::Gift);
                static_assert(updates::resolve("action:NymphSwing").costume==2);
                static_assert(!updates::resolve("action:Eat").enabled() && !updates::resolve("skin:Other").enabled());
                assert(count==1);
                auto ownerWindow=windows[0];
                auto guest=[](){return FindWindowW(L"STATIC",L"Gardener.UpdateVisitor");};
                auto bubble=[](){return FindWindowW(interaction::Panel::name,nullptr);};
                auto invite=[&](std::string_view tag){
                    {
                        std::lock_guard<std::mutex> guard(updateChannel->lock);
                        updateChannel->welcome=true;
                        updateChannel->feature=updates::resolve(tag).kind;
                        updateChannel->showcase=tag;
                        updateChannel->invited[0]=true;updateChannel->requests.clear();
                    }
                    SendMessageW(ownerWindow,updates::offer,0,0);drive(250);
                    std::lock_guard<std::mutex> guard(updateChannel->lock);
                    assert(updateChannel->requests.size()==1 && updateChannel->requests[0]==updates::Request::Seen);
                    assert(IsWindowVisible(bubble()));
                };
                RECT initial{},now{},vis{},overlap{};
                assert(GetWindowRect(ownerWindow,&initial));
                auto ids=dispatch.ports[0].view->ids;
                invite("skin:Nymph");
                assert(guest() && GetWindow(guest(),GW_OWNER)==ownerWindow);
                assert(GetWindowRect(guest(),&vis) && !IntersectRect(&overlap,&initial,&vis));
                assert(dispatch.ports[0].view->ids==ids && dispatch.costume(0)==int(Costume::Classic));
                drive(6200);
                assert(!guest() && !IsWindowVisible(bubble()));
                invite("action:Gift");
                assert(!guest() && !dispatch.ports[0].view->people[0].ready);
                drive(1700);
                RECT r{};assert(GetWindowRect(bubble(),&r));
                LPARAM tap=MAKELPARAM((r.right-r.left)/4,(r.bottom-r.top)*3/5);
                SendMessageW(bubble(),WM_LBUTTONDOWN,MK_LBUTTON,tap);
                SendMessageW(bubble(),WM_LBUTTONUP,0,tap);
                drive(1800);assert(!dispatch.ports[0].view->people[0].ready);
                drive(1800);assert(dispatch.ports[0].view->people[0].ready);
                invite("action:NymphSwing");
                assert(guest());
                drive(10200);
                assert(guest() && IsWindowVisible(bubble())); // Longer than a standard ten-second reminder.
                choose(ownerWindow,Hide);drive(300);
                assert(!guest() && !IsWindowVisible(bubble()));
                SendMessageW(ownerWindow,restore,0,0);drive(300);
                assert(GetWindowRect(ownerWindow,&now) && EqualRect(&initial,&now));
                assert(dispatch.ports[0].view->ids==ids && dispatch.costume(0)==int(Costume::Classic));
                assert(dispatch.ports[0].view->state->xp==0);
                puts("PASS: temporary visitor, release action, replay, dedicated actor, dismissal and unchanged roster");
            }
            if(mode=="updates"){
                assert(count==2);
                auto invite=[&](int i,bool gift){
                    {
                        std::lock_guard<std::mutex> guard(updateChannel->lock);
                        updateChannel->welcome=gift;updateChannel->feature=updates::Feature::Skin;
                        updateChannel->invited[i]=true;
                        updateChannel->requests.clear();
                    }
                    SendMessageW(windows[i],updates::offer,0,0);drive(110);
                    std::lock_guard<std::mutex> guard(updateChannel->lock);
                    assert(updateChannel->requests.size()==1);
                    return updateChannel->requests.front();
                };
                auto popup=[](){
                    auto h=FindWindowW(interaction::Panel::name,nullptr);
                    while(h && !IsWindowVisible(h))h=FindWindowExW(nullptr,h,interaction::Panel::name,nullptr);
                    return h;
                };
                choose(windows[0],Focus);drive(400);
                assert(dispatch.updateBusy() && invite(1,false)==updates::Request::Deferred && !popup());
                choose(windows[0],Focus);drive(4000);
                assert(!dispatch.updateBusy() && invite(1,false)==updates::Request::Seen);
                assert(popup() && GetWindow(popup(),GW_OWNER)==windows[1]);
                drive(10100);assert(!popup());
                assert(invite(0,true)==updates::Request::Seen);
                auto h=popup();RECT r{};assert(h && GetWindowRect(h,&r));
                auto point=MAKELPARAM((r.right-r.left)/4,(r.bottom-r.top)*3/5);
                SendMessageW(h,WM_LBUTTONDOWN,MK_LBUTTON,point);
                SendMessageW(h,WM_LBUTTONUP,0,point);drive(100);
                assert(popup() && GetWindowRect(popup(),&r) && r.bottom-r.top>r.right-r.left);
                SendMessageW(popup(),WM_CLOSE,0,0);
                puts("PASS: focus suppression, single speaker, ten-second dismissal and skin shortcut");
            }
            if(mode=="data"){
                assert(count==2);
                auto settings=openInteraction(windows[1]);
                tapInteraction(settings,234,282);
                tapInteraction(settings,214,212);
                {
                    std::lock_guard<std::mutex> guard(updateChannel->lock);
                    assert(updateChannel->requests.size()==1 && updateChannel->requests.front()==updates::Request::Check);
                    updateChannel->requests.clear();
                    updateChannel->state.phase=updates::Phase::Ready;
                    updateChannel->state.next.code=updates::current+1;
                    updateChannel->state.next.version=L"1.2.3";
                    updateChannel->state.next.notes[0]=L"更新预览";
                }
                tapInteraction(settings,24,24); // Updates -> Settings
                tapInteraction(settings,214,212);
                tapInteraction(settings,70,190); // Install -> confirmation, no install yet.
                tapInteraction(settings,200,269); // Later closes the card.
                assert(!IsWindowVisible(settings));
                {
                    std::lock_guard<std::mutex> guard(updateChannel->lock);
                    assert(updateChannel->requests.empty());
                }
                settings=openInteraction(windows[1]);
                tapInteraction(settings,234,282);
                tapInteraction(settings,214,212);
                tapInteraction(settings,70,190);
                tapInteraction(settings,24,24); // Back to Updates.
                tapInteraction(settings,70,190);
                tapInteraction(settings,70,269); // Explicitly confirm, mocked channel only.
                {
                    std::lock_guard<std::mutex> guard(updateChannel->lock);
                    assert(updateChannel->requests.size()==1 && updateChannel->requests.front()==updates::Request::Install);
                    updateChannel->requests.clear();
                }
                tapInteraction(settings,24,24);
                tapInteraction(settings,132,212);
                tapInteraction(settings,125,262); // Read this version's notes without a modal dialog.
                assert(IsWindowVisible(settings));
                tapInteraction(settings,24,24);
                tapInteraction(settings,72,95);
                drive(350);
                assert(std::filesystem::exists(root+L"\\sample.dat"));
                auto dataAction=[&](int who,int x,int y){
                    auto panel=openInteraction(windows[who]);
                    tapInteraction(panel,234,282);
                    tapInteraction(panel,132,212);
                    tapInteraction(panel,x,y);
                    drive(350);
                };
                puts("PASS: check, defer, back, confirm once, release notes and data access");
                dispatch.ports[0].send({companion::Action::Touch,0,0});
                drive(150);
                assert(dispatch.ports[1].view->state->xp==6);
                dataAction(1,196,95);
                assert(dispatch.ports[0].view->state->xp==0);
                dataAction(0,132,140);
                assert(dispatch.ports[1].view->state->xp==6 && dispatch.ports[0].view->revision==2);
                assert(DeleteFileW((root+L"\\sample.dat").c_str()));
                puts("PASS: secondary window export, shared import and undo from primary window");
            }
            if(mode=="touch"){
                assert(count==2);
                auto state=[&](){return dispatch.ports[0].view->state;};
                auto startPress=[&](int who,float x,float y,UINT message=WM_LBUTTONDOWN){
                    RECT box{};assert(GetWindowRect(windows[who],&box));
                    mouseX=box.left+int((box.right-box.left)*x);
                    mouseY=box.top+int((box.bottom-box.top)*y);
                    held=true;SendMessageW(windows[who],message,MK_LBUTTON,0);
                };
                auto releasePress=[&](int who,UINT message=WM_LBUTTONUP){
                    SendMessageW(windows[who],message,0,0);held=false;drive(130);
                };
                auto position=[&](int who){
                    RECT box{};assert(GetWindowRect(windows[who],&box));return box.left;
                };
                auto bubble=[&](int who){
                    HWND w=nullptr;
                    while((w=FindWindowExW(nullptr,w,L"STATIC",L"Gardener.Speech"))!=nullptr)
                        if(GetWindow(w,GW_OWNER)==windows[who] && IsWindowVisible(w))return true;
                    return false;
                };
                // Read the actual selected menu item on the window thread.
                // Returning to Idle after each probe keeps the next hit stable.
                auto checkedScene=[&](){
                    firstChoice=Move;
                    choose(windows[0],Move+23);
                    UINT cmd=checkedChoice.load();
                    assert(cmd>=Move && cmd<Move+std::size(choices));
                    drive(100);
                    return choices[cmd-Move].scene;
                };
                const int beforeTap=position(0);
                startPress(0,.50f,.50f);releasePress(0);
                drive(GetDoubleClickTime()+100);
                assert(position(0)==beforeTap);
                auto chosen=checkedScene();
                assert(chosen!=Scene::Still && chosen!=Scene::Idle && !state()->totalTouches);
                assert(chosen!=Scene::Run && chosen!=Scene::Walk);
                startPress(0,.50f,.50f);releasePress(0);
                startPress(0,.50f,.50f,WM_LBUTTONDBLCLK);releasePress(0);
                assert(checkedScene()==Scene::Jump);
                drive(GetDoubleClickTime()+100);
                assert(checkedScene()==Scene::Idle && !state()->totalTouches && position(0)==beforeTap);
                puts("PASS: center tap plays a menu action, double-click cancels the pending draw, no reward");
                // The first hand tap opens an invitation. Its prompt expires
                // with the hand. A successful answer gives a longer reply.
                startPress(0,.622f,.553f);releasePress(0);
                drive(GetDoubleClickTime()+120);assert(bubble(0) && !bubble(1));
                startPress(0,.656f,.302f);releasePress(0);drive(2200);
                assert(bubble(0) && !bubble(1) && !state()->totalTouches);
                startPress(0,.50f,.14f);drive(700);releasePress(0,WM_CANCELMODE);
                assert(!state()->totalTouches);
                auto sweep=[&](int who){
                    RECT oldRect{};assert(GetWindowRect(windows[who],&oldRect));
                    const int x=mouseX,y=mouseY;
                    for(int m:{5,42,220,-400,690,-125}){
                        mouseX=x+m;mouseY=y-m/2;
                        SendMessageW(windows[who],WM_MOUSEMOVE,MK_LBUTTON,0);drive(85);
                        RECT box{};assert(GetWindowRect(windows[who],&box));
                        assert(EqualRect(&box,&oldRect));
                    }
                };
                startPress(0,.50f,.14f);drive(650);sweep(0);
                releasePress(0,WM_CANCELMODE);drive(500);assert(!state()->totalTouches);
                auto fastDrag=[&](int who){
                    const int before=position(who);
                    startPress(who,.50f,.14f);mouseX+=24;
                    SendMessageW(windows[who],WM_MOUSEMOVE,MK_LBUTTON,0);drive(170);
                    assert(position(who)==before+24);
                    releasePress(who);drive(850);
                };
                fastDrag(0);assert(!state()->totalTouches);
                for(int i=0;i<4;++i){
                    int who=i%2;
                    const int left=position(who);
                    startPress(who,i==2?.622f:.5f,i==2?.55f:i==1?.24f:.14f);
                    mouseX+=4;drive(640);sweep(who);
                    releasePress(who);drive(450);assert(position(who)==left);
                    assert(state()->totalTouches==unsigned(i+1));
                    assert(state()->days.front().entries.front().detail==i%3);
                }
                assert(state()->xp==10);
                fastDrag(1);assert(state()->totalTouches==4 && state()->xp==10);
                puts("PASS: high five, long-press lock across both axes, cancel, immediate drag after release, two pets sharing 6/3/1");
                choose(windows[0],Feed);
                HWND panel=FindWindowW(L"EmmaWoods.Pixel.FoodTray.v1",nullptr);
                assert(panel && IsWindowVisible(panel));
                auto cell=feeding::tileCenter(int(Food::Strawberry));
                click(panel,cell.x,cell.y);drive(850);
                assert(!dispatch.ports[0].view->people[0].ready);
                startPress(0,.5f,.14f);drive(770);releasePress(0);
                startPress(0,.5f,.50f);releasePress(0);
                drive(4800);assert(state()->totalMeals==1 && state()->totalTouches==4);
                tapInteraction(openInteraction(windows[1]),185,191);drive(1250);
                auto book=FindWindowW(L"EmmaWoods.Pixel.Journal",nullptr);
                assert(book && IsWindowVisible(book));
                startPress(1,.5f,.49f);releasePress(1);drive(200);
                assert(IsWindowVisible(book) && state()->totalTouches==4);
                SendMessageW(book,WM_RBUTTONUP,0,0);drive(1250);
                puts("PASS: tapping or holding during the meal leaves it on schedule and tapping while reading keeps the diary open");
            }
            if(mode=="retired"){
                for(int i=0;i<count;++i){
                    const auto& p=dispatch.ports[i].view->people[i];
                    assert(p.costume==int(i?Costume::Classic:Costume::Idol));
                    wchar_t label[96]{};
                    GetWindowTextW(windows[i],label,96);
                    assert(wcsstr(label,i?L"艾玛·伍兹":L"PerVade.Emma"));
                }
                choose(windows[0],Chuqing);
                drive(350);
                assert(dispatch.ports[0].view->people[0].costume==int(Costume::Chuqing));
                puts("PASS: retired skin fallback, unaffected neighbour and wardrobe switch");
            }
            if(mode=="timer"){
                assert(count==1);
                selection=FocusCustom;
                PostMessageW(windows[0],trayEvent,0,WM_RBUTTONUP);
                drive(500);
                auto card=FindWindowW(interaction::Panel::name,nullptr);
                assert(card && IsWindowVisible(card) && !selection && !FindWindowW(L"#32770",L"陪我专注"));
                RECT rc{};assert(GetWindowRect(card,&rc));
                auto point=[&](int x){return MAKELPARAM(MulDiv(x,rc.right-rc.left,interaction::width),
                    MulDiv(207,rc.bottom-rc.top,interaction::height));};
                SendMessageW(card,WM_LBUTTONDOWN,MK_LBUTTON,point(180));
                SendMessageW(card,WM_MOUSEMOVE,MK_LBUTTON,point(308));
                SendMessageW(card,WM_MOUSEMOVE,MK_LBUTTON,point(-12));
                SendMessageW(card,WM_LBUTTONUP,0,point(-12));
                drive(250);
                assert(IsWindowVisible(card) && !dispatch.ports[0].view->session.id);
                tapInteraction(card,120,78);
                // During the first second the badge follows the sitter's
                // head. Compare the two rectangles once the stool is open.
                drive(1400);
                auto snapshot=[&](){return dispatch.ports[0].view;};
                auto badge=FindWindowW(L"EmmaWoods.Pixel.Clock",nullptr);
                assert(badge && IsWindowVisible(badge) && snapshot()->session.minutes==1);
                auto verifyHover=[&](){
                    RECT compact{},expanded{},restored{};
                    assert(GetWindowRect(badge,&compact));
                    float scale=GetDpiForWindow(windows[0])/96.f;
                    assert(compact.right-compact.left==int(std::ceil(study::Panel::compactWidth(60)*scale)));
                    assert(compact.bottom-compact.top==int(std::ceil(study::Panel::compactHeight*scale)));
                    SendMessageW(badge,WM_MOUSEMOVE,0,MAKELPARAM(10,10));
                    assert(GetWindowRect(badge,&expanded));
                    assert(expanded.left<=compact.left && expanded.right>=compact.right);
                    assert(expanded.top<compact.top && expanded.bottom>=compact.bottom);
                    SendMessageW(badge,WM_MOUSEMOVE,0,MAKELPARAM(12,int(48*scale)));
                    assert(GetWindowRect(badge,&restored) && EqualRect(&expanded,&restored));
                    SendMessageW(badge,WM_MOUSELEAVE,0,0);
                    assert(GetWindowRect(badge,&restored) && EqualRect(&compact,&restored));
                };
                verifyHover();
                auto tap=[&](int col){
                    SendMessageW(badge,WM_MOUSEMOVE,0,MAKELPARAM(10,10));
                    RECT box{};assert(GetWindowRect(badge,&box));
                    int w=box.right-box.left,h=box.bottom-box.top;
                    assert(h*3>w);
                    auto pt=MAKELPARAM((2*col+1)*w/6,h*3/4);
                    SendMessageW(badge,WM_LBUTTONDOWN,MK_LBUTTON,pt);
                    SendMessageW(badge,WM_LBUTTONUP,0,pt);drive(200);
                };
                tap(0);
                int sec=snapshot()->seconds();
                drive(1400);
                assert(snapshot()->session.paused && snapshot()->seconds()==sec);
                SendMessageW(badge,WM_MOUSELEAVE,0,0);verifyHover();
                tap(0);assert(!snapshot()->session.paused);
                SendMessageW(badge,WM_MOUSELEAVE,0,0);
                drive(60600);
                assert(snapshot()->state->totalFocus==1 && snapshot()->state->focusCarry==18);
                assert(snapshot()->state->days[0].entries.front().detail==1 && !snapshot()->remaining);
                verifyHover();
                tap(0);
                assert(snapshot()->session.rest && snapshot()->remaining>0);
                verifyHover();
                choose(windows[0],Focus);drive(300);
                assert(!snapshot()->remaining && snapshot()->state->totalFocus==1);
                puts("PASS: compact clock, hover, leave, custom minutes, pause, resume, finish, diary and rest");
            }
            if(mode=="focus"){
                choose(windows[0],Focus);drive(1300);
                assert(dispatch.ports[0].view->reader==0);
            }
            if(mode=="nymph"){
                for(int i=0;i<count;++i)choose(windows[i],Nymph);
                drive(500);
                for(int i=0;i<count;++i){
                    auto panel=openInteraction(windows[i]);
                    tapInteraction(panel,70,233);
                    tapInteraction(panel,215,75);
                    tapInteraction(panel,126,124);
                    assert(!IsWindowVisible(panel));
                }
                drive(520);
                for(int i=0;i<count;++i){
                    choose(windows[i],PlaySwing);
                    choose(windows[i],Classic);
                    choose(windows[i],Nymph);
                    auto panel=openInteraction(windows[i]);
                    tapInteraction(panel,70,233);
                    tapInteraction(panel,215,75);
                    tapInteraction(panel,126,i%2?212:169);
                    assert(!IsWindowVisible(panel));
                }
                drive(950);
            }
            if(mode=="tulip"){
                const int skin=int(Costume::Tulip);
                auto entering=[&](int i){
                    const auto& p=dispatch.ports[i].view->people[i];
                    return p.costume==skin && p.awake && !p.readable && !p.ready;
                };
                assert(entering(0)); // Restoring the skin starts the entry.
                if(count<int(Roster::capacity)){
                    auto card=openInteraction(windows[0]);
                    tapInteraction(card,32,283); // Add role
                    tapInteraction(card,195,252); // Empty space beside the last portrait.
                    assert(IsWindowVisible(card));
                    tapInteraction(card,134,257);
                    MSG add{};
                    assert(!IsWindowVisible(card) && PeekMessageW(&add,nullptr,addRole,addRole,PM_REMOVE));
                    assert(LOWORD(add.wParam)==skin && HIWORD(add.wParam)==100 &&
                           reinterpret_cast<HWND>(add.lParam)==windows[0]);
                }
                for(int i=0;i<count;++i){
                    choose(windows[i],Classic);
                    auto card=openInteraction(windows[i]);
                    tapInteraction(card,178,232); // Wardrobe
                    tapInteraction(card,195,252); // Empty space beside the last portrait.
                    assert(IsWindowVisible(card));
                    tapInteraction(card,134,257);
                    wchar_t label[96]{};
                    GetWindowTextW(windows[i],label,96);
                    assert(!IsWindowVisible(card) && wcsstr(label,L"郁金香之梦"));
                    auto file=root+L"\\Role"+std::to_wstring(i)+L"\\settings.ini";
                    assert(GetPrivateProfileIntW(L"Pet",L"Costume",-1,file.c_str())==skin);
                }
                drive(350);
                for(int i=0;i<count;++i){
                    assert(entering(i));
                    choose(windows[i],ReplayEntry);
                    choose(windows[i],Classic); // Interrupt and re-enter from the tray.
                    choose(windows[i],Tulip);
                    auto card=openInteraction(windows[i]);
                    tapInteraction(card,70,233);
                    tapInteraction(card,215,75);
                    tapInteraction(card,126,124);
                    assert(!IsWindowVisible(card));
                }
                drive(350);
                for(int i=0;i<count;++i)assert(entering(i));
                puts("PASS: Tulip startup, add request, wardrobe, saved skin and both replay menus");
            }
            if(mode=="chuqing"){
                // Real popup commands on this private desktop, with an
                // independent costume and action for each role.
                for(int i=0;i<count;++i) {
                    choose(windows[i],Chuqing);
                    choose(windows[i],ReplayEntry);
                }
                drive(450);
                for(int i=0;i<count;++i) {
                    choose(windows[i],PlayBreeze);
                    choose(windows[i],Classic);
                    choose(windows[i],Chuqing);
                    choose(windows[i],i%2?PlayBreeze:PlayChase);
                }
                drive(270);
            }
            if(mode=="gift"){
                assert(count==1);
                drive(1800);
                RECT r{};assert(GetWindowRect(windows[0],&r));
                mouseX=(r.left+r.right)/2;mouseY=r.top+int((r.bottom-r.top)*.41);
                for(auto message:{WM_LBUTTONDOWN,WM_LBUTTONDBLCLK}){
                    held=true;SendMessageW(windows[0],message,MK_LBUTTON,0);
                    SendMessageW(windows[0],WM_LBUTTONUP,0,0);held=false;
                }
                drive(450);
                const auto& s=*dispatch.ports[0].view->state;
                assert(s.satiety==100 && !s.totalMeals && !s.totalTouches && !s.xp);
                assert(s.days.size()==1 && s.days.front().entries.size()==1);
                const auto& gift=s.days.front().entries.front();
                assert(gift.kind==companion::Kind::Gift && gift.count==1 && gift.recipe==47);
                puts("PASS: real cake hit and double click yield one gift without meal XP");
            }
            if(shareMeal || mode=="berries"){
                for(int i=0;i<(shareMeal?1:count);++i){
                    choose(windows[i],Feed);
                    HWND panel=nullptr;
                    while((panel=FindWindowExW(nullptr,panel,L"EmmaWoods.Pixel.FoodTray.v1",nullptr))){
                        if(GetWindow(panel,GW_OWNER)==windows[i] && IsWindowVisible(panel))break;
                    }
                    assert(panel);
                    if(shareMeal && count>1)click(panel,255,20);
                    const auto cell=feeding::tileCenter(int(shareMeal?shared:Food::Strawberry));
                    click(panel,cell.x,cell.y);
                    if(shareMeal && count>1)click(panel,180,250);
                    drive(65);
                }
                span=shareMeal?int(feeding::duration(shared,count)*1000)+700:6700;
            }
#endif
            const bool holdingHand=mode=="hold-rate",stroking=mode=="stroke-rate";
            int finger=0,travel=0;
            if(holdingHand || stroking){
                assert(count==1);
                RECT box{};assert(GetWindowRect(windows[0],&box));
                int width=box.right-box.left;
                finger=box.left+int(width*(holdingHand?.622f:.50f));
                travel=int(.127f*width);
                mouseX=finger;mouseY=box.top+int(width*(holdingHand?.55f:.14f));
                held=true;SendMessageW(windows[0],WM_LBUTTONDOWN,MK_LBUTTON,0);
                drive(900);
            }
            saves=0;captureFrames=true;
            const double start=cpu(),wall=secondsNow();
            if(holdingHand || stroking){
                while(secondsNow()-wall<span*.001){
                    mouseX=finger+int(std::round(travel*std::sin((secondsNow()-wall)*4.7)));
                    drive(12);
                }
            }else drive(span);
            captureFrames=false;
            PROCESS_MEMORY_COUNTERS_EX info{};info.cb=sizeof(info);
            assert(GetProcessMemoryInfo(GetCurrentProcess(),reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&info),sizeof(info)));
            RECT r{};GetWindowRect(windows[0],&r);
            printf("%d pets @%ld px %s, %.2f MiB private, %.2f logical CPUs, %d threads, %d saves, ",
                   count,r.right-r.left,mode.c_str(),info.PrivateUsage/1048576.,(cpu()-start)/(secondsNow()-wall),
                   threadCount(),saves.load());
#ifndef BASELINE
            if(holdingHand || stroking){
                assert(!dispatch.ports[0].view->state->totalTouches && !saves);
                SendMessageW(windows[0],WM_LBUTTONUP,0,0);held=false;drive(220);
                const auto& log=*dispatch.ports[0].view->state;
                assert(log.totalTouches==1 && log.days.front().entries.front().detail==(holdingHand?2:0));
            }
            const auto& state=*dispatch.ports[0].view->state;
            if(shareMeal || mode=="berries")
                fprintf(stderr,"satiety=%d, meals=%llu, xp=%d\n",state.satiety,state.totalMeals,state.xp);
            if(shareMeal){
                assert(state.satiety==(fullPizza?100:60+treats[int(shared)].gain));
                assert(state.totalMeals==1 && state.xp==(fullPizza?0:8));
                assert(state.days.back().entries.back().costumes.size()==size_t(count));
            }
            if(mode=="berries")assert(state.satiety==60+5*count && state.totalMeals==count &&
                state.xp==12*std::min(count,2)+6*std::clamp(count-2,0,4)+3*std::max(count-6,0));
            if(mode=="exit-role"){
                choose(windows[0],Nap);drive(250);
                tapInteraction(openInteraction(windows[0]),187,282);
                for(int i=0;i<40 && !done;++i)drive(50);
                assert(done==1 && !IsWindow(windows[0]));
                windows[0]=nullptr;
                for(int i=1;i<count;++i)assert(IsWindowVisible(windows[i]));
                puts("PASS: footer exits only the selected sleeping gardener");
            }
#endif
        }
#ifndef BASELINE
        else {
            auto inspect=[&](){return dispatch.ports[0].view->state;};
            auto sleeper=windows[0];
            auto sleeping=[&](){return !dispatch.ports[0].view->people[0].awake;};
            tapInteraction(openInteraction(sleeper),100,282);
            drive(310);assert(sleeping() && dispatch.ports[0].view->people[1].awake);
            auto gesture=[&](UINT press,int distance,int duration){
                RECT r{};GetWindowRect(sleeper,&r);
                mouseX=(r.left+r.right)/2;mouseY=(r.top+r.bottom)/2;
                held=true;SendMessageW(sleeper,press,MK_LBUTTON,0);
                if(distance){
                    mouseX+=distance;SendMessageW(sleeper,WM_MOUSEMOVE,MK_LBUTTON,0);
                }
                if(duration)drive(duration);
                SendMessageW(sleeper,WM_LBUTTONUP,0,0);held=false;
            };
            gesture(WM_LBUTTONDOWN,0,0);drive(150);assert(sleeping());
            gesture(WM_LBUTTONDOWN,0,620);drive(150);assert(sleeping());
            gesture(WM_LBUTTONDBLCLK,40,220);drive(850);assert(sleeping());
            gesture(WM_LBUTTONDOWN,-40,220);drive(850);assert(sleeping());
            gesture(WM_LBUTTONDOWN,0,0);gesture(WM_LBUTTONDBLCLK,0,0);
            drive(2200);assert(!sleeping() && !inspect()->totalTouches);
            choose(sleeper,Nap);drive(360);assert(sleeping());
            tapInteraction(openInteraction(sleeper),100,282);
            drive(800);assert(!sleeping());
            puts("PASS: single click, hold, drag, double-click drag, double-click wake and menu wake");
            auto card=openInteraction(windows[0]);
            tapInteraction(card,178,232); // wardrobe
            tapInteraction(card,196,103); // nymph
            wchar_t label[96]{};
            GetWindowTextW(windows[0],label,96);
            assert(!IsWindowVisible(card) && wcsstr(label,L"长夏永不凋落"));
            card=openInteraction(windows[0]);
            tapInteraction(card,178,232);
            tapInteraction(card,45,103); // classic
            GetWindowTextW(windows[0],label,96);
            assert(wcsstr(label,L"艾玛·伍兹"));
            card=openInteraction(windows[0]);
            SendMessageW(card,WM_ACTIVATE,WA_INACTIVE,0);
            assert(!IsWindowVisible(card));
            card=openInteraction(windows[0]);
            tapInteraction(card,66,232); // actions
            tapInteraction(card,130,74); // personality
            SendMessageW(card,WM_KEYDOWN,VK_ESCAPE,0);
            assert(!IsWindowVisible(card));
            card=openInteraction(windows[0]);
            tapInteraction(card,136,281); // hide just this gardener
            assert(!IsWindowVisible(card) && !IsWindowVisible(windows[0]) && IsWindowVisible(windows[1]));
            SendMessageW(windows[0],trayEvent,0,WM_LBUTTONUP);
            assert(IsWindowVisible(windows[0]));
            card=openInteraction(windows[0]);
            tapInteraction(card,236,281); // combined settings
            tapInteraction(card,155,85); // 125%
            RECT pet{};assert(GetWindowRect(windows[0],&pet));
            assert(pet.right-pet.left==MulDiv(defaultSize*125,GetDpiForWindow(windows[0]),9600));
            tapInteraction(card,115,85); // 100%
            tapInteraction(card,218,277);drive(200);
            assert(!inspect()->allowSlacking);
            tapInteraction(card,218,277);drive(200);
            assert(inspect()->allowSlacking);
            SendMessageW(card,WM_RBUTTONUP,0,0);
            tapInteraction(card,186,146); // feed
            assert(!IsWindowVisible(card));
            auto panel=FindWindowW(L"EmmaWoods.Pixel.FoodTray.v1",nullptr);
            assert(panel && IsWindowVisible(panel));
            const auto berry=feeding::tileCenter(int(Food::Strawberry));
            click(panel,255,20);click(panel,berry.x,berry.y);click(panel,180,250);drive(650);
            assert(!IsWindowVisible(panel));
            choose(windows[0],Hide);drive(3600);
            assert(inspect()->satiety==62 && !inspect()->totalMeals);
            SendMessageW(windows[0],restore,0,0);drive(4000);
            assert(inspect()->satiety==65 && inspect()->totalMeals==1 && inspect()->xp==12);
            tapInteraction(openInteraction(windows[1]),185,191); // diary
            HWND book=FindWindowW(L"EmmaWoods.Pixel.Journal",nullptr);assert(book && IsWindowVisible(book));
            drive(1200);
            assert(!dispatch.ports[1].view->people[1].ready && !dispatch.ports[1].view->remaining);
            SendMessageW(book,WM_RBUTTONUP,0,0);
            drive(1450);
            assert(!IsWindowVisible(book) && dispatch.ports[1].view->people[1].ready);
            card=openInteraction(windows[0]);
            tapInteraction(card,65,191);
            tapInteraction(card,230,207);
            assert(IsWindowVisible(card) && inspect()->lastMinutes==25);
            SendMessageW(card,WM_KEYDOWN,VK_HOME,0);
            for(int i=0;i<24;++i)SendMessageW(card,WM_KEYDOWN,VK_RIGHT,0);
            tapInteraction(card,132,78);drive(350);
            auto view=[&](){return dispatch.ports[1].view;};
            assert(view()->reader==0 && view()->session.jobs[0]!=view()->session.jobs[1]);
            auto countClocks=[](){
                int total=0;HWND wnd=nullptr;
                while((wnd=FindWindowExW(nullptr,wnd,L"EmmaWoods.Pixel.Clock",nullptr)))
                    if(IsWindowVisible(wnd))++total;
                return total;
            };
            assert(countClocks()==1);
            const auto first=view()->session.jobs[0];
            card=openInteraction(windows[1]);
            tapInteraction(card,65,191);tapInteraction(card,132,79);drive(200);
            const auto left=view()->seconds();
            assert(view()->session.paused);
            choose(windows[1],FocusExtend);drive(250);
            assert(view()->seconds()==left+300 && view()->session.minutes==30);
            choose(windows[0],Hide);drive(300);
            assert(view()->reader==1 && view()->session.paused && countClocks()==1);
            SendMessageW(windows[0],restore,0,0);drive(300);
            choose(windows[1],FocusPause);drive(300);
            assert(!view()->session.paused && countClocks()==1);
            RECT target{};GetWindowRect(windows[1],&target);
            mouseX=(target.left+target.right)/2;mouseY=(target.top+target.bottom)/2;
            held=true;SendMessageW(windows[1],WM_LBUTTONDOWN,MK_LBUTTON,0);
            SendMessageW(windows[1],WM_LBUTTONUP,0,0);held=false;drive(150);
            auto picker=FindWindowW(L"EmmaWoods.Pixel.Lessons",nullptr);
            assert(picker && IsWindowVisible(picker));
            click(picker,52,178);drive(180);
            assert(!IsWindowVisible(picker) && view()->session.jobs[1]==study::Drawing &&
                   view()->session.jobs[0]==first);
            auto round=view()->session.id;
            tapInteraction(openInteraction(windows[1]),185,191);drive(2200);
            assert(IsWindowVisible(book) && countClocks()==1 && view()->session.id==round);
            SendMessageW(book,WM_RBUTTONUP,0,0);drive(2200);
            assert(view()->session.jobs[1]==study::Drawing && view()->session.id==round);
            choose(windows[0],FocusAntics);drive(150);assert(!view()->state->allowSlacking);
            choose(windows[1],Focus);drive(350);
            assert(!dispatch.ports[0].view->remaining && !countClocks());
            drive(1300);
            RECT r{};GetWindowRect(windows[1],&r);
            mouseX=r.left+(r.right-r.left)/2;mouseY=r.top+(r.bottom-r.top)/7;
            held=true;SendMessageW(windows[1],WM_LBUTTONDOWN,MK_LBUTTON,0);
            drive(680);SendMessageW(windows[1],WM_LBUTTONUP,0,0);held=false;drive(200);
            assert(inspect()->totalTouches==1 && inspect()->xp==18);
            int before=saves;
            assert(PostMessageW(windows[1],WM_ENDSESSION,TRUE,0));
            drive(350);
            assert(saves>before);
            puts("PASS: two App windows, shared strawberry, hidden pause/resume, journal, focus, real head hit");
        }
#endif
        for(int i=0;i<count;++i)if(windows[i])PostMessageW(windows[i],WM_CLOSE,0,0);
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
        if(mode=="still" || mode=="hidden"){
            assert(dt.empty());puts("no periodic frames");
        }else{
        assert(!dt.empty());std::sort(dt.begin(),dt.end());
        printf("%zu frames, median %.2f ms, p95 %.2f ms\n",dt.size(),dt[dt.size()/2],dt[dt.size()*95/100]);
        }
    }
    for(int i=0;i<count;++i){
        auto dir=root+L"\\Role"+std::to_wstring(i);
        DeleteFileW((dir+L"\\settings.ini").c_str());RemoveDirectoryW(dir.c_str());
    }
    for(auto file:{L"\\companion.dat",L"\\companion.lock"})DeleteFileW((root+file).c_str());
    removeTestHistory(root);
    assert(RemoveDirectoryW(root.c_str()));
    Gdiplus::GdiplusShutdown(token);
}
