#include "surface.h"
#include "preferences.h"
#include "drag.h"
#include "desktop.h"
#include <windowsx.h>
#include <shellapi.h>

namespace {
constexpr wchar_t className[] = L"DanXiaoHei.DesktopPet.v1";
constexpr wchar_t title[] = L"蛋小黑";
constexpr UINT trayMessage = WM_APP+1, showMessage = WM_APP+2;
constexpr UINT_PTR relocate = 2, persist = 3;
enum Command : UINT {
    Petting = 1, Feed, Nap, Roaming, Top, Pass, Reset, Toggle, Quit,
    MoveBase = 100, ZoomBase = 1000, AlphaBase = 2000
};

class App : private FrameClock {
    HWND hwnd = nullptr;
    Pet pet{GetTickCount()};
    Preferences prefs;
    Surface surface;
    PoolDisplay board;
    pool::Table table;
    bool rightHeld = false;
    POINT cuePress{}, lastAim{};
    double pressedAt = 0;
    Pose previousPose{};
    pool::Vec previousPosition{};
    bool newGame=false, aimDirty=false;
    bool ballStill=false;
    NOTIFYICONDATAW tray{};
    const UINT taskbar = RegisterWindowMessageW(L"TaskbarCreated");
    int size = 180, hz = 60;
    bool hidden = false, pass = false, modal = false, ready = false, trayReady = false;
    bool down = false, dragged = false, doubleClick = false, warned = false;
    bool hovering = false;
    POINT press{}, origin{};
    DragMotion motion;
    double lastTick = 0;
    int reuseFrames=0;
    Action painted = Action::Idle;
    Area area{};

    int scaledSize() const {
        return MulDiv(180*prefs.zoom,int(GetDpiForWindow(hwnd)),9600);
    }
    Area nearest() const {
        RECT rect{LONG(pet.x),pet.y,LONG(pet.x)+size,pet.y+size};
        return workArea(MonitorFromRect(&rect,MONITOR_DEFAULTTONEAREST));
    }
    void place(bool home) {
        int before = size;
        hz = displayRate(hwnd);
        size = scaledSize();
        if (home) {
            area = workArea(MonitorFromPoint({0,0},MONITOR_DEFAULTTOPRIMARY));
            pet.x = area.right - size - 32;
            pet.y = area.bottom - size;
        } else {
            pet.x += (before-size)*.5;
            pet.y += before-size;
            area = nearest();
        }
        pet.constrain(area,size);
    }
    void stopShot() {
        board.close();
        table.stage=pool::Stage::Off;
        if (pet.pose.action==Action::Pool) pet.start(Action::Idle);
        pet.constrain(area,size);
    }
    void syncBall() {
        const auto& ball=table.balls.pet;
        pet.x=ball.pos.x-size*.5;
        pet.y=int(std::round(ball.pos.y-size*.5));
        pet.pose.spin=ball.spin;
        pet.pose.ballScale=ball.scale()*table.radius/(size*72./224);
        pet.pose.charge=table.stage==pool::Stage::Aiming ? table.power : -1.;
    }
    void beginAim() {
        if (modal || hidden || pass || down || rightHeld) return;
        if (table.active() && table.stage!=pool::Stage::Ready) stopShot();
        rightHeld=true;
        newGame=!table.active();
        if (newGame) {
            table.rack(area,size,{pet.x+size*.5,pet.y+size*.5});
            table.stage=pool::Stage::Off; // Hidden until the long press or drag.
        }
        cuePress=cursor();
        pressedAt=secondsNow();
        SetCapture(hwnd);
        refresh();
    }
    void updateAim() {
        POINT pt=cursor();
        pool::Vec offset{double(pt.x-cuePress.x),double(pt.y-cuePress.y)};
        if (table.stage!=pool::Stage::Aiming) {
            const double held=secondsNow()-pressedAt;
            if (held<.18 && offset.length()<6) {
                if (newGame && held>.045) board.prepareNext(hwnd,table,surface.artist);
                return;
            }
            if (newGame) {
                previousPose=pet.pose;
                previousPosition={pet.x,double(pet.y)};
                pet.start(Action::Pool);
                table.stage=pool::Stage::Ready;
                if (!board.open(hwnd,table,surface.artist)) { endAim(true); return; }
            }
            table.grip={double(cuePress.x),double(cuePress.y)};
            auto delta=table.balls.eight.pos-table.balls.pet.pos;
            table.direction=delta*(1./std::max(.001,delta.length()));
        } else if (pt.x==lastAim.x && pt.y==lastAim.y) return;
        lastAim=pt;
        table.aim(offset,newGame);
        syncBall();
        aimDirty=true;
        if (!board.drawCueStick(hwnd,table)) endAim(true);
    }
    void endAim(bool cancel) {
        if (!rightHeld) return;
        if (!cancel) updateAim();
        if (!rightHeld) return;
        rightHeld=false;
        if (GetCapture()==hwnd) ReleaseCapture();
        if (newGame && !table.active()) board.close();
        if (table.stage!=pool::Stage::Aiming && !cancel) {
            menu();
        } else if (table.active()) {
            table.release(cancel);
            if (table.stage==pool::Stage::Ready) {
                stopShot();
                if (newGame) {
                    pet.pose=previousPose;
                    pet.x=previousPosition.x;
                    pet.y=int(previousPosition.y);
                }
            } else syncBall();
        }
        lastTick=secondsNow();
        refresh();
    }
    void advanceShot(double dt) {
        if (table.stage==pool::Stage::Ready || table.stage==pool::Stage::Won) {
            table.time+=dt;
            const bool won=table.stage==pool::Stage::Won;
            double t=std::min(1.,table.time/.24);
            double ease=t*t*(3-2*t);
            pet.pose.spin=std::remainder(table.balls.pet.spin,6.283185307179586)*(1-ease);
            if (t>=1) table.balls.pet.spin=0;
            if (table.time>=(won?.32:20.)) {
                stopShot();
                pet.start(won?Action::Joy:Action::Land);
                SetTimer(hwnd,persist,600,nullptr);
            }
            return;
        }
        bool stroke=table.stage==pool::Stage::Stroke;
        bool wasMoving=table.balls.pet.moving() || table.balls.pet.squash()!=0;
        table.tick(dt);
        if (table.stage==pool::Stage::Stroke) {
            if (!board.drawCueStick(hwnd,table)) stopShot();
            return;
        }
        if (table.stage==pool::Stage::Rolling && table.sinceImpact<pool::Table::followTime) {
            if (!board.drawCueStick(hwnd,table)) { stopShot(); return; }
        } else {
            board.hideCue();
        }
        ballStill=!stroke && !wasMoving && !table.balls.pet.moving() && table.balls.pet.squash()==0;
        syncBall();
        if (!board.drawEight(hwnd,table,surface.artist)) stopShot();
    }
    void save() {
        KillTimer(hwnd,persist);
        if (!prefs.save(pet) && !warned) {
            warned = true;
            MessageBoxW(hwnd,L"无法写入本地设置，本次调整只在运行期间有效。",title,MB_OK|MB_ICONWARNING);
        }
    }
    void addTray() {
        trayReady = Shell_NotifyIconW(NIM_ADD,&tray) || Shell_NotifyIconW(NIM_MODIFY,&tray);
        if (!trayReady) {
            if (pass) clickThrough(false);
            hidden = false;
            ShowWindow(hwnd,SW_SHOWNOACTIVATE);
            refresh();
        }
    }
    void refresh(bool force=true) {
        if (table.active() && pet.pose.action!=Action::Pool) stopShot();
        int desired = pet.targetFps();
        if (down || rightHeld || table.stage==pool::Stage::Rolling || table.stage==pool::Stage::Stroke)
            desired=Pet::motionFps;
        else if (table.stage==pool::Stage::Ready && table.time>.24) desired=20;
        int target = hidden || modal ? 0 : std::min(hz,desired);
        const double now = secondsNow();
        if (target!=fps) {
            fps = target;
            reuseFrames=0;
            lastTick = now;
            deadline = fps ? now+1./fps : 0;
        }
        if (!fps) return;
        if (!force && table.active() && painted==Action::Pool) {
            if (table.stage==pool::Stage::Stroke) return;
            if (table.stage==pool::Stage::Rolling && ballStill) return;
            if (table.stage==pool::Stage::Aiming && !aimDirty) return;
            if (table.stage==pool::Stage::Ready && table.time>.3) return;
        }
        int lift = std::min(int(pet.pose.jumpHeight()*size*.56),std::max(0,pet.y-area.top));
        // Use whole refresh intervals for expensive articulated poses. Both
        // pool balls and the power meter can use cached art at full rate.
        if (!force && reuseFrames>0 && painted==pet.pose.action &&
            (down || painted==Action::Toss || painted==Action::Slide || painted==Action::Jump)) {
            --reuseFrames;
            SetWindowPos(hwnd,nullptr,int(std::round(pet.x)),pet.y-lift,0,0,
                         SWP_NOACTIVATE|SWP_NOSIZE|SWP_NOZORDER);
            return;
        }
        aimDirty=false;
        painted = pet.pose.action;
        reuseFrames=std::max(0,(fps+44)/90-1);
        if (!surface.draw(hwnd,size,pet,BYTE(prefs.opacity*255/100),lift,table.balls.pet)) {
            PostMessageW(hwnd,WM_CLOSE,0,0);
        }
    }
    void frame(double scheduled) {
        if (hidden || modal) return;
        if ((rightHeld || table.active()) && (GetAsyncKeyState(VK_ESCAPE)&0x8000)) {
            if (rightHeld) endAim(true);
            if (table.active()) stopShot();
            refresh();
            return;
        }
        if (rightHeld) {
            const int button=GetSystemMetrics(SM_SWAPBUTTON) ? VK_LBUTTON : VK_RBUTTON;
            if (!(GetAsyncKeyState(button)&0x8000)) { endAim(false); return; }
            updateAim();
            if (!rightHeld) return;
            if (newGame && !table.active()) return;
        }
        // A non-activating window may lose mouse-up outside its client area.
        if (down) {
            const int button = GetSystemMetrics(SM_SWAPBUTTON) ? VK_RBUTTON : VK_LBUTTON;
            if ((GetAsyncKeyState(button) & 0x8000) == 0) { endDrag(false); return; }
            move();
        }
        // Tiny timer wake-up variations must not modulate the ball speed.
        // Input can reset lastTick between deadlines, e.g. on button-up.
        double now = std::max(lastTick,scheduled);
        POINT pos = cursor();
        if ((!down || dragged) && (!rightHeld || table.stage==pool::Stage::Aiming)) {
            auto prior = pet.pose.action;
            pet.tick(now-lastTick,area,size,
                     (pos.x-pet.x-size*.5)/(size*1.35),(pos.y-pet.y-size*.5)/(size*1.35));
            if (table.active() && !rightHeld) advanceShot(std::clamp(now-lastTick,0.,.2));
            if ((prior==Action::Toss || prior==Action::Slide) && pet.pose.action==Action::Land)
                SetTimer(hwnd,persist,600,nullptr);
        }
        lastTick = now;
        refresh(false);
    }
    void clickThrough(bool enabled) {
        pass = enabled && trayReady;
        LONG_PTR style = GetWindowLongPtrW(hwnd,GWL_EXSTYLE);
        SetWindowLongPtrW(hwnd,GWL_EXSTYLE,pass ? style|WS_EX_TRANSPARENT : style&~LONG_PTR(WS_EX_TRANSPARENT));
    }
    void setHidden(bool hide) {
        if (rightHeld) endAim(true);
        if (table.active()) stopShot();
        hidden = hide && trayReady;
        if (!hidden) place(false);
        refresh();
        ShowWindow(hwnd,hidden ? SW_HIDE : SW_SHOWNOACTIVATE);
    }
    void beginDrag(bool twice) {
        if (modal || pass || down || rightHeld) return;
        if (table.active()) stopShot();
        doubleClick = twice;
        press = cursor();
        motion.begin(press.x,press.y,secondsNow());
        RECT r{};
        GetWindowRect(hwnd,&r);
        origin = {r.left,r.top};
        dragged = false;
        down = true;
        SetCapture(hwnd);
        refresh();
    }
    void move() {
        if (!down) return;
        POINT pt = cursor();
        motion.sample(pt.x,pt.y,secondsNow());
        int dx = pt.x-press.x, dy = pt.y-press.y;
        if (!dragged) {
            if (std::abs(dx)<GetSystemMetrics(SM_CXDRAG) && std::abs(dy)<GetSystemMetrics(SM_CYDRAG))
                return;
            dragged = true;
            pet.start(Action::Carry);
        }
        pet.pose.lean = std::clamp(-motion.velocity().x/(size*8.),-1.,1.);
        pet.x = origin.x + dx;
        pet.y = origin.y + dy;
    }
    void endDrag(bool cancelled) {
        if (!down) return;
        if (!cancelled) move();
        down = false;
        if (GetCapture()==hwnd) ReleaseCapture();
        if (dragged) {
            place(false);
            auto v = cancelled ? Velocity{} : motion.velocity();
            pet.release(v.x,v.y,size);
            lastTick = secondsNow();
            if (pet.pose.action==Action::Land) SetTimer(hwnd,persist,600,nullptr);
        } else if (!cancelled) {
            pet.start(doubleClick ? Action::Jump : Action::Joy);
        }
        dragged = false;
        refresh();
    }

    void command(UINT id) {
        if (id == Quit) { DestroyWindow(hwnd); return; }
        if (id == Toggle) { setHidden(!hidden); return; }
        if (id == Reset) {
            clickThrough(false);
            pet.start(Action::Idle);
            place(true);
            setHidden(false);
        } else if (id == Top) {
            prefs.top = !prefs.top;
            SetWindowPos(hwnd,prefs.top?HWND_TOPMOST:HWND_NOTOPMOST,0,0,0,0,
                         SWP_NOMOVE|SWP_NOSIZE|SWP_NOACTIVATE);
        } else if (id == Pass) {
            clickThrough(!pass);
        } else if (id == Roaming) {
            pet.toggleRoam();
        } else if (id >= ZoomBase+50 && id <= ZoomBase+200) {
            prefs.zoom = int(id-ZoomBase);
            place(false);
        } else if (id >= AlphaBase+40 && id <= AlphaBase+100) {
            prefs.opacity = int(id-AlphaBase);
        } else if (id >= MoveBase && id <= MoveBase+UINT(Action::Jump)) {
            pet.perform(Action(id-MoveBase),area,size);
            if (hidden) setHidden(false);
        } else if (id == Petting || id == Nap || id == Feed) {
            auto action = id == Feed ? Action::Eat :
                          id == Nap && pet.pose.action != Action::Sleep ? Action::Sleep : Action::Joy;
            pet.start(action);
            if (hidden) setHidden(false);
        }
        if (id == Reset || id == Top || id == Roaming || id >= ZoomBase) save();
        refresh();
    }

    void menu() {
        if (modal || down || rightHeld) return;
        if (table.active()) stopShot();
        modal = true;
        refresh();
        HMENU root = CreatePopupMenu();
        auto item = [&](UINT id,const wchar_t* label,bool check=false,bool enabled=true) {
            AppendMenuW(root,MF_STRING|(check?MF_CHECKED:0)|(enabled?0:MF_GRAYED),id,label);
        };
        auto line = [&] { AppendMenuW(root,MF_SEPARATOR,0,nullptr); };
        auto options = [&](const wchar_t* label,UINT base,int selected,std::initializer_list<int> values) {
            HMENU list = CreatePopupMenu();
            for (int v : values) {
                auto text = std::to_wstring(v)+L"%";
                AppendMenuW(list,MF_STRING|(v==selected?MF_CHECKED:0),base+v,text.c_str());
            }
            AppendMenuW(root,MF_POPUP,reinterpret_cast<UINT_PTR>(list),label);
        };
        item(Petting,L"摸摸蛋小黑");
        HMENU moves = CreatePopupMenu();
        auto action = [&](Action which,const wchar_t* label) {
            AppendMenuW(moves,MF_STRING,MoveBase+UINT(which),label);
        };
        action(Action::Idle,L"站好");
        action(Action::Walk,L"散散步");
        action(Action::Run,L"跑起来");
        action(Action::Roll,L"滚一圈");
        action(Action::Jump,L"蓄力起跳");
        action(Action::Dance,L"蹬腿跳舞");
        action(Action::Wave,L"挥挥手");
        action(Action::Curious,L"歪头看看");
        action(Action::Sit,L"坐一会儿");
        AppendMenuW(root,MF_POPUP,reinterpret_cast<UINT_PTR>(moves),L"做个动作");
        item(Feed,L"喂块饼干");
        item(Nap,pet.pose.action==Action::Sleep ? L"叫醒" : L"睡一会儿");
        line();
        item(Roaming,L"自动活动",pet.roam);
        item(Top,L"保持置顶",prefs.top);
        item(Pass,L"鼠标穿透（托盘可关闭）",pass,trayReady);
        options(L"大小",ZoomBase,prefs.zoom,{50,75,100,125,150,200});
        options(L"不透明度",AlphaBase,prefs.opacity,{40,60,80,100});
        line();
        item(Reset,L"回到主屏右下角");
        item(Toggle,hidden?L"显示蛋小黑":L"隐藏到托盘",false,trayReady);
        item(Quit,L"退出");
        POINT p = cursor();
        SetForegroundWindow(hwnd);
        UINT choice = TrackPopupMenu(root,TPM_RETURNCMD|TPM_RIGHTBUTTON|TPM_NONOTIFY,
                                     p.x,p.y,0,hwnd,nullptr);
        DestroyMenu(root);
        PostMessageW(hwnd,WM_NULL,0,0);
        modal = false;
        command(choice);
    }

    LRESULT handle(UINT msg,WPARAM w,LPARAM l) {
        if (msg == taskbar && ready) { addTray(); return 0; }
        switch (msg) {
        case WM_TIMER:
            if (w == persist) {
                KillTimer(hwnd,persist);
                if (!down && !rightHeld && !table.active() && pet.pose.action!=Action::Toss && pet.pose.action!=Action::Slide) save();
            } else if (w == relocate) {
                KillTimer(hwnd,relocate);
                if (rightHeld) endAim(true);
                if (table.active()) stopShot();
                if (!down) { place(false); refresh(); }
            }
            return 0;
        case WM_DPICHANGED:
        case WM_DISPLAYCHANGE:
        case WM_SETTINGCHANGE:
            if (ready) SetTimer(hwnd,relocate,250,nullptr);
            return 0;
        case WM_LBUTTONDOWN:
        case WM_LBUTTONDBLCLK:
            beginDrag(msg==WM_LBUTTONDBLCLK);
            return 0;
        case WM_MOUSEMOVE:
            if (down) move();
            else if (!hovering && !pass) {
                TRACKMOUSEEVENT event{sizeof(TRACKMOUSEEVENT),TME_HOVER|TME_LEAVE,hwnd,650};
                hovering = TrackMouseEvent(&event)!=FALSE;
            }
            return 0;
        case WM_MOUSEHOVER:
            if (!down && !rightHeld && !hidden && !pass && !modal && pet.pose.action==Action::Idle) {
                pet.start(Action::Wave);
                refresh();
            }
            return 0;
        case WM_MOUSELEAVE: hovering = false; return 0;
        case WM_LBUTTONUP: endDrag(false); return 0;
        case WM_CAPTURECHANGED:
        case WM_CANCELMODE: endAim(true); endDrag(true); return 0;
        case WM_RBUTTONDOWN:
        case WM_RBUTTONDBLCLK: beginAim(); return 0;
        case WM_RBUTTONUP: endAim(false); return 0;
        case WM_MOUSEACTIVATE: return MA_NOACTIVATE;
        case trayMessage:
            if (l==WM_RBUTTONUP) menu();
            if (l==WM_LBUTTONUP) setHidden(!hidden);
            return 0;
        case showMessage:
            clickThrough(false);
            setHidden(false);
            pet.start(Action::Joy);
            refresh();
            return 0;
        case WM_ENDSESSION:
            if (w && ready) prefs.save(pet);
            return 0;
        case WM_DESTROY:
            if (ready) {
                ready = false;
                fps = 0;
                prefs.save(pet);
                Shell_NotifyIconW(NIM_DELETE,&tray);
            }
            PostQuitMessage(0);
            return 0;
        }
        return DefWindowProcW(hwnd,msg,w,l);
    }

    static LRESULT CALLBACK route(HWND h,UINT msg,WPARAM w,LPARAM l) {
        auto* app = reinterpret_cast<App*>(GetWindowLongPtrW(h,GWLP_USERDATA));
        if (msg == WM_NCCREATE) {
            app = static_cast<App*>(reinterpret_cast<CREATESTRUCTW*>(l)->lpCreateParams);
            app->hwnd = h;
            SetWindowLongPtrW(h,GWLP_USERDATA,reinterpret_cast<LONG_PTR>(app));
        }
        return app ? app->handle(msg,w,l) : DefWindowProcW(h,msg,w,l);
    }


public:
    int run(HINSTANCE instance) {
        prefs.load();
        pet.roam = prefs.roam;
        WNDCLASSW wc{};
        wc.style = CS_DBLCLKS;
        wc.lpfnWndProc = route;
        wc.hInstance = instance;
        wc.hCursor = LoadCursorW(nullptr,IDC_HAND);
        wc.hIcon = LoadIconW(instance,MAKEINTRESOURCEW(101));
        wc.lpszClassName = className;
        DWORD style = WS_EX_LAYERED|WS_EX_TOOLWINDOW|WS_EX_NOACTIVATE;
        if (prefs.top) style |= WS_EX_TOPMOST;
        if (!RegisterClassW(&wc) || !CreateWindowExW(style,className,title,WS_POPUP,
            prefs.x,prefs.y,size,size,nullptr,nullptr,instance,this)) return 1;
        size = scaledSize();
        pet.x = prefs.x;
        pet.y = prefs.y;
        place(!prefs.pinned);
        tray.cbSize = sizeof(tray);
        tray.hWnd = hwnd;
        tray.uID = 1;
        tray.uFlags = NIF_ICON|NIF_MESSAGE|NIF_TIP;
        tray.uCallbackMessage = trayMessage;
        tray.hIcon = wc.hIcon;
        wcscpy_s(tray.szTip,L"蛋小黑 · 长按角色右键打台球，单击托盘显示或隐藏");
        ready = true;
        addTray();
        setHidden(false);
        messageLoop(hwnd,[this](double scheduled){ frame(scheduled); });
        return 0;
    }
};
} // namespace

int WINAPI wWinMain(HINSTANCE instance,HINSTANCE,PWSTR,int) {
    HANDLE mutex = CreateMutexW(nullptr,FALSE,L"Local\\DanXiaoHei.DesktopPet.v1");
    if (!mutex) return 1;
    if (GetLastError()==ERROR_ALREADY_EXISTS) {
        HWND existing = FindWindowW(className,nullptr);
        if (existing) PostMessageW(existing,showMessage,0,0);
        CloseHandle(mutex);
        return 0;
    }
    ULONG_PTR token{};
    Gdiplus::GdiplusStartupInput input;
    int result = 1;
    if (Gdiplus::GdiplusStartup(&token,&input,nullptr)==Gdiplus::Ok) {
        App app;
        result = app.run(instance);
    }
    if (token) Gdiplus::GdiplusShutdown(token);
    CloseHandle(mutex);
    if (result) MessageBoxW(nullptr,L"桌宠窗口启动失败。",title,MB_OK|MB_ICONERROR);
    return result;
}
