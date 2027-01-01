#pragma once
#include "interaction_panel.h"

namespace garden::interaction {
inline POINT beside(RECT pet,RECT work,int w,int h,int gap){
    int x=pet.right+gap,y=(pet.top+pet.bottom-h)/2;
    if(x+w>work.right)x=pet.left-gap-w;
    if(x<work.left){
        x=(pet.left+pet.right-w)/2;
        y=pet.top-h-gap>=work.top?pet.top-h-gap:pet.bottom+gap;
    }
    return {std::clamp<LONG>(x,work.left,work.right-w),std::clamp<LONG>(y,work.top,work.bottom-h)};
}

class Panel:private Layer {
    HWND window=nullptr;
    float scale=1;
    POINT pos{};
    Faces faces;
    const int* icons=nullptr;
    int hot=-1,pushed=-1;
    bool blossom=false;
    Layout page;
    static LRESULT CALLBACK route(HWND h,UINT msg,WPARAM w,LPARAM l){
        auto self=reinterpret_cast<Panel*>(GetWindowLongPtrW(h,GWLP_USERDATA));
        if(msg==WM_NCCREATE){
            self=static_cast<Panel*>(reinterpret_cast<CREATESTRUCTW*>(l)->lpCreateParams);
            self->window=h;
            SetWindowLongPtrW(h,GWLP_USERDATA,LONG_PTR(self));
        }
        if(!self)return DefWindowProcW(h,msg,w,l);
        return self->handle(msg,w,l);
    }
    void activate(int i){
        if(i<0 || i>=int(page.items.size()) || !page.items[i].enabled)return;
        if(slider(i)){
            for(auto& b:page.items)if(b.kind==Kind::Start){select(b.id);return;}
        }else select(page.items[i].id);
    }
    bool slider(int i)const{return i>=0 && page.items[i].kind==Kind::Minutes;}
    LRESULT handle(UINT msg,WPARAM w,LPARAM l){
        switch(msg){
        case WM_MOUSEACTIVATE:if(page.page==News)return MA_NOACTIVATE;break;
        case WM_ACTIVATE:if(LOWORD(w)==WA_INACTIVE)close();return 0;
        case WM_CANCELMODE:case WM_CLOSE:close();return 0;
        case WM_RBUTTONUP:select(parentPage(page.page));return 0;
        case WM_KEYDOWN:
            if(w==VK_ESCAPE)close();
            else if(w==VK_BACK)select(parentPage(page.page));
            else if(w==VK_RETURN || w==VK_SPACE){if(!(l&(1L<<30)))activate(hot);}
            else if(slider(hot) && (w==VK_LEFT || w==VK_RIGHT || w==VK_HOME || w==VK_END)){
                page.minutes=std::clamp(w==VK_HOME?1:w==VK_END?180:page.minutes+(w==VK_LEFT?-1:1),1,180);
                redraw();
            }
            else if((w==VK_TAB || (w>=VK_LEFT && w<=VK_DOWN)) && !page.items.empty()){
                int step=w==VK_LEFT || w==VK_UP || (w==VK_TAB && GetKeyState(VK_SHIFT)<0)?-1:1;
                int n=int(page.items.size());
                if(hot<0 && step<0)hot=0;
                do{hot=(hot+n+step)%n;}while(!page.items[hot].enabled);
                redraw();
            }
            return 0;
        case WM_TIMER:
            if(page.page==News || page.page==Chat){
                POINT p{};
                if(GetCapture()==window || (GetCursorPos(&p) && WindowFromPoint(p)==window)){
                    // Keep a reminder under the pointer readable without a frame timer.
                    dismissAfter(2000);
                }else close();
                return 0;
            }
            KillTimer(window,1);blossom=false;redraw();return 0;
        case WM_MOUSELEAVE:
            if(hot>=0 && !slider(pushed)){hot=-1;redraw();}
            return 0;
        case WM_CAPTURECHANGED:
            if(pushed>=0){pushed=-1;redraw();}
            return 0;
        case WM_LBUTTONDOWN:case WM_LBUTTONUP:case WM_MOUSEMOVE:{
            float x=short(LOWORD(l))/scale;
            int i=page.hit(x,short(HIWORD(l))/scale);
            if(slider(pushed) && msg!=WM_LBUTTONDOWN){
                int value=minuteAt(x);
                if(msg==WM_MOUSEMOVE && value==page.minutes)return 0;
                page.minutes=value;
                if(msg==WM_LBUTTONUP){
                    hot=i;pushed=-1;
                    if(GetCapture()==window)ReleaseCapture();
                }
                redraw();return 0;
            }
            if(msg==WM_MOUSEMOVE){
                if(i==hot)return 0;
                if(hot<0){TRACKMOUSEEVENT t{sizeof(t),TME_LEAVE,window,0};TrackMouseEvent(&t);}
                hot=i;
            }else if(msg==WM_LBUTTONDOWN){
                hot=pushed=i;
                if(i>=0)SetCapture(window);
                if(slider(i))page.minutes=minuteAt(x);
            }else{
                int press=pushed;pushed=-1;
                if(GetCapture()==window)ReleaseCapture();
                if(i>=0 && i==press){activate(i);return 0;}
            }
            redraw();return 0;
        }
        case WM_NCDESTROY:{
            HWND old=window;window=nullptr;reset();
            return DefWindowProcW(old,msg,w,l);
        }
        }
        return DefWindowProcW(window,msg,w,l);
    }
    bool redraw(){
        if(!window || !buffer())return false;
        {
            Gdiplus::Graphics g(buffer());g.ScaleTransform(scale,scale);
            Art(g).draw(page,[&](int i)->Gdiplus::Bitmap*{return i<0?nullptr:faces.get(i,icons[i]);},
                hot,pushed,blossom);
        }
        return present(window,pos,255);
    }
public:
    static constexpr wchar_t name[]=L"EmmaWoods.Pixel.Interaction";
    std::function<void(UINT)> select;
    static bool registerClass(HINSTANCE instance){
        WNDCLASSW wc{};
        wc.lpfnWndProc=route;wc.hInstance=instance;
        wc.hCursor=LoadCursorW(nullptr,IDC_HAND);wc.lpszClassName=name;
        return RegisterClassW(&wc)!=0;
    }
    bool visible()const{return buffer() && window && IsWindowVisible(window);}
    void dismissAfter(UINT ms){if(window && (page.page==News || page.page==Chat))SetTimer(window,1,ms,nullptr);}
    UINT current()const{return page.page;}
    int minutes()const{return page.minutes;}
    void close(){
        if(!window || !buffer())return;
        pushed=hot=-1;
        if(GetCapture()==window)ReleaseCapture();
        KillTimer(window,1);blossom=false;
        reset();page={};faces={};
        ShowWindow(window,SW_HIDE);
    }
    void update(Layout next,bool bloom=false){
        if(!visible())return;
        if(bloom){blossom=true;SetTimer(window,1,2400,nullptr);}
        if(page.minutes && next.minutes)next.minutes=page.minutes;
        if(page.page!=next.page || page.items.size()!=next.items.size()){
            hot=pushed=-1;
        }else if(pushed>=0 && (next.items[pushed].id!=page.items[pushed].id || !next.items[pushed].enabled))pushed=-1;
        if(pushed<0 && GetCapture()==window)ReleaseCapture();
        page=std::move(next);redraw();
    }
    bool open(HWND owner,RECT bounds,Layout next,const int* groups,const RECT* anchor=nullptr){
        if(!window){
            DWORD style=WS_EX_TOOLWINDOW|WS_EX_LAYERED|WS_EX_TOPMOST;
            const wchar_t* caption=next.avatar==leoIndex?L"厂长的互动面板":L"艾玛的互动面板";
            window=CreateWindowExW(style,name,caption,WS_POPUP,0,0,0,0,owner,
                                    nullptr,GetModuleHandleW(nullptr),this);
        }
        RECT pet{};
        if(!window || !GetWindowRect(owner,&pet))return false;
        if(anchor)pet=*anchor;
        int dx=bounds.right-bounds.left,dy=bounds.bottom-bounds.top;
        bool news=next.page==News;
        int extent=pageHeight(next.page);
        scale=std::min({GetDpiForWindow(owner)/96.f,float(dx)/interaction::width,float(dy)/extent});
        if(scale<=0)return false;
        int w=std::min(dx,int(std::ceil(interaction::width*scale)));
        int h=std::min(dy,int(std::ceil(extent*scale)));
        if(!resize(w,h))return false;
        pos=beside(pet,bounds,w,h,int(6*scale));
        if(news && pet.top>=bounds.top+h){
            pos={std::clamp<LONG>((pet.left+pet.right-w)/2,bounds.left,bounds.right-w),pet.top-h};
        }
        KillTimer(window,1);blossom=false;
        icons=groups;page=std::move(next);hot=pushed=-1;
        if(!redraw()){close();return false;}
        if(news){
            ShowWindow(window,SW_SHOWNOACTIVATE);
            dismissAfter(10000);
        }else{ShowWindow(window,SW_SHOW);SetForegroundWindow(window);SetFocus(window);}
        return true;
    }
};
}
