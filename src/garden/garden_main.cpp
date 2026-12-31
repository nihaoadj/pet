#include "window.h"
#include "feeding_window.h"
#include "../preferences.h"
#include "../desktop.h"
#include "startup.h"
#include "roster.h"
#ifdef GARDENER_PIXEL
#include "dispatch.h"
#include "updates.h"
#include "showcase.h"
#include "journal.h"
#include "study_panel.h"
#include "interaction_window.h"
#endif
#include <thread>
#include <commdlg.h>
#include <shellapi.h>

namespace garden {
#ifdef GARDENER_PIXEL
constexpr bool pixelEdition=true;
constexpr wchar_t windowClass[]=L"EmmaWoods.Gardener.Pixel.Windows.v1";
constexpr wchar_t title[]=L"园丁 · 艾玛·伍兹（像素版）";
constexpr wchar_t settingsFolder[]=L"EmmaWoodsPixel";
#else
constexpr bool pixelEdition=false;
constexpr wchar_t windowClass[]=L"EmmaWoods.Gardener.Windows.v1";
constexpr wchar_t title[]=L"园丁 · 艾玛·伍兹";
constexpr wchar_t settingsFolder[]=L"EmmaWoods";
#endif
constexpr UINT trayEvent=WM_APP+1,restore=WM_APP+2,signal=WM_APP+3;
constexpr UINT rosterWarning=WM_APP+4;
// Messages to the desktop's coordinator. No pointers to a pet's mutable
// animation or settings cross thread boundaries.
constexpr UINT joined=WM_APP+10,finished=WM_APP+11,addRole=WM_APP+12,exitAll=WM_APP+13;
constexpr UINT_PTR relocate=1,persist=2;
constexpr int defaultSize=168; // logical pixels before per-monitor DPI scaling
enum Command:UINT {
    Talk=1,Nap,Roam,Pin,Pass,Home,Hide,Quit,Import,Original,
    Classic,Idol,Nymph,Kitty,Wilis,Chuqing,Tulip,
    AddClassic,AddIdol,AddNymph,AddKitty,AddWilis,AddChuqing,AddTulip,
    ReplayEntry,PlayBreeze,PlayChase,
    Feed,Diary,Focus,Care,Social,StopMeal,FocusPause,FocusExtend,FocusCustom,FocusRest,FocusAntics,
    Focus15,Focus25,Focus45,Focus60,FocusJobs,PlayIdolBloom,PlaySwing,PlayWard,
    AutoStart,RemoveRole,ExportSave,ImportSave,RecoverSave,OpenFolder,ReleaseNotes,
    CheckUpdate,GetUpdate,InstallUpdate,Automatic,RemindOnly,ManualCheck,ToggleReminder,
    Move=100,Zoom=1000,Alpha=2000
};
constexpr const wchar_t* roleNames[]{L"经典园丁",L"偶像园丁",L"宁芙奖园丁",L"异想Hello Kitty",L"维丽斯",L"初晴",L"郁金香之梦"};
constexpr int appIcon=101;
constexpr int roleIcons[]{appIcon,103,104,109,111,113,117};
static_assert(roleIcons[costumeIndex(int(Costume::Classic))]==appIcon);
static_assert(std::size(roleNames)==costumeCount && std::size(roleIcons)==std::size(roleNames));
static_assert(Tulip-Classic==costumeCount-1 && AddTulip-AddClassic==Tulip-Classic);
#ifdef GARDENER_PIXEL
#include "interaction_pages.inl"
#endif

class App:private FrameClock {
    HWND hwnd=nullptr;
    DWORD coordinator=0;
    unsigned slot=0;
    bool removed=false;
    Garden garden;
    Pet& pet=garden.pet;
    Preferences prefs;
    Surface surface;
    Speech speech;
    FoodTray snacks;
    NOTIFYICONDATAW tray{};
    const UINT taskbar=RegisterWindowMessageW(L"TaskbarCreated");
    bool hidden=false,modal=false,ready=false,trayReady=false,pass=false;
    bool down=false,dragged=false,twice=false,tracking=false,warned=false;
    DragMotion drag;
    POINT press{},origin{};
    Area area{};
    int hz=60,size=defaultSize;
    double lastTick=0;
    Scene painted=Scene::Still;
    int reuse=0;
#ifdef GARDENER_PIXEL
    interaction::Panel news;
    std::unique_ptr<updates::Visitor> visitor;
    Scene showcased=Scene::Idle;
    std::shared_ptr<updates::Channel> updateChannel;
#include "companionship.inl"
#include "data_menu.inl"
#include "interaction.inl"
#include "update_ui.inl"
#endif
    std::wstring skinPath() const {return prefs.directory+L"\\portrait.png";}
    void save() {
        KillTimer(hwnd,persist);
        if(!prefs.save(pet) && !warned) {
            warned=true;
            MessageBoxW(hwnd,L"无法保存园丁的本地设置。",title,MB_ICONWARNING);
        }
    }
    void place(bool home=false) {
        int old=size;
        size=MulDiv(defaultSize*prefs.zoom,GetDpiForWindow(hwnd),9600);
        HMONITOR monitor;
        if(home) {
            monitor=MonitorFromPoint({0,0},MONITOR_DEFAULTTOPRIMARY);
            area=workArea(monitor);
            pet.x=area.right-size-100;pet.y=area.bottom-size;
        } else {
            pet.x+=(old-size)*.5;pet.y+=old-size;
            RECT rect{LONG(pet.x),pet.y,LONG(pet.x)+size,pet.y+size};
            monitor=MonitorFromRect(&rect,MONITOR_DEFAULTTONEAREST);
            area=workArea(monitor);
        }
        hz=displayRate(hwnd);
        pet.constrain(area,size);
    }
    void refresh(double dt=0) {
#ifdef GARDENER_PIXEL
        if(news.visible() && (!onDesk() || down || hasFocus() || garden.asleep() || plate.id ||
            garden.flying() || speech.active() || (garden.scene!=showcased && garden.scene!=Scene::Idle)))
            endGreeting();
        if(visitor && (!news.visible() || !visitor->tick(dt,area,BYTE(prefs.opacity*255/100))))endGreeting();
        report();
        if(quick.visible() && (panelScene!=garden.scene ||
            (quick.current()==interaction::Main && hasFocus() && !shared->session.rest &&
             panelFocusMinutes!=shared->focusedMinutes(companion::awakeTime()))))syncQuick();
#endif
        bool force=dt==0;
        int desired=down?Pet::motionFps:garden.rate();
#ifdef GARDENER_PIXEL
        if(visitor)desired=std::max(visitor->rate(),desired);
#endif
        // Keep a whole number of display intervals per rendered pose.
        // E.g. on a 165 Hz monitor animate at 82.5 Hz with no timer drift.
        int step=1;
        if(desired==120) {
            desired=hz;
            step=(hz+99)/100;
        }
        if(speech.active())desired=std::max(desired,30);
        int target=hidden||modal?0:std::min(hz,desired);
        if(fps!=target || divider!=step) {
            fps=target;divider=step;lastTick=secondsNow();
            deadline=fps ? lastTick+double(divider)/fps : 0;
            reuse=0;
        }
        if(hidden||modal || !ready)return;
        auto f=garden.frame();
        f.live=pixelEdition;
        double x=pet.x,y=pet.y-std::min(f.lift()*size,double(std::max(0,pet.y-area.top)));
        POINT pos{LONG(std::round(x)),LONG(std::round(y))};
        BYTE opacity=BYTE(prefs.opacity*255/100);
        speech.follow(dt,pos,size,area,opacity);
        // Publish translations at the start of every high-refresh tick.
        // Waiting for the new pose on alternate ticks introduces judder.
        int skip=(down || garden.flying() || garden.scene==Scene::Jump) ? std::max(0,(fps+47)/96-1):0;
        if(!force && garden.scene==painted && skip) {
            SetWindowPos(hwnd,nullptr,pos.x,pos.y,0,0,SWP_NOACTIVATE|SWP_NOSIZE|SWP_NOZORDER);
            if(reuse>0){--reuse;return;}
        }
        if(!surface.draw(hwnd,size,pos,f,float(x-pos.x),float(y-pos.y),opacity)) {
            PostMessageW(hwnd,WM_CLOSE,0,0);
        }
        if constexpr(pixelEdition)snacks.follow(hwnd,garden,size);
#ifdef GARDENER_PIXEL
        if(badge.visible())badge.follow(pos.x+size/2,clockBottom());
#endif
        painted=garden.scene;
        reuse=skip;
    }
    void clickThrough(bool on) {
        pass=on && trayReady;
        auto ex=GetWindowLongPtrW(hwnd,GWL_EXSTYLE);
        SetWindowLongPtrW(hwnd,GWL_EXSTYLE,pass?ex|WS_EX_TRANSPARENT:ex&~LONG_PTR(WS_EX_TRANSPARENT));
    }
    void show(bool visible) {
        if constexpr(pixelEdition)snacks.cancel(garden);
#ifdef GARDENER_PIXEL
        endGreeting();
        quick.close();
        if(!visible){interrupt();journal.close();lessons.close();badge.close();}
#endif
        hidden=!visible && trayReady;
        speech.hide();
        if(!hidden)place();
        refresh();
        ShowWindow(hwnd,hidden?SW_HIDE:SW_SHOWNOACTIVATE);
    }
    void addTray() {
        trayReady=Shell_NotifyIconW(NIM_ADD,&tray)||Shell_NotifyIconW(NIM_MODIFY,&tray);
        if(!trayReady) {clickThrough(false);show(true);}
    }
    void identify() {
        if constexpr(pixelEdition) {
            const wchar_t* label=surface.artist.custom()?L"自定义立绘":
                roleNames[costumeIndex(prefs.costume)];
            auto name=std::wstring(label)+L" · "+std::to_wstring(slot+1)+L"（像素版）";
            SetWindowTextW(hwnd,name.c_str());
            tray.hIcon=LoadIconW(GetModuleHandleW(nullptr),MAKEINTRESOURCEW(roleIcons[costumeIndex(prefs.costume)]));
            wcscpy_s(tray.szTip,name.c_str());
            wcscat_s(tray.szTip,L" · ");
            wcscat_s(tray.szTip,garden.temperament());
            wcscat_s(tray.szTip,L"  |  右键管理角色");
            if(trayReady)Shell_NotifyIconW(NIM_MODIFY,&tray);
        }
    }
    void talk() {
        if(hidden)show(true);
#ifdef GARDENER_PIXEL
        interrupt();
#endif
        garden.play(garden.status==Status::Working?Scene::Read:Scene::Wave);
#ifdef GARDENER_PIXEL
        rememberOrTalk();
#else
        speech.say(hwnd,garden.say());
#endif
    }
    void begin(bool dbl) {
        if(modal||down||pass||hidden)return;
#ifdef GARDENER_PIXEL
        quick.close();
#endif
        if constexpr(pixelEdition)snacks.cancel(garden);
        down=true;dragged=false;twice=dbl;
        press=cursor();
#ifdef GARDENER_PIXEL
        armTouch();
#endif
        drag.begin(press.x,press.y,secondsNow());
        RECT rect{};GetWindowRect(hwnd,&rect);origin={rect.left,rect.top};
        SetCapture(hwnd);
        refresh();
    }
    void move() {
        POINT pt=cursor();
        drag.sample(pt.x,pt.y,secondsNow());
        int dx=pt.x-press.x,dy=pt.y-press.y;
        if(!dragged) {
            if(std::abs(dx)<GetSystemMetrics(SM_CXDRAG)&&std::abs(dy)<GetSystemMetrics(SM_CYDRAG))return;
#ifdef GARDENER_PIXEL
            interrupt();preview=false;
#endif
            dragged=true;speech.hide();garden.play(Scene::Carry);
        }
        pet.x=origin.x+dx;pet.y=origin.y+dy;
        pet.pose.lean=std::clamp(-drag.velocity().x/(size*7.),-1.,1.);
    }
    void end(bool cancel) {
        if(!down)return;
        if(!cancel)move();
        // Resolve the double-click on release: a second press may become a drag.
        if(!dragged && garden.asleep()){
            if(!cancel && twice)garden.toggleRest();
            cancel=true;
        }
#ifdef GARDENER_PIXEL
        if(!cancel)previewTouch();
        if(finishTouch(cancel))cancel=true;
        const bool chooseStudy=!cancel && !dragged && reading();
        if(!cancel && !dragged && !chooseStudy)interrupt();
#endif
        down=false;
        if(GetCapture()==hwnd)ReleaseCapture();
        if(dragged){
            place();garden.release(cancel?Velocity{}:drag.velocity(),size);
            if(!garden.flying())SetTimer(hwnd,persist,650,nullptr);
        }
#ifdef GARDENER_PIXEL
        else if(chooseStudy)chooseLesson();
#endif
        else if(!cancel) {
            if(twice){speech.hide();garden.play(Scene::Jump);}
            else talk();
        }
        dragged=false;lastTick=secondsNow();
        refresh();
    }
    void frame(double scheduled) {
        if(down) {
            int button=GetSystemMetrics(SM_SWAPBUTTON)?VK_RBUTTON:VK_LBUTTON;
            if(!(GetAsyncKeyState(button)&0x8000)){end(false);return;}
            move();
        }
        const double dt=std::clamp(scheduled-lastTick,0.,.2);
        lastTick=std::max(scheduled,lastTick);
        POINT pt=cursor();
        bool flying=garden.flying();
        if constexpr(pixelEdition)snacks.poll(garden,pt,size,dt);
#ifdef GARDENER_PIXEL
        garden.blueFlowers=entryScene()==Scene::WilisBloom;
        garden.nymph=entryScene()==Scene::NymphEntry;
        garden.chuqing=entryScene()==Scene::ChuqingEntry;
        accompany(dt,pt);
#else
        if(!down||dragged)garden.tick(dt,area,size,(pt.x-pet.x-size*.5)/size,(pt.y-pet.y-size*.5)/size);
#endif
        if(flying&&!garden.flying())SetTimer(hwnd,persist,650,nullptr);
        refresh(dt);
    }
    void importImage() {
        wchar_t file[MAX_PATH]{};
        OPENFILENAMEW picker{};
        picker.lStructSize=sizeof(picker);picker.hwndOwner=hwnd;
        picker.lpstrFilter=L"PNG (*.png)\0*.png\0\0";picker.lpstrFile=file;picker.nMaxFile=MAX_PATH;
        picker.lpstrTitle=L"导入静态透明立绘（仅跟随身体位移和倾斜）";
        picker.Flags=OFN_FILEMUSTEXIST|OFN_PATHMUSTEXIST|OFN_NOCHANGEDIR;
        if(!GetOpenFileNameW(&picker))return;
        if(!surface.artist.load(file)) {
            MessageBoxW(hwnd,L"请使用有效的 PNG，最长边不超过 4096 像素，且不超过 1200 万像素。",title,MB_ICONWARNING);
            return;
        }
        save();
        auto tmp=prefs.directory+L"\\portrait.tmp";
        if(prefs.directory.empty() || !CopyFileW(file,tmp.c_str(),FALSE) ||
           !MoveFileExW(tmp.c_str(),skinPath().c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_COPY_ALLOWED)) {
            MessageBoxW(hwnd,L"立绘只在本次运行中生效。",title,MB_ICONWARNING);
        } else if(!prefs.usePortrait) {
            prefs.usePortrait=true;save();
        }
        identify();
        garden.play(Scene::Idle);
    }
    Scene entryScene() const {
        if constexpr(pixelEdition) {
            if(surface.artist.custom())return Scene::Idle;
            if(prefs.costume==int(Costume::Idol))return Scene::IdolEntry;
            if(prefs.costume==int(Costume::Tulip))return Scene::TulipEntry;
            if(prefs.costume==int(Costume::Nymph))return Scene::NymphEntry;
            if(prefs.costume==int(Costume::Chuqing))return Scene::ChuqingEntry;
            if(prefs.costume==int(Costume::Wilis))return Scene::WilisBloom;
            if(prefs.costume==int(Costume::Kitty))return Scene::KittyEntry;
        }
        return Scene::Idle;
    }
    bool hasEntry() const {
        return entryScene()!=Scene::Idle;
    }
    void command(UINT id,startup::State login) {
        if(garden.asleep() && (id==Talk || id==Feed || id==ReplayEntry || id==PlayIdolBloom ||
           id==PlayBreeze || id==PlayChase || id==PlaySwing || id==PlayWard ||
           (id>=Move && id<Zoom)))return;
#ifdef GARDENER_PIXEL
        if(companyCommand(id))return;
#endif
        if constexpr(pixelEdition) {
            if(id==Feed) {
                if(!hidden && !pass && !surface.artist.custom())
                    snacks.open(hwnd,garden,area,size);
                return;
            }
        }
        if(id==Quit){
            if constexpr(pixelEdition)PostThreadMessageW(coordinator,exitAll,0,0);
            else DestroyWindow(hwnd);
            return;
        }
        if constexpr(pixelEdition) {
            if(id>=AddClassic && id<=AddTulip) {
                PostThreadMessageW(coordinator,addRole,MAKEWPARAM(int(costumes[id-AddClassic]),prefs.zoom),
                                   reinterpret_cast<LPARAM>(hwnd));
                return;
            }
            if(id==RemoveRole) {
                removed=true;DestroyWindow(hwnd);return;
            }
        }
        if(id==Hide){show(hidden);return;}
        if(id==Talk)talk();
        if(id==Nap){speech.hide();garden.toggleRest();}
        if(id==Roam) {
            pet.roam=!pet.roam;
            if(!garden.occupied() && garden.status==Status::Idle)garden.play(Scene::Idle);
        }
        if(id==Pin) {
            prefs.top=!prefs.top;
            SetWindowPos(hwnd,prefs.top?HWND_TOPMOST:HWND_NOTOPMOST,0,0,0,0,SWP_NOACTIVATE|SWP_NOMOVE|SWP_NOSIZE);
        }
        if(id==Pass)clickThrough(!pass);
        if(id==Home){clickThrough(false);garden.play(Scene::Idle);place(true);show(true);}
        if(id>=Move && id<Move+std::size(choices)) {
            Scene scene=choices[id-Move].scene;
            if(scene==Scene::Still)garden.notify(Status::Idle);
            garden.perform(scene,area,size);if(hidden)show(true);
        }
        if(id>=Zoom+50 && id<=Zoom+200){prefs.zoom=int(id-Zoom);place();}
        if(id>=Alpha+40 && id<=Alpha+100)prefs.opacity=int(id-Alpha);
        if(id==Import)importImage();
        if constexpr(pixelEdition) {
            if(id==AutoStart) {
                const wchar_t* error=nullptr;
                if(login==startup::State::Conflict)
                    error=L"启动文件夹中已有同名文件，园丁没有改动它。请在 shell:startup 中检查「园丁桌宠（像素版）.lnk」。";
                else if(login==startup::State::Unavailable)
                    error=L"无法读取当前用户的启动文件夹或程序路径。请检查访问权限和路径长度。";
                else if(!startup::Entry::current().set(login==startup::State::Off))
                    error=L"无法更改开机自启动。请检查启动文件夹的访问权限，重新打开菜单查看状态。";
                if(error)MessageBoxW(hwnd,error,title,MB_ICONWARNING);
            }
            if((id==ReplayEntry && hasEntry()) || (id==PlayIdolBloom && entryScene()==Scene::IdolEntry)) {
                garden.play(id==PlayIdolBloom?Scene::IdolBloom:entryScene());
                if(hidden)show(true);
            }
            if((id==PlayBreeze || id==PlayChase) && entryScene()==Scene::ChuqingEntry) {
                garden.play(id==PlayBreeze?Scene::ChuqingBreeze:Scene::ChuqingChase);
                if(hidden)show(true);
            }
            if((id==PlaySwing || id==PlayWard) && entryScene()==Scene::NymphEntry) {
                garden.play(id==PlaySwing?Scene::NymphSwing:Scene::NymphWard);
                if(hidden)show(true);
            }
            if(id>=Classic && id<=Tulip) {
                const auto next=costumes[id-Classic];
                bool changed=prefs.costume!=int(next);
                prefs.costume=int(next);
                surface.artist.costume(next);
                if(changed && hasEntry()) {
                    garden.play(entryScene());
                    if(hidden)show(true);
                } else if(changed && costumeScene(garden.scene))garden.play(Scene::Idle);
                identify();
                save();
            }
        }
        if(id==Original){
            surface.artist.reset();
            identify();
            if(!prefs.directory.empty()&&!DeleteFileW(skinPath().c_str())&&GetLastError()!=ERROR_FILE_NOT_FOUND)
                MessageBoxW(hwnd,L"无法清除本地立绘，下次启动时会重新载入。",title,MB_ICONWARNING);
            garden.play(entryScene());
        }
        if(id==Roam||id==Home||id==Pin||id>=Zoom)save();
    }
    void menu() {
        if(modal||down)return;
#ifdef GARDENER_PIXEL
        endGreeting();
        quick.close();
#endif
        if constexpr(pixelEdition) {
            if(garden.scene==Scene::Offer){snacks.cancel(garden);refresh();return;}
        }
        modal=true;speech.hide();refresh();
        HMENU root=CreatePopupMenu();
        auto item=[&](UINT id,const wchar_t* label,bool checked=false,bool enabled=true){
            AppendMenuW(root,MF_STRING|(checked?MF_CHECKED:0)|(enabled?0:MF_GRAYED),id,label);
        };
        auto line=[&](){AppendMenuW(root,MF_SEPARATOR,0,nullptr);};
        auto choicesMenu=[&](const wchar_t* label,int lo,int hi){
            HMENU list=CreatePopupMenu();
            for(int i=lo;i<hi;++i)
                AppendMenuW(list,MF_STRING|(garden.scene==choices[i].scene?MF_CHECKED:0),Move+i,
                            choices[i].scene==Scene::Still && surface.artist.custom()?L"固定立绘":choices[i].label);
            AppendMenuW(root,MF_POPUP|(garden.asleep()?MF_GRAYED:0),reinterpret_cast<UINT_PTR>(list),label);
        };
        auto options=[&](const wchar_t* label,UINT base,int selected,std::initializer_list<int> values) {
            HMENU list=CreatePopupMenu();
            for(int v:values) {
                auto text=std::to_wstring(v)+L"%";
                AppendMenuW(list,MF_STRING|(v==selected?MF_CHECKED:0),base+v,text.c_str());
            }
            AppendMenuW(root,MF_POPUP,reinterpret_cast<UINT_PTR>(list),label);
        };
        item(Talk,L"和艾玛说话",false,!garden.asleep());
#ifdef GARDENER_PIXEL
        item(Feed,L"投喂…",false,shared && onDesk() && !garden.asleep() && !reading() && (plate.id || garden.canFeed()));
        companyMenu(root);
#endif
        unsigned count=1;
        if constexpr(pixelEdition) {
            // A second window may be visible before its first settings
            // write completes. Count real windows, including hidden pets.
            count=0;
            HWND h=nullptr;
            while((h=FindWindowExW(nullptr,h,windowClass,nullptr))!=nullptr) {
                DWORD pid=0;
                GetWindowThreadProcessId(h,&pid);
                if(pid==GetCurrentProcessId())++count;
            }
            HMENU roles=CreatePopupMenu();
            for(unsigned i=0;i<std::size(roleNames);++i)
                AppendMenuW(roles,MF_STRING,AddClassic+i,roleNames[i]);
            bool full=count>=Roster::capacity;
            AppendMenuW(root,MF_POPUP|(full?MF_GRAYED:0),reinterpret_cast<UINT_PTR>(roles),
                        full?L"添加角色（已满）":L"添加角色");
            HMENU wardrobe=CreatePopupMenu();
            AppendMenuW(wardrobe,MF_STRING,Tulip,L"郁金香之梦");
            AppendMenuW(wardrobe,MF_STRING,Chuqing,L"初晴");
            AppendMenuW(wardrobe,MF_STRING,Wilis,L"维丽斯");
            AppendMenuW(wardrobe,MF_STRING,Kitty,L"异想Hello Kitty");
            AppendMenuW(wardrobe,MF_STRING,Nymph,L"宁芙奖");
            AppendMenuW(wardrobe,MF_STRING,Idol,L"偶像系列");
            AppendMenuW(wardrobe,MF_STRING,Classic,L"经典园丁");
            CheckMenuRadioItem(wardrobe,Classic,Tulip,Classic+costumeIndex(prefs.costume),MF_BYCOMMAND);
            AppendMenuW(root,MF_POPUP|(surface.artist.custom()?MF_GRAYED:0),
                        reinterpret_cast<UINT_PTR>(wardrobe),L"皮肤");
            if(!garden.asleep() && entryScene()==Scene::IdolEntry) {
                item(ReplayEntry,L"偶像 · 星光开场",garden.scene==Scene::IdolEntry);
                item(PlayIdolBloom,L"偶像 · 荆棘花绽",garden.scene==Scene::IdolBloom);
            } else if(!garden.asleep() && entryScene()==Scene::NymphEntry) {
                item(ReplayEntry,L"宁芙奖 · 踏花迎夏",garden.scene==Scene::NymphEntry);
                item(PlaySwing,L"宁芙奖 · 花藤秋千",garden.scene==Scene::NymphSwing);
                item(PlayWard,L"宁芙奖 · 花灵守护",garden.scene==Scene::NymphWard);
            } else if(!garden.asleep() && entryScene()==Scene::TulipEntry) {
                item(ReplayEntry,L"郁金香之梦 · 采露献花",garden.scene==Scene::TulipEntry);
            } else if(!garden.asleep() && entryScene()==Scene::ChuqingEntry) {
                item(ReplayEntry,L"初晴 · 伞下飞花",garden.scene==Scene::ChuqingEntry);
                item(PlayBreeze,L"初晴 · 扶帽回眸",garden.scene==Scene::ChuqingBreeze);
                item(PlayChase,L"初晴 · 追风拾帽",garden.scene==Scene::ChuqingChase);
            } else if(!garden.asleep() && hasEntry())item(ReplayEntry,entryScene()==Scene::WilisBloom?L"维丽斯 · 蓝花之舞":L"重播专属出场");
        }
        choicesMenu(L"个性动作",0,16);
        choicesMenu(L"日常动作",16,int(std::size(choices)));
        item(Nap,garden.asleep()?L"叫醒":L"休息");
        line();
        auto login=startup::State::Off;
        if constexpr(pixelEdition) {
            login=startup::Entry::current().state();
            bool elsewhere=login==startup::State::OtherPath;
            item(AutoStart,elsewhere?L"开机自启动（其他路径）":L"开机自启动",
                 login==startup::State::On || elsewhere);
        }
        item(Roam,L"自动活动",pet.roam);
        item(Pin,L"保持置顶",prefs.top);
        item(Pass,L"鼠标穿透（从托盘恢复）",pass,trayReady);
        options(L"大小",Zoom,prefs.zoom,{50,75,100,125,150,200});
        options(L"不透明度",Alpha,prefs.opacity,{40,60,80,100});
        line();
        item(Import,L"导入静态 PNG…");
        if(surface.artist.custom())item(Original,L"恢复园丁模型");
        item(Home,L"回到主屏右下角");
        item(Hide,hidden?L"显示园丁":L"隐藏",false,trayReady);
        if(count>1)item(RemoveRole,L"收起此角色");
        item(Quit,count>1?L"全部退出":L"退出园丁");
        POINT pt=cursor();SetForegroundWindow(hwnd);
        UINT choice=TrackPopupMenu(root,TPM_RETURNCMD|TPM_RIGHTBUTTON|TPM_NONOTIFY,pt.x,pt.y,0,hwnd,nullptr);
        DestroyMenu(root);
        if(ready) {
            PostMessageW(hwnd,WM_NULL,0,0);
            command(choice,login);
            modal=false;if(ready)refresh();
        }
    }
    LRESULT handle(UINT msg,WPARAM w,LPARAM l) {
        if(msg==taskbar && ready){addTray();return 0;}
        switch(msg){
#ifdef GARDENER_PIXEL
        case companion::delivered:receiveCompany();return 0;
        case updates::changed:
            if(ready && updateChannel){
                if(news.visible() && !updateChannel->view().remind)endGreeting();
                syncQuick();
            }
            return 0;
        case updates::offer:showNews();return 0;
        case study::input:
            if(w==study::ChooseTime){if(!hasFocus())interactionMenu(interaction::Study);return 0;}
            if(ready && shared && shared->session.id==uint64_t(l))studyInput(UINT(w));
            return 0;
#endif
        case FoodTray::event:
            if constexpr(pixelEdition) {
                if(ready && !modal && !hidden) {
                    snacks.input(garden,UINT(w),l,size);
                    refresh();
                }
            }
            return 0;
        case WM_TIMER:
            KillTimer(hwnd,w);
            if(w==persist && !down && !garden.flying())save();
            if(w==relocate && !down){
                if constexpr(pixelEdition)snacks.cancel(garden);
                place();refresh();
            }
            return 0;
        case WM_DPICHANGED:case WM_SETTINGCHANGE:case WM_DISPLAYCHANGE:
#ifdef GARDENER_PIXEL
            endGreeting();
            quick.close();
#endif
            if(ready)SetTimer(hwnd,relocate,180,nullptr);
            return 0;
        case WM_LBUTTONDOWN:case WM_LBUTTONDBLCLK:begin(msg==WM_LBUTTONDBLCLK);return 0;
        case WM_MOUSEMOVE:
            if(down)move();
            else if(!tracking&&!pass) {
                TRACKMOUSEEVENT event{sizeof(event),TME_LEAVE|TME_HOVER,hwnd,630};
                tracking=TrackMouseEvent(&event)!=FALSE;
            }
            return 0;
        case WM_MOUSELEAVE:tracking=false;return 0;
        case WM_MOUSEHOVER:
            if(!down&&!modal&&!hidden&&!pass&&garden.scene==Scene::Idle) {
                garden.play(Scene::Nod);refresh();
            }
            return 0;
        case WM_LBUTTONUP:end(false);return 0;
        case WM_CANCELMODE:
            if constexpr(pixelEdition)snacks.cancel(garden);
            end(true);return 0;
        case WM_CAPTURECHANGED:end(true);return 0;
        case WM_RBUTTONUP:
#ifdef GARDENER_PIXEL
            interactionMenu();
#else
            menu();
#endif
            return 0;
        case WM_MOUSEACTIVATE:return MA_NOACTIVATE;
        case trayEvent:
            if(l==WM_RBUTTONUP)menu();
            if(l==WM_LBUTTONUP)show(hidden);
            return 0;
        case restore:clickThrough(false);show(true);return 0;
        case rosterWarning:
            MessageBoxW(hwnd,w?L"暂时无法添加角色。":L"无法保存同屏角色，下次启动可能需要重新添加。",
                        title,MB_ICONWARNING);
            return 0;
        case signal:
            if(w<=WPARAM(Status::Done)){
#ifdef GARDENER_PIXEL
                external=Status(w);
                externalUntil=secondsNow()+(external==Status::Working?1800:external==Status::Done?5:0);
                if(quiet){report();return 0;}
                stopAct();
#endif
                garden.notify(Status(w));
                if(!hidden&&!garden.occupied()&&w)speech.say(hwnd,garden.say());
                refresh();
            }
            return 0;
        case WM_ENDSESSION:
            if(ready && w){
                prefs.save(pet);
#ifdef GARDENER_PIXEL
                if(port)port->flush();
#endif
            }
            return 0;
        case WM_DESTROY:
#ifdef GARDENER_PIXEL
            endGreeting();quick.close();lessons.close();badge.close();
#endif
            if(ready){
                if constexpr(pixelEdition)snacks.cancel(garden);
                ready=false;fps=0;prefs.save(pet);
                Shell_NotifyIconW(NIM_DELETE,&tray);
            }
            PostQuitMessage(0);return 0;
        }
        return DefWindowProcW(hwnd,msg,w,l);
    }
    static LRESULT CALLBACK route(HWND h,UINT msg,WPARAM w,LPARAM l) {
        auto* app=reinterpret_cast<App*>(GetWindowLongPtrW(h,GWLP_USERDATA));
        if(msg==WM_NCCREATE) {
            app=static_cast<App*>(reinterpret_cast<CREATESTRUCTW*>(l)->lpCreateParams);
            app->hwnd=h;
            SetWindowLongPtrW(h,GWLP_USERDATA,reinterpret_cast<LONG_PTR>(app));
        }
        return app?app->handle(msg,w,l):DefWindowProcW(h,msg,w,l);
    }
public:
    explicit App(unsigned index=0):slot(index),
        garden(unsigned(std::chrono::steady_clock::now().time_since_epoch().count())^GetCurrentThreadId(),index) {}
#ifdef GARDENER_PIXEL
    void attach(companion::Port& endpoint,std::shared_ptr<updates::Channel> channel={}){
        updateChannel=std::move(channel);port=&endpoint;initCompany();
    }
#endif
    static bool registerClass(HINSTANCE instance) {
#ifdef GARDENER_PIXEL
        if(!interaction::Panel::registerClass(instance))return false;
#endif
        if constexpr(pixelEdition) {
            if(!FoodTray::registerClass(instance))return false;
        }
        WNDCLASSW wc{};
        wc.style=CS_DBLCLKS;wc.lpfnWndProc=route;wc.hInstance=instance;
        wc.hCursor=LoadCursorW(nullptr,IDC_HAND);
        wc.hIcon=LoadIconW(instance,MAKEINTRESOURCEW(appIcon));
        wc.lpszClassName=windowClass;
        return RegisterClassW(&wc)!=0;
    }
    int run(HINSTANCE instance,Preferences settings,DWORD owner=0,bool added=false) {
        if(!surface.artist.ready())return 1;
        coordinator=owner;
        prefs=std::move(settings);
        surface.artist.pixelStyle(pixelEdition);
        if constexpr(pixelEdition) {
            const auto skin=costumeFrom(prefs.costume);
            prefs.costume=int(skin);
            surface.artist.costume(skin);
        }
        if(prefs.usePortrait && !prefs.directory.empty() &&
           GetFileAttributesW(skinPath().c_str())!=INVALID_FILE_ATTRIBUTES)
            surface.artist.load(skinPath());
        pet.roam=prefs.roam;
        DWORD ex=WS_EX_LAYERED|WS_EX_TOOLWINDOW|WS_EX_NOACTIVATE;
        if(prefs.top)ex|=WS_EX_TOPMOST;
        if(!CreateWindowExW(ex,windowClass,title,WS_POPUP,
            prefs.x,prefs.y,size,size,nullptr,nullptr,instance,this))return 1;
        pet.x=prefs.x;pet.y=prefs.y;
        size=MulDiv(defaultSize*prefs.zoom,GetDpiForWindow(hwnd),9600);
        place(!prefs.pinned);
        if constexpr(pixelEdition) {
            if(!prefs.pinned) {
                pet.x=area.left+100;
                pet.constrain(area,size);
            }
        }
        tray.cbSize=sizeof(tray);tray.hWnd=hwnd;tray.uID=1;tray.uFlags=NIF_ICON|NIF_MESSAGE|NIF_TIP;
        tray.uCallbackMessage=trayEvent;tray.hIcon=LoadIconW(instance,MAKEINTRESOURCEW(appIcon));
        wcscpy_s(tray.szTip,title);
        wcscat_s(tray.szTip,L"  |  右键选择动作");
        identify();
        if(hasEntry())garden.play(entryScene());
        ready=true;addTray();show(true);
        if(added)save();
        if(coordinator)PostThreadMessageW(coordinator,joined,slot,reinterpret_cast<LPARAM>(hwnd));
#ifdef GARDENER_PIXEL
        // Report again after registration, even if the first paint preceded join.
        reported={};report();
#endif
        messageLoop(hwnd,[this](double scheduled){frame(scheduled);});
        return removed?2:0;
    }
};

#ifdef GARDENER_PIXEL
// A modal popup or image picker must only pause its own character. Each
// window owns its message pump and frame timer. The coordinator sleeps
// between membership changes and is the sole writer of layout.ini.
class Desktop {
    struct Worker {std::thread thread;HWND window=nullptr;};
    std::array<Worker,Roster::capacity> roles;
    Roster roster;
    companion::Dispatch dispatch;
    updates::Manager updater;
    bool installing=false;
    bool updateTick(){
        return updater.tick(dispatch.updateBusy(),[&](){
            for(auto& r:roles)if(r.window)PostMessageW(r.window,updates::changed,0,0);
        },[&](){
            auto& channel=*updater.channel;
            std::lock_guard<std::mutex> guard(channel.lock);
            auto demo=channel.welcome?updates::resolve(channel.showcase):updates::Demo{};
            channel.occupied={};
            unsigned candidates[8]{},n=0;
            bool matching=false;
            for(unsigned i=0;i<roles.size();++i){
                if(demo.costume>=0 && roles[i].window && IsWindowVisible(roles[i].window))
                    GetWindowRect(roles[i].window,&channel.occupied[i]);
                if(!roles[i].window || !dispatch.canNotify(i))continue;
                bool fits=demo.costume>=0 && dispatch.costume(i)==demo.costume;
                if(fits && !matching){matching=true;n=0;}
                if(!matching || fits)candidates[n++]=i;
            }
            if(!n)return false;
            auto i=candidates[(GetTickCount64()>>4)%n];
            channel.invited.fill(false);
            channel.invited[i]=PostMessageW(roles[i].window,updates::offer,0,0)!=FALSE;
            return channel.invited[i];
        });
    }
    unsigned running=0;
    bool quitting=false;

    void warn(bool launchFailure) {
        // Keep modal UI off the coordinator's thread message queue.
        for(auto& role:roles)if(role.window && PostMessageW(role.window,rosterWarning,launchFailure,0))break;
    }
    void remember(unsigned next) {
        if(!next || next==roster.active)return;
        roster.active=next;
        if(!roster.save())warn(false);
    }
    void launch(unsigned index,HWND source=nullptr,WPARAM options=0) {
        Preferences settings;
        settings.costume=int(Costume::Idol);
        settings.load(Roster::folder(settingsFolder,index).c_str());
        if(source) {
            RECT origin{};
            if(!GetWindowRect(source,&origin))return;
            auto monitor=MonitorFromWindow(source,MONITOR_DEFAULTTONEAREST);
            settings.zoom=std::clamp(int(HIWORD(options)),50,200);
            int size=MulDiv(defaultSize*settings.zoom,GetDpiForWindow(source),9600);
            std::array<RECT,Roster::capacity> occupied{};
            for(unsigned i=0;i<roles.size();++i) {
                HWND h=roles[i].window;
                if(h && IsWindowVisible(h))GetWindowRect(h,&occupied[i]);
            }
            auto pos=Roster::beside(origin,workArea(monitor),size,occupied);
            settings.x=pos.x;settings.y=pos.y;settings.pinned=true;
            settings.costume=LOWORD(options);
            settings.usePortrait=false;
        }
        DWORD owner=GetCurrentThreadId();
        try {
            auto* port=&dispatch.ports[index];
            port->reset(owner);
            roles[index].thread=std::thread([owner,index,port,channel=updater.channel,added=source!=nullptr,prefs=std::move(settings)]() mutable {
                int result=1;
                {
                    App app(index);app.attach(*port,channel);
                    result=app.run(GetModuleHandleW(nullptr),std::move(prefs),owner,added);
                }
                PostThreadMessageW(owner,finished,index,result);
            });
            running|=1u<<index;
        } catch(const std::system_error&) {
            warn(true);
        }
    }
public:
    int run(HANDLE updated=nullptr) {
        MSG msg{};
        PeekMessageW(&msg,nullptr,0,0,PM_NOREMOVE); // Create the thread message queue before launching pets.
        Preferences root;
        root.load(settingsFolder);
        if(!root.directory.empty())CreateDirectoryW(root.directory.c_str(),nullptr);
        if(updater.open(root.directory,updated!=nullptr))return 0;
        auto opened=dispatch.open(root.directory);
        if(opened!=companion::Load::Fresh && opened!=companion::Load::Loaded){
            if(updated)return 1;
            MessageBoxW(nullptr,opened==companion::Load::Busy?
                L"另一个登录会话正在使用这本日记，请先关闭那里的园丁。":
                opened==companion::Load::Newer?
                L"这份存档来自更新的版本，已停止加载。请使用新版园丁打开，原文件未被覆盖。":
                L"无法安全加载或备份陪伴存档。请检查磁盘空间、目录权限及备份。\n\n"
                L"%LOCALAPPDATA%\\EmmaWoodsPixel",title,MB_ICONWARNING);
            return 0;
        }
        if(dispatch.recovered())MessageBoxW(nullptr,
            L"已从可用副本恢复陪伴存档，请核对最近的日记。可在「设置 → 数据管理」中选择其他备份。",
            title,MB_ICONINFORMATION);
        roster.load(root.directory);
        for(unsigned i=0;i<roles.size();++i)if(roster.active&(1u<<i))launch(i);
        if(!running)return 1;
        while(running) {
            int result=GetMessageW(&msg,nullptr,0,0);
            if(result>0 && msg.hwnd) {
                TranslateMessage(&msg);DispatchMessageW(&msg);
                continue;
            }
            if(result>0 && (msg.message==updates::wake ||
               (msg.message==WM_TIMER && updater.isTimer(msg.wParam)))){
                if(quitting || !updateTick())continue;
                installing=true;msg.message=exitAll;
            }
            if(result<=0 || msg.message==exitAll) {
                quitting=true;
                for(auto& role:roles)if(role.window)PostMessageW(role.window,WM_CLOSE,0,0);
                continue;
            }
            if(msg.message==companion::incoming || msg.message==WM_TIMER){
                dispatch.pump();continue;
            }
            if(msg.message==addRole && !quitting) {
                unsigned index=Roster::vacancy(running);
                if(index<roles.size() && msg.lParam)launch(index,reinterpret_cast<HWND>(msg.lParam),msg.wParam);
            } else if(msg.wParam>=roles.size() || !roles[msg.wParam].thread.joinable()) {
                continue;
            } else if(msg.message==joined) {
                unsigned index=unsigned(msg.wParam);
                HWND window=reinterpret_cast<HWND>(msg.lParam);
                roles[index].window=window;
                dispatch.join(index,window);dispatch.pump();
                if(updated && std::all_of(roles.begin(),roles.end(),[](const Worker& r){
                    return !r.thread.joinable() || r.window;
                })){
                    if(dispatch.checkpointUpgrade()){
                        SetEvent(updated);updated=nullptr;
                    }else PostThreadMessageW(GetCurrentThreadId(),exitAll,0,0);
                }
                remember(roster.active|(1u<<index));
                if(quitting)PostMessageW(window,WM_CLOSE,0,0);
            } else if(msg.message==finished) {
                unsigned index=unsigned(msg.wParam);
                auto& role=roles[index];
                role.thread.join();
                dispatch.leave(index);
                role.window=nullptr;
                running&=~(1u<<index);
                if(msg.lParam==2)remember(roster.active&~(1u<<index));
                if(msg.lParam==1) {
                    if(!running){finish();return 1;}
                    warn(true);
                }
            }
        }
        if(finish() && installing){
            if(!dispatch.cleanSave() || !updates::launchHelper(updater.files))
                MessageBoxW(nullptr,L"更新未能启动，原程序仍可使用。",title,MB_ICONWARNING);
        }
        return 0;
    }
private:
    bool finish(){
        while(!dispatch.close()){
            if(MessageBoxW(nullptr,L"存档和应急副本都未能写入。请检查磁盘空间和权限后重试。\n"
                L"取消将退出，最近的进度可能丢失。",title,MB_RETRYCANCEL|MB_ICONWARNING)!=IDRETRY)return false;
        }
        return true;
    }
};
#endif

void notifyWindows(UINT message,WPARAM value=0) {
    struct Event {UINT message;WPARAM value;} event{message,value};
    EnumWindows([](HWND hwnd,LPARAM data)->BOOL {
        auto& e=*reinterpret_cast<Event*>(data);
        wchar_t name[96]{};
        if(GetClassNameW(hwnd,name,96) && wcscmp(name,windowClass)==0)
            PostMessageW(hwnd,e.message,e.value,0);
        return TRUE;
    },reinterpret_cast<LPARAM>(&event));
}
}

int WINAPI wWinMain(HINSTANCE instance,HINSTANCE,PWSTR args,int) {
    using namespace garden;
#ifdef GARDENER_PIXEL
    if(auto parent=updates::argument(args,L"--apply-garden ")){
        Preferences prefs;prefs.load(settingsFolder);
        return updates::apply(updates::Files(prefs.directory),parent);
    }
    updates::Handle updateSignal(updates::argument(args,L"--garden-updated "));
    if(updateSignal)args+=wcslen(args);
#endif
    if(*args){
        WPARAM value=0;
        if(wcscmp(args,L"--working")==0)value=WPARAM(Status::Working);
        else if(wcscmp(args,L"--done")==0)value=WPARAM(Status::Done);
        else if(wcscmp(args,L"--idle")!=0)return 2;
        notifyWindows(garden::signal,value);
        DWORD bytes=0;
        WriteFile(GetStdHandle(STD_OUTPUT_HANDLE),"{}\n",3,&bytes,nullptr);
        return 0;
    }
    auto name=std::wstring(L"Local\\")+windowClass;
    HANDLE mutex=CreateMutexW(nullptr,FALSE,name.c_str());
    if(!mutex)return 1;
    if(GetLastError()==ERROR_ALREADY_EXISTS){
        notifyWindows(restore);
        CloseHandle(mutex);return 0;
    }
    ULONG_PTR token{};Gdiplus::GdiplusStartupInput input;
    int result=1;
    if(Gdiplus::GdiplusStartup(&token,&input,nullptr)==Gdiplus::Ok) {
        if(App::registerClass(instance)) {
#ifdef GARDENER_PIXEL
            Desktop desktop;
            result=desktop.run(updateSignal.h);
#else
            Preferences settings;
            settings.load(settingsFolder);
            App app;result=app.run(instance,std::move(settings));
#endif
        }
    }
    if(token)Gdiplus::GdiplusShutdown(token);
    CloseHandle(mutex);
    if(result && !wcsstr(GetCommandLineW(),L"--garden-updated "))MessageBoxW(nullptr,L"无法启动园丁桌宠。",title,MB_ICONERROR);
    return result;
}
