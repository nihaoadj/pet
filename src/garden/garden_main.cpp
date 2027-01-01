#include "window.h"
#include "feeding_window.h"
#include "play_window.h"
#include "family_window.h"
#include "../preferences.h"
#include "../desktop.h"
#include "startup.h"
#include "roster.h"
#include "dispatch.h"
#include "updates.h"
#include "showcase.h"
#include "journal.h"
#include "study_panel.h"
#include "interaction_window.h"
#include "touch_lines.h"
#include "dialogue.h"
#include <thread>
#include <commdlg.h>
#include <shellapi.h>

namespace garden {
// Preserve the window identity and profile used by existing installations.
constexpr wchar_t windowClass[]=L"EmmaWoods.Gardener.Pixel.Windows.v1";
constexpr wchar_t title[]=L"Gardener";
constexpr wchar_t settingsFolder[]=L"EmmaWoodsPixel";
constexpr UINT trayEvent=WM_APP+1,restore=WM_APP+2,signal=WM_APP+3;
constexpr UINT rosterWarning=WM_APP+4;
// Messages to the desktop's coordinator. No pointers to a pet's mutable
// animation or settings cross thread boundaries.
constexpr UINT joined=WM_APP+10,finished=WM_APP+11,addRole=WM_APP+12,exitAll=WM_APP+13;
constexpr UINT_PTR relocate=1,persist=2;
enum Command:UINT {
    Talk=1,Nap,Roam,Pin,Pass,Home,Hide,Quit,Import,Original,
    Classic,Idol,Nymph,Kitty,Wilis,Chuqing,Tulip,
    AddClassic,AddIdol,AddNymph,AddKitty,AddWilis,AddChuqing,AddTulip,AddLeo,
    ReplayEntry,PlayBreeze,PlayChase,
    Feed,Diary,Focus,Care,Social,StopMeal,FocusPause,FocusExtend,FocusCustom,FocusRest,FocusAntics,
    Focus15,Focus25,Focus45,Focus60,FocusJobs,PlayIdolBloom,PlaySwing,PlayWard,
    AutoStart,RemoveRole,ExportSave,ImportSave,RecoverSave,OpenFolder,
    CheckUpdate,GetUpdate,InstallUpdate,Automatic,RemindOnly,ManualCheck,ToggleReminder,
    FirstReply,SecondReply,KeepTalking,
    TossBall,GuessHand,CatchPetals,DrawFriend,GiveFlower,FollowButterfly,
    LeoNod,LeoWalk,LeoIdle,FamilyHug,
    Move=100,Zoom=1000,Alpha=2000
};
constexpr int appIcon=101;
constexpr int roleIcons[]{appIcon,103,104,109,111,113,117,119};
static_assert(roleIcons[costumeIndex(int(Costume::Classic))]==appIcon);
static_assert(std::size(roleIcons)==characterCount && AddLeo-AddClassic==leoIndex);
static_assert(Tulip-Classic==costumeCount-1 && AddTulip-AddClassic==Tulip-Classic);
constexpr Choice leoChoices[]{{Scene::Nod,L"低头看看"},{Scene::Walk,L"散步"},{Scene::Idle,L"恢复待机"}};
static_assert(LeoIdle-LeoNod+1==std::size(leoChoices) && FamilyHug<Move);
#include "interaction_pages.inl"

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
    interaction::Panel news;
    std::unique_ptr<updates::Visitor> visitor;
    Scene showcased=Scene::Idle;
    std::shared_ptr<updates::Channel> updateChannel;
#include "companionship.inl"
#include "data_menu.inl"
#include "interaction.inl"
#include "update_ui.inl"
    std::wstring skinPath() const {return prefs.directory+L"\\portrait.png";}
    void save() {
        KillTimer(hwnd,persist);
        if(!prefs.save(pet) && !warned) {
            warned=true;
            MessageBoxW(hwnd,L"无法保存角色的本地设置。",title,MB_ICONWARNING);
        }
    }
    void place(bool home=false) {
        int old=size;
        size=roleSize(prefs.costume,prefs.zoom,GetDpiForWindow(hwnd));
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
        if(news.visible() && (!onDesk() || down || hasFocus() || garden.asleep() || plate.id ||
            garden.flying() || speech.active() || (garden.scene!=showcased && garden.scene!=Scene::Idle)))
            endGreeting();
        if(visitor && (!news.visible() || !visitor->tick(dt,area,BYTE(prefs.opacity*255/100))))endGreeting();
        report();
        if(quick.current()!=interaction::Chat && quick.visible() && (panelScene!=garden.scene ||
            (hasHugButton(quick.current()) && panelHugReady!=familyReady()) ||
            (quick.current()==interaction::Main && hasFocus() && !shared->session.rest &&
             panelFocusMinutes!=shared->focusedMinutes(companion::awakeTime()))))syncQuick();
        bool force=dt==0;
        int desired=down?Pet::motionFps:garden.rate();
        if(reaction.active() && !dragged)desired=reaction.continuous()?60:120;
        if(playing() || settling>0)desired=60;
        if(inHug())desired=hug && !actStage?hug->rate():0;
        if(visitor)desired=std::max(visitor->rate(),desired);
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
        if(hidden||modal || !ready || inHug())return;
        auto f=garden.frame();
        f.live=true;
        if(reaction.active() && f.scene==Scene::Idle){
            f.reaction=reaction.sample(secondsNow());
            f.guided=guide.step;
        }
        double x=pet.x,y=pet.y-std::min(f.lift()*size,double(std::max(0,pet.y-area.top)));
        applyPlay(f,x,y);
        POINT pos{LONG(std::round(x)),LONG(std::round(y))};
        BYTE opacity=BYTE(prefs.opacity*255/100);
        speech.follow(dt,pos,size,area,opacity);
        // Publish translations at the start of every high-refresh tick.
        // Waiting for the new pose on alternate ticks introduces judder.
        const int skip=playing() || settling>0?0:touch::skipPoses(fps,(down && !reaction.active()) ||
                                        garden.flying() || garden.scene==Scene::Jump);
        if(!force && garden.scene==painted && skip) {
            SetWindowPos(hwnd,nullptr,pos.x,pos.y,0,0,SWP_NOACTIVATE|SWP_NOSIZE|SWP_NOZORDER);
            if(reuse>0){--reuse;return;}
        }
        if(!surface.draw(hwnd,size,pos,f,float(x-pos.x),float(y-pos.y),opacity)) {
            PostMessageW(hwnd,WM_CLOSE,0,0);
        }else if(playing())presentedPlay(pos,opacity);
        snacks.follow(hwnd,garden,size);
        if(badge.visible())badge.follow(pos.x+size/2,clockBottom());
        painted=garden.scene;
        reuse=skip;
    }
    void clickThrough(bool on) {
        pass=on && trayReady;
        auto ex=GetWindowLongPtrW(hwnd,GWL_EXSTYLE);
        SetWindowLongPtrW(hwnd,GWL_EXSTYLE,pass?ex|WS_EX_TRANSPARENT:ex&~LONG_PTR(WS_EX_TRANSPARENT));
    }
    void show(bool visible) {
        if(inHug()){
            hidden=!visible && trayReady;
            stopAct();
        }
        snacks.cancel(garden);
        endGreeting();
        quick.close();
        if(!visible){end(true);interrupt();journal.close();lessons.close();badge.close();}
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
        const int index=characterIndex(prefs.costume);
        const wchar_t* label=surface.artist.custom()?L"自定义立绘":characterName(index);
        auto name=std::wstring(title)+L" · "+label+L" · "+std::to_wstring(slot+1);
        SetWindowTextW(hwnd,name.c_str());
        tray.hIcon=LoadIconW(GetModuleHandleW(nullptr),MAKEINTRESOURCEW(roleIcons[index]));
        wcscpy_s(tray.szTip,name.c_str());
        wcscat_s(tray.szTip,L" · ");
        wcscat_s(tray.szTip,garden.isLeo()?L"里奥·贝克":garden.temperament());
        wcscat_s(tray.szTip,L"  |  右键管理角色");
        if(trayReady)Shell_NotifyIconW(NIM_MODIFY,&tray);
    }
    void begin(bool dbl) {
        if(modal||down||round.captured()||pass||hidden)return;
        quick.close();
        snacks.cancel(garden);
        press=cursor();
        if(playing() && act.started && round.press(pointer(press),secondsNow())){
            SetCapture(hwnd);refresh();return;
        }
        down=true;dragged=false;twice=dbl;bodyPress=playing();
        if(bodyPress){clearTouch();touchLocked=false;}
        else if(!garden.isLeo())armTouch();
        drag.begin(press.x,press.y,secondsNow());
        RECT rect{};GetWindowRect(hwnd,&rect);origin={rect.left,rect.top};
        SetCapture(hwnd);
        refresh();
    }
    void move() {
        POINT pt=cursor();
        if(touchLocked)return;
        int dx=pt.x-press.x,dy=pt.y-press.y;
        if(!dragged) {
            // A mouse message can arrive after the threshold and before
            // the next display tick. Classify it by elapsed press time.
            const bool pendingHold=!twice && pressedPart.canHold() && reaction.active();
            if((dx || dy) && pendingHold)previewTouch();
            if(!touch::startDrag(dx,dy,GetSystemMetrics(SM_CXDRAG),GetSystemMetrics(SM_CYDRAG),
                                 size,pendingHold,touchLocked)){
                if(!touchLocked)drag.sample(pt.x,pt.y,secondsNow());
                return;
            }
            interrupt();
            dragged=true;speech.hide();garden.play(Scene::Carry);
        }
        drag.sample(pt.x,pt.y,secondsNow());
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
        if(bodyPress && !dragged)cancel=true;
        bodyPress=false;
        if(!cancel)previewTouch();
        if(finishTouch(cancel))cancel=true;
        const bool chooseStudy=!cancel && !dragged && reading();
        if(!cancel && !dragged && !chooseStudy)interrupt();
        down=false;
        if(GetCapture()==hwnd)ReleaseCapture();
        if(dragged){
            place();garden.release(cancel?Velocity{}:drag.velocity(),size);
            if(!garden.flying())SetTimer(hwnd,persist,650,nullptr);
        }
        else if(chooseStudy)chooseLesson();
        else if(!cancel) {
            if(garden.isLeo()){
                if(!garden.occupied())garden.play(Scene::Nod);
            }else if(twice){speech.hide();garden.play(Scene::Jump);}
            else if(!garden.occupied()){
                if(garden.scene==Scene::Idle)garden.play(Scene::Wave);
                speech.say(hwnd,garden.say());
            }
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
        if(act.mode==play::Mode::Hug){
            advanceHug(dt);
        }else if(garden.isLeo()){
            const bool roam=pet.roam;
            if(quick.visible())pet.roam=false;
            if(!down || dragged)garden.tick(dt,area,size,(pt.x-pet.x-size*.5)/size,(pt.y-pet.y-size*.5)/size);
            pet.roam=roam;
        }else{
            snacks.poll(garden,pt,size,dt);
            garden.blueFlowers=entryScene()==Scene::WilisBloom;
            garden.nymph=entryScene()==Scene::NymphEntry;
            garden.chuqing=entryScene()==Scene::ChuqingEntry;
            accompany(dt,pt);
        }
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
        if(surface.artist.custom())return Scene::Idle;
        if(prefs.costume==int(Costume::Idol))return Scene::IdolEntry;
        if(prefs.costume==int(Costume::Tulip))return Scene::TulipEntry;
        if(prefs.costume==int(Costume::Nymph))return Scene::NymphEntry;
        if(prefs.costume==int(Costume::Chuqing))return Scene::ChuqingEntry;
        if(prefs.costume==int(Costume::Wilis))return Scene::WilisBloom;
        if(prefs.costume==int(Costume::Kitty))return Scene::KittyEntry;
        return Scene::Idle;
    }
    bool hasEntry() const {
        return entryScene()!=Scene::Idle;
    }
    void command(UINT id,startup::State login) {
        if(garden.isLeo()){
            if(id>=LeoNod && id<=LeoIdle){
                garden.perform(leoChoices[id-LeoNod].scene,area,size);
                if(hidden)show(true);
                return;
            }
            if(!(id>=AddClassic && id<=AddLeo) && id!=Roam && id!=Pin && id!=Pass && id!=Home &&
               id!=Hide && id!=Quit && id!=RemoveRole && id!=AutoStart && id<Zoom)return;
        }
        if(playing() && id && id!=Care && id!=Social)stopAct();
        if(garden.asleep() && (id==Talk || id==Feed || id==ReplayEntry || id==PlayIdolBloom ||
           id==PlayBreeze || id==PlayChase || id==PlaySwing || id==PlayWard ||
           (id>=Move && id<Zoom)))return;
        if(id==Talk){
            if(hidden)show(true);
            chat(false);
            return;
        }
        if(!garden.isLeo() && companyCommand(id))return;
        if(id==Feed) {
            if(!hidden && !pass && !surface.artist.custom())
                snacks.open(hwnd,garden,area,size);
            return;
        }
        if(id==Quit){
            PostThreadMessageW(coordinator,exitAll,0,0);
            return;
        }
        if(id>=AddClassic && id<=AddLeo) {
            PostThreadMessageW(coordinator,addRole,MAKEWPARAM(int(characterAt(id-AddClassic)),prefs.zoom),
                               reinterpret_cast<LPARAM>(hwnd));
            return;
        }
        if(id==RemoveRole) {
            removed=true;DestroyWindow(hwnd);return;
        }
        if(id==Hide){show(hidden);return;}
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
        if(id==AutoStart) {
            const wchar_t* error=nullptr;
            if(login==startup::State::Conflict)
                error=L"启动文件夹中已有同名文件，园丁没有改动它。请在 shell:startup 中检查 Gardener 的快捷方式。";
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
        if(playing())stopAct();
        endGreeting();
        quick.close();
        if(garden.scene==Scene::Offer){snacks.cancel(garden);refresh();return;}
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
        if(garden.isLeo()){
            for(unsigned i=0;i<std::size(leoChoices);++i)
                item(LeoNod+i,leoChoices[i].label,garden.scene==leoChoices[i].scene);
        }else{
            item(Talk,L"和艾玛说话",false,!garden.asleep());
            item(Feed,L"投喂…",false,shared && onDesk() && !garden.asleep() && !reading() && (plate.id || garden.canFeed()));
            companyMenu(root);
        }
        // A second window may be visible before its first settings
        // write completes. Count real windows, including hidden pets.
        unsigned count=0;
        HWND h=nullptr;
        while((h=FindWindowExW(nullptr,h,windowClass,nullptr))!=nullptr) {
            DWORD pid=0;
            GetWindowThreadProcessId(h,&pid);
            if(pid==GetCurrentProcessId())++count;
        }
        HMENU roles=CreatePopupMenu();
        for(int i=0;i<characterCount;++i)
            AppendMenuW(roles,MF_STRING,AddClassic+i,characterName(i));
        bool full=count>=Roster::capacity;
        AppendMenuW(root,MF_POPUP|(full?MF_GRAYED:0),reinterpret_cast<UINT_PTR>(roles),
                    full?L"添加角色（已满）":L"添加角色");
        if(!garden.isLeo()){
            HMENU wardrobe=CreatePopupMenu();
            for(int i=costumeCount-1;i>=0;--i)
                AppendMenuW(wardrobe,MF_STRING,Classic+i,roleNames[i]);
            CheckMenuRadioItem(wardrobe,Classic,Tulip,Classic+costumeIndex(prefs.costume),MF_BYCOMMAND);
            AppendMenuW(root,MF_POPUP|(surface.artist.custom()?MF_GRAYED:0),
                        reinterpret_cast<UINT_PTR>(wardrobe),L"皮肤");
            auto special=[&](UINT id,const wchar_t* action,Scene scene){
                auto label=std::wstring(roleNames[costumeIndex(prefs.costume)])+L" · "+action;
                item(id,label.c_str(),garden.scene==scene);
            };
            if(!garden.asleep() && entryScene()==Scene::IdolEntry) {
                special(ReplayEntry,L"星光开场",Scene::IdolEntry);
                special(PlayIdolBloom,L"荆棘花绽",Scene::IdolBloom);
            } else if(!garden.asleep() && entryScene()==Scene::NymphEntry) {
                special(ReplayEntry,L"踏花迎夏",Scene::NymphEntry);
                special(PlaySwing,L"花藤秋千",Scene::NymphSwing);
                special(PlayWard,L"花灵守护",Scene::NymphWard);
            } else if(!garden.asleep() && entryScene()==Scene::TulipEntry) {
                special(ReplayEntry,L"采露献花",Scene::TulipEntry);
            } else if(!garden.asleep() && entryScene()==Scene::ChuqingEntry) {
                special(ReplayEntry,L"伞下飞花",Scene::ChuqingEntry);
                special(PlayBreeze,L"扶帽回眸",Scene::ChuqingBreeze);
                special(PlayChase,L"追风拾帽",Scene::ChuqingChase);
            } else if(!garden.asleep() && entryScene()==Scene::WilisBloom) {
                special(ReplayEntry,L"蓝花之舞",Scene::WilisBloom);
            } else if(!garden.asleep() && hasEntry())item(ReplayEntry,L"重播专属出场");
            choicesMenu(L"个性动作",0,personalityCount);
            choicesMenu(L"日常动作",personalityCount,int(std::size(choices)));
            item(Nap,garden.asleep()?L"叫醒":L"休息");
        }
        line();
        auto login=startup::Entry::current().state();
        bool elsewhere=login==startup::State::OtherPath;
        item(AutoStart,elsewhere?L"开机自启动（其他路径）":L"开机自启动",
             login==startup::State::On || elsewhere);
        item(Roam,L"自动活动",pet.roam);
        item(Pin,L"保持置顶",prefs.top);
        item(Pass,L"鼠标穿透（从托盘恢复）",pass,trayReady);
        options(L"大小",Zoom,prefs.zoom,{50,75,100,125,150,200});
        options(L"不透明度",Alpha,prefs.opacity,{40,60,80,100});
        line();
        if(!garden.isLeo())item(Import,L"导入静态 PNG…");
        if(surface.artist.custom())item(Original,L"恢复园丁模型");
        item(Home,L"回到主屏右下角");
        item(Hide,hidden?(garden.isLeo()?L"显示厂长":L"显示园丁"):L"隐藏",false,trayReady);
        if(count>1)item(RemoveRole,L"收起此角色");
        item(Quit,count>1?L"全部退出":garden.isLeo()?L"退出厂长":L"退出园丁");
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
        case play::Overlay::catchEvent:
            if(playing() && act.started && !actStage && !pass && !hidden &&
               round.catchAt(pointer({LONG(w),LONG(l)})))refresh();
            return 0;
        case companion::delivered:receiveCompany();return 0;
        case companion::Journal::backToMenu:
            if(ready && shared && !journal.visible()){
                finishDiary(false);
                if(chatting())respond(interaction::Main);
                else if(quick.visible())quick.update(quickPage(interaction::Main));
                else interactionMenu();
                refresh();
            }
            return 0;
        case updates::changed:
            if(ready && updateChannel){
                if(news.visible() && !updateChannel->view().remind)endGreeting();
                syncQuick();
            }
            return 0;
        case updates::offer:showNews();return 0;
        case study::input:
            if(garden.isLeo())return 0;
            if(w==study::ChooseTime){if(!hasFocus())interactionMenu(interaction::Study);return 0;}
            if(ready && shared && shared->session.id==uint64_t(l))studyInput(UINT(w));
            return 0;
        case FoodTray::event:
            if(ready && !modal && !hidden) {
                snacks.input(garden,UINT(w),l,size);
                refresh();
            }
            return 0;
        case WM_TIMER:
            KillTimer(hwnd,w);
            if(w==persist && !down && !garden.flying())save();
            if(w==relocate && !down){
                snacks.cancel(garden);
                place();refresh();
            }
            return 0;
        case WM_POWERBROADCAST:
            if(w==PBT_APMSUSPEND && playing()){stopAct();settling=0;refresh();}
            return TRUE;
        case WM_DPICHANGED:case WM_SETTINGCHANGE:case WM_DISPLAYCHANGE:
            if(playing()){stopAct();settling=0;}
            endGreeting();
            quick.close();
            if(ready)SetTimer(hwnd,relocate,180,nullptr);
            return 0;
        case WM_LBUTTONDOWN:case WM_LBUTTONDBLCLK:begin(msg==WM_LBUTTONDBLCLK);return 0;
        case WM_MOUSEMOVE:
            if(round.captured())round.move(pointer(cursor()),secondsNow());
            else if(down)move();
            else if(!garden.isLeo() && !playing() && !tracking&&!pass) {
                TRACKMOUSEEVENT event{sizeof(event),TME_LEAVE|TME_HOVER,hwnd,630};
                tracking=TrackMouseEvent(&event)!=FALSE;
            }
            return 0;
        case WM_MOUSELEAVE:tracking=false;return 0;
        case WM_MOUSEHOVER:
            if(!garden.isLeo()&&!playing()&&!down&&!modal&&!hidden&&!pass&&!reaction.active()&&garden.scene==Scene::Idle) {
                garden.play(Scene::Nod);refresh();
            }
            return 0;
        case WM_LBUTTONUP:
            if(round.captured()){playUp();return 0;}
            end(false);return 0;
        case WM_CANCELMODE:
            if(playing())stopAct();
            snacks.cancel(garden);
            end(true);return 0;
        case WM_CAPTURECHANGED:
            if(round.captured())stopAct();
            end(true);return 0;
        case WM_RBUTTONUP:
            if(playing()){end(true);stopAct();refresh();}
            replies.cancel();
            interactionMenu();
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
            if(!garden.isLeo() && w<=WPARAM(Status::Done)){
                external=Status(w);
                externalUntil=secondsNow()+(external==Status::Working?1800:external==Status::Done?5:0);
                if(quiet){report();return 0;}
                stopAct();
                garden.notify(Status(w));
                if(!hidden&&!garden.occupied()&&w)speech.say(hwnd,garden.say());
                refresh();
            }
            return 0;
        case WM_ENDSESSION:
            if(ready && w){
                prefs.save(pet);
                if(port)port->flush();
            }
            return 0;
        case WM_DESTROY:
            endGreeting();quick.close();lessons.close();badge.close();
            if(ready){
                snacks.cancel(garden);
                ready=false;fps=0;prefs.save(pet);
                Shell_NotifyIconW(NIM_DELETE,&tray);
            }
            if(playing())stopAct();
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
    void attach(companion::Port& endpoint,std::shared_ptr<updates::Channel> channel={}){
        updateChannel=std::move(channel);port=&endpoint;initCompany();
    }
    static bool registerClass(HINSTANCE instance) {
        if(!interaction::Panel::registerClass(instance))return false;
        if(!FoodTray::registerClass(instance))return false;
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
        surface.artist.pixelStyle(true);
        const auto skin=characterFrom(prefs.costume);
        prefs.costume=int(skin);
        if(skin==Costume::Leo){garden.useLeo();prefs.usePortrait=false;}
        surface.artist.costume(skin);
        if(prefs.usePortrait && !prefs.directory.empty() &&
           GetFileAttributesW(skinPath().c_str())!=INVALID_FILE_ATTRIBUTES)
            surface.artist.load(skinPath());
        pet.roam=prefs.roam;
        DWORD ex=WS_EX_LAYERED|WS_EX_TOOLWINDOW|WS_EX_NOACTIVATE;
        if(prefs.top)ex|=WS_EX_TOPMOST;
        if(!CreateWindowExW(ex,windowClass,title,WS_POPUP,
            prefs.x,prefs.y,size,size,nullptr,nullptr,instance,this))return 1;
        pet.x=prefs.x;pet.y=prefs.y;
        size=roleSize(prefs.costume,prefs.zoom,GetDpiForWindow(hwnd));
        place(!prefs.pinned);
        if(!prefs.pinned) {
            pet.x=area.left+100;
            pet.constrain(area,size);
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
        // Report again after registration, even if the first paint preceded join.
        reported={};report();
        messageLoop(hwnd,[this](double scheduled){frame(scheduled);});
        return removed?2:0;
    }
};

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
            settings.costume=LOWORD(options);
            int size=roleSize(settings.costume,settings.zoom,GetDpiForWindow(source));
            std::array<RECT,Roster::capacity> occupied{};
            for(unsigned i=0;i<roles.size();++i) {
                HWND h=roles[i].window;
                if(h && IsWindowVisible(h))GetWindowRect(h,&occupied[i]);
            }
            auto pos=Roster::beside(origin,workArea(monitor),size,occupied);
            settings.x=pos.x;settings.y=pos.y;settings.pinned=true;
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
    if(auto parent=updates::argument(args,L"--apply-garden ")){
        Preferences prefs;prefs.load(settingsFolder);
        return updates::apply(updates::Files(prefs.directory),parent);
    }
    updates::Handle updateSignal(updates::argument(args,L"--garden-updated "));
    if(updateSignal)args+=wcslen(args);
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
            Desktop desktop;
            result=desktop.run(updateSignal.h);
        }
    }
    if(token)Gdiplus::GdiplusShutdown(token);
    CloseHandle(mutex);
    if(result && !wcsstr(GetCommandLineW(),L"--garden-updated "))MessageBoxW(nullptr,L"无法启动 Gardener。",title,MB_ICONERROR);
    return result;
}
