#pragma once
#include "../layer.h"
#include "painter.h"
#include "family_approach.h"

namespace garden::family {
// Keep separate, actor-sized surfaces during the approach. When they
// touch, both models share a single depth-tested surface.
class Hug {
    struct Sheet:Layer {
        HWND window=nullptr;
        ~Sheet(){if(window && IsWindow(window))DestroyWindow(window);}
        bool show(Square box,BYTE alpha){
            if(!present(window,{box.x,box.y},alpha))return false;
            if(!IsWindowVisible(window))ShowWindow(window,SW_SHOWNOACTIVATE);
            return true;
        }
        bool single(Painter& painter,Step step,BYTE alpha){
            return resize(step.box.size,step.box.size) && painter.approach(pixels(),step) &&
                   show(step.box,alpha);
        }
        bool pair(Painter& emma,Painter& leo,const Approach& route,float time,BYTE alpha){
            int n=route.stage.size;
            if(!resize(n,n) || !emma.embrace(leo,pixels(),n,route.motion(time),route.mirror,route.view))return false;
            return show(route.stage,alpha);
        }
    } main,runner;
    Painter daughter,father;
    Approach path;
    BYTE alpha=255;
    float age=0;
    bool cancelled=false,opened=false;
    static LRESULT CALLBACK route(HWND hwnd,UINT msg,WPARAM wp,LPARAM lp){
        auto* self=reinterpret_cast<Hug*>(GetWindowLongPtrW(hwnd,GWLP_USERDATA));
        if(msg==WM_NCCREATE){
            self=static_cast<Hug*>(reinterpret_cast<CREATESTRUCTW*>(lp)->lpCreateParams);
            SetWindowLongPtrW(hwnd,GWLP_USERDATA,reinterpret_cast<LONG_PTR>(self));
        }
        if(self && (msg==WM_CLOSE || msg==WM_RBUTTONUP || msg==WM_LBUTTONDOWN ||
                    (msg==WM_KEYDOWN && wp==VK_ESCAPE))){
            self->cancelled=true;
            return 0;
        }
        return DefWindowProcW(hwnd,msg,wp,lp);
    }
public:
    static constexpr wchar_t name[]=L"EmmaWoods.Gardener.Family";
    static constexpr wchar_t runnerName[]=L"EmmaWoods.Gardener.Approach";
    explicit Hug(const Approach& plan):path(plan){}
    bool open(HWND host,Costume emma,BYTE opacity){
        if(!daughter.ready() || !father.ready() || emma==Costume::Leo)return false;
        daughter.pixelStyle(true);daughter.costume(emma);
        father.pixelStyle(true);father.costume(Costume::Leo);
        WNDCLASSW wc{};wc.hInstance=GetModuleHandleW(nullptr);wc.lpfnWndProc=route;
        wc.hCursor=LoadCursorW(nullptr,IDC_ARROW);
        alpha=opacity;
        DWORD flags=WS_EX_LAYERED|WS_EX_TOOLWINDOW|WS_EX_NOACTIVATE;
        if(GetWindowLongPtrW(host,GWL_EXSTYLE)&WS_EX_TOPMOST)flags|=WS_EX_TOPMOST;
        auto create=[&](Sheet& sheet,const wchar_t* id,Square box){
            wc.lpszClassName=id;
            if(!RegisterClassW(&wc) && GetLastError()!=ERROR_CLASS_ALREADY_EXISTS)return false;
            sheet.window=CreateWindowExW(flags,id,L"Gardener · 家人的拥抱",WS_POPUP,
                box.x,box.y,box.size,box.size,nullptr,nullptr,wc.hInstance,this);
            return sheet.window!=nullptr;
        };
        opened=create(main,name,path.leo) && create(runner,runnerName,path.start) && tick(0);
        return opened;
    }
    int rate()const{return 60;}
    bool finished()const{return !cancelled && age>=path.length();}
    Square destination()const{
        if(!opened)return path.start;
        // Cancelling in mid-stride leaves her where she was stopped.
        if(age<path.arrival-Approach::enter)return path.sample(age,false).box;
        return path.beside;
    }
    bool tick(float dt){
        if(cancelled || !IsWindow(main.window) || !IsWindow(runner.window) ||
           (GetAsyncKeyState(VK_ESCAPE)&0x8000))return false;
        if(finished())return false;
        age=std::min(path.length(),age+std::clamp(dt,0.f,.10f));
        if(path.together(age)){
            if(!main.pair(daughter,father,path,age,alpha))return false;
            if(IsWindowVisible(runner.window))ShowWindow(runner.window,SW_HIDE);
            return true;
        }
        return main.single(father,path.sample(age,true),alpha) &&
               runner.single(daughter,path.sample(age,false),alpha);
    }
};
}
