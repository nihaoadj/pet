#pragma once
#include "animation.h"
#include "feeding_panel.h"
#include <functional>

namespace garden {
class FoodTray : private Layer, public feeding::TrayView {
    static constexpr wchar_t name[]=L"EmmaWoods.Pixel.FoodTray.v1";
    static LRESULT CALLBACK route(HWND h,UINT msg,WPARAM w,LPARAM l) {
        switch(msg) {
        case WM_MOUSEACTIVATE:return MA_NOACTIVATE;
        case WM_LBUTTONDOWN:case WM_LBUTTONUP:case WM_RBUTTONDOWN:
        case WM_CAPTURECHANGED:case WM_CANCELMODE:
            return SendMessageW(GetWindow(h,GW_OWNER),event,msg,l);
        }
        return DefWindowProcW(h,msg,w,l);
    }
    // A separate, click-through layer carries food outside the pet's
    // square. Only translate it on pointer motion, without re-rasterizing.
    class Token : private Layer {
        HWND window=nullptr;
        int width=0,box=0;
    public:
        ~Token(){if(window && IsWindow(window))DestroyWindow(window);}
        void hide() {
            if(window && width)ShowWindow(window,SW_HIDE);
            width=0;
        }
        bool draw(HWND owner,Food item,POINT p,int n,int maxWidth,int code,int count) {
            if(!window) {
                DWORD flags=WS_EX_TOOLWINDOW|WS_EX_NOACTIVATE|WS_EX_LAYERED|WS_EX_TRANSPARENT;
                window=CreateWindowExW(flags,L"STATIC",L"Gardener.Food",WS_POPUP,0,0,0,0,
                                       owner,nullptr,GetModuleHandleW(nullptr),nullptr);
            }
            POINT origin{p.x-maxWidth/2,p.y-maxWidth/2};
            if(!window)return false;
            if(n==width && box==maxWidth)
                return SetWindowPos(window,nullptr,origin.x,origin.y,0,0,SWP_NOACTIVATE|SWP_NOSIZE|SWP_NOZORDER)!=FALSE;
            if(!resize(maxWidth,maxWidth))return false;
            {
                Gdiplus::Graphics g(buffer());g.Clear(Gdiplus::Color(0,0,0,0));
                feeding::icon(g,item,maxWidth*.5f,maxWidth*.5f,float(n),code,count);
            }
            if(!present(window,origin,255))return false;
            if(!width)ShowWindow(window,SW_SHOWNOACTIVATE);
            width=n;box=maxWidth;
            return true;
        }
    } token;
    HWND panel=nullptr;
    POINT pos{},press{};
    int choice=-1,last=-2,diameter=0,box=0;
    float zoom=1;
    bool visible=false,moved=false,over=false;
    double wait=0;
    int hit(POINT pt) const {return controlAt((pt.x-pos.x)/zoom,(pt.y-pos.y)/zoom);}
    POINT screen(int x,int y) const {
        return {pos.x+LONG(std::round(x*zoom)),pos.y+LONG(std::round(y*zoom))};
    }
    bool paint(int hot,bool ready) {
        if(last==hot && ready==over)return true;
        {
            Gdiplus::Graphics g(buffer());
            g.Clear(Gdiplus::Color(0,0,0,0));g.ScaleTransform(zoom,zoom);
            feeding::TrayPainter(g,*this,hot).draw(moved,ready);
        }
        last=hot;over=ready;
        return present(panel,pos,255);
    }
    void close() {
        choice=-1;moved=false;
        if(visible) {
            visible=false;
            if(GetCapture()==panel)ReleaseCapture();
            ShowWindow(panel,SW_HIDE);
            reset();
        }
    }
    void drag(POINT pt) {
        if(!moved && (std::abs(pt.x-press.x)>=GetSystemMetrics(SM_CXDRAG) ||
                      std::abs(pt.y-press.y)>=GetSystemMetrics(SM_CYDRAG))) {
            moved=true;last=-2;
        }
    }
public:
    std::function<void(Food,int,unsigned,bool,float,float,float,bool)> request;
    std::function<void(int,bool)> bookmark;
    void invalidate() {
        last=-2;
        guests&=available;
        while(offset>0 && offset>=int(favorites.count()))offset-=5;
        if(page==feeding::Page::Saved && favorites.none())page=feeding::Page::Recipe;
    }
    static constexpr UINT event=WM_APP+5;
    static bool registerClass(HINSTANCE instance) {
        WNDCLASSW wc{};
        wc.lpfnWndProc=route;wc.hInstance=instance;
        wc.hCursor=LoadCursorW(nullptr,IDC_HAND);wc.lpszClassName=name;
        return RegisterClassW(&wc)!=0;
    }
    ~FoodTray(){if(panel && IsWindow(panel))DestroyWindow(panel);}
    bool open(HWND owner,Garden& garden,const Area& work,int size) {
        if(!garden.canFeed())return false;
        if(!panel) {
            DWORD flags=WS_EX_TOOLWINDOW|WS_EX_NOACTIVATE|WS_EX_LAYERED;
            panel=CreateWindowExW(flags,name,L"投喂",WS_POPUP,0,0,0,0,owner,nullptr,GetModuleHandleW(nullptr),nullptr);
        }
        if(!panel)return false;
        zoom=std::min({GetDpiForWindow(owner)/96.f,(work.right-work.left)/float(feeding::panelWidth),
                       (work.bottom-work.top)/float(feeding::panelHeight)});
        if(zoom<=0)return false;
        int w=int(std::ceil(zoom*feeding::panelWidth)),h=int(std::ceil(zoom*feeding::panelHeight));
        if(!resize(w,h))return false;
        int x=int(garden.pet.x)+(size-w)/2,y=garden.pet.y-h-4;
        if(y<work.top)y=garden.pet.y+size+4;
        if(y+h>work.bottom) {
            int mid=int(garden.pet.x)+size/2;
            x=mid<(work.left+work.right)/2?mid+size/4:mid-size/4-w;
            y=garden.pet.y+size/3-h/2;
        }
        pos={std::clamp(x,work.left,std::max(work.left,work.right-w)),
             std::clamp(y,work.top,std::max(work.top,work.bottom-h))};
        diameter=int(std::round(40*zoom));
        box=std::max(diameter,int(std::ceil(size*feeding::portion)))+4;
        wait=0;last=-2;page=feeding::Page::Menu;sharing=false;fromRecipe=false;
        draft=recipe;guests=0;offset=0;
        if(!paint(-1,false) || !garden.offer())return false;
        visible=true;
        ShowWindow(panel,SW_SHOWNOACTIVATE);
        return true;
    }
    void cancel(Garden& garden) {
        garden.withdraw();
        close();token.hide();
        garden.serving.external=false;
    }
private:
    bool selectingFood() const {
        return page==feeding::Page::Menu && !sharing && choice>=0 && choice<int(Food::Count);
    }
    void submit(Garden& garden,POINT pt,int size,bool clicked,bool together){
        const float x=float(pt.x-garden.pet.x)/size,y=float(pt.y-garden.pet.y)/size,d=float(diameter)/size;
        if(!clicked && !feeding::hit(x,y)){cancel(garden);return;}
        garden.select(food);
        garden.serving.recipe=draft;
        garden.serving.external=true;
        close();
        // The desktop owns admission. Leave Offer untouched until it approves or cancels.
        if(request)request(food,draft,together?participants():host(),together,x,y,d,clicked);
        else if(!garden.feed(x,y,d,clicked))cancel(garden);
    }
    void shareWithOthers(bool editing){
        page=feeding::Page::Guests;
        fromRecipe=editing;
        guests=available;
    }
    void activate(Garden& garden,int id,int size){
        using namespace feeding;
        if(id>=savedBase){
            const int selected=savedRecipe(id-savedBase);
            if(selected>=0){draft=selected;page=Page::Recipe;}
        } else if(id>=personBase){
            guests^=1u<<(id-personBase);
        } else if(id>=optionBase){
            int layer=(id-optionBase)/5,number=(id-optionBase)%5;
            int factor=layer==0?25:layer==1?5:1;
            draft+=(number-ingredient(draft,layer))*factor;
        } else if(id<int(Food::Count)){
            food=Food(id);
            draft=recipe;
            shareWithOthers(false);
        } else switch(id){
        case editButton:
            food=Food::Cake;
            draft=recipe;page=Page::Recipe;
            break;
        case returnButton:
            page=(page==Page::Saved || (page==Page::Guests && fromRecipe))?Page::Recipe:Page::Menu;
            break;
        case shareButton:
            if(page==Page::Recipe)shareWithOthers(true);
            else sharing=!sharing;
            break;
        case shuffleButton:{
            LARGE_INTEGER now{};
            QueryPerformanceCounter(&now);
            draft=(draft+1+int(now.LowPart%124))%125;
            break;
        }
        case starButton:
            favorites.flip(draft);
            if(bookmark)bookmark(draft,favorites[draft]);
            break;
        case savedButton:
            page=Page::Saved;offset=0;
            break;
        case prevButton:offset-=5;break;
        case nextButton:offset+=5;break;
        case serveButton:submit(garden,screen(cakeCenter.x,cakeCenter.y),size,true,false);break;
        case confirmButton:submit(garden,screen(platterCenter.x,platterCenter.y),size,true,true);break;
        }
    }
    void release(Garden& garden,POINT pt,int size) {
        const int id=choice;
        const bool single=selectingFood();
        if(single)drag(pt);
        choice=-1; // Releasing capture sends WM_CAPTURECHANGED synchronously.
        if(GetCapture()==panel)ReleaseCapture();
        if(single){
            auto center=feeding::tileCenter(id);
            submit(garden,moved?pt:screen(center.x,center.y),size,!moved,false);
            return;
        }
        if(id==hit(pt))activate(garden,id,size);
        if(visible){
            last=-2;
            wait=0;
            if(!paint(hit(pt),false))cancel(garden);
        }
    }
public:
    void input(Garden& garden,UINT msg,LPARAM coords,int size) {
        if(!visible || garden.scene!=Scene::Offer)return;
        POINT pt{pos.x+short(LOWORD(coords)),pos.y+short(HIWORD(coords))};
        if(msg==WM_LBUTTONDOWN && choice<0) {
            int i=hit(pt);
            if(i==feeding::closeButton){cancel(garden);return;}
            if(i<0)return;
            choice=i;press=pt;
            if(selectingFood()){
                food=Food(i);draft=recipe;
                garden.select(food);
                garden.serving.recipe=draft;
            }
            SetCapture(panel);
        } else if(msg==WM_LBUTTONUP && choice>=0)release(garden,pt,size);
        else if(msg==WM_RBUTTONDOWN || msg==WM_CANCELMODE ||
                (msg==WM_CAPTURECHANGED && choice>=0))cancel(garden);
    }
    void poll(Garden& garden,POINT pt,int size,double dt) {
        if(!visible)return;
        if(garden.scene!=Scene::Offer || (GetAsyncKeyState(VK_ESCAPE)&0x8000)) {
            cancel(garden);return;
        }
        int hot=hit(pt);
        if(choice>=0) {
            const int button=GetSystemMetrics(SM_SWAPBUTTON)?VK_RBUTTON:VK_LBUTTON;
            if(!(GetAsyncKeyState(button)&0x8000)){release(garden,pt,size);return;}
            if(selectingFood())drag(pt);
            bool ready=moved && feeding::hit(float(pt.x-garden.pet.x)/size,float(pt.y-garden.pet.y)/size);
            if(!paint(choice,ready) || (moved && !token.draw(GetWindow(panel,GW_OWNER),food,pt,diameter,box,draft,1)))
                cancel(garden);
        } else {
            if(hot>=0)wait=0;
            if((page==feeding::Page::Menu && (wait+=dt)>18) || !paint(hot,false))cancel(garden);
        }
    }
    void follow(HWND owner,Garden& garden,int size) {
        if(!garden.serving.external || garden.scene==Scene::Offer)return;
        if(garden.scene==Scene::Eat && garden.pet.pose.age<feeding::catchTime) {
            auto p=feeding::flight(garden.serving,float(garden.pet.pose.age));
            POINT pt{LONG(std::round(garden.pet.x+p.x*size)),LONG(std::round(garden.pet.y+p.y*size))};
            if(token.draw(owner,garden.serving.food,pt,int(std::round(p.width*size)),box,garden.serving.recipe,garden.serving.people))return;
        }
        token.hide();garden.serving.external=false;
    }
};
}
