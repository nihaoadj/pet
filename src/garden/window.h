#pragma once
#include "painter.h"
#include "../layer.h"

namespace garden {
class Surface : private Layer {
public:
    Painter artist;
    bool draw(HWND hwnd,int size,POINT pos,const Frame& f,float subX,float subY,BYTE alpha) {
        if(!resize(size,size))return false;
        {
            Gdiplus::Graphics g(buffer());
            g.TranslateTransform(subX,subY);
            g.ScaleTransform(float(size)/canvas,float(size)/canvas);
            artist.draw(g,f,pixels());
        }
        return present(hwnd,pos,alpha);
    }
};

// The text is rendered just once per line, into its own input-transparent
// layer. Moving the bubble does not re-layout the text or enlarge the pet.
class Speech : private Layer {
    HWND window=nullptr;
    int w=0,h=0;
    double age=0,lifetime=3.1;
    POINT last{};
    BYTE opacity=0;
public:
    ~Speech() { if(window && IsWindow(window))DestroyWindow(window); }
    bool active() const {return opacity!=0;}
    void hide(){
        if(active())ShowWindow(window,SW_HIDE);
        opacity=0;
    }
    void say(HWND owner,const wchar_t* line,double duration=3.1) {
        using namespace Gdiplus;
        if(!window) {
            DWORD ex=WS_EX_TOOLWINDOW|WS_EX_NOACTIVATE|WS_EX_LAYERED|WS_EX_TRANSPARENT;
            window=CreateWindowExW(ex,L"STATIC",L"Gardener.Speech",WS_POPUP,0,0,0,0,owner,
                                   nullptr,GetModuleHandleW(nullptr),nullptr);
        }
        if(!window)return;
        float dpi=GetDpiForWindow(owner)/96.f;
        w=int(std::ceil((40+15*wcslen(line))*dpi));h=int(std::ceil(42*dpi));
        if(!resize(w,h))return;
        {
            Graphics g(buffer());
            g.Clear(Color(0,0,0,0));
            g.SetSmoothingMode(SmoothingModeAntiAlias);
            g.SetTextRenderingHint(TextRenderingHintAntiAliasGridFit);
            float r=15*dpi;
            GraphicsPath path;
            path.AddArc(dpi,dpi,2*r,2*r,180.f,90.f);
            path.AddArc(w-2*r-dpi,dpi,2*r,2*r,270.f,90.f);
            path.AddArc(w-2*r-dpi,h-2*r-dpi,2*r,2*r,0.f,90.f);
            path.AddArc(dpi,h-2*r-dpi,2*r,2*r,90.f,90.f);
            path.CloseFigure();
            SolidBrush fill(Color(242,24,47,44)),text(Color(255,255,246,218));
            Pen edge(Color(240,212,181,123),1.3f*dpi);
            g.FillPath(&fill,&path);g.DrawPath(&edge,&path);
            Font font(L"Microsoft YaHei UI",14*dpi,FontStyleRegular,UnitPixel);
            StringFormat format;
            format.SetAlignment(StringAlignmentCenter);format.SetLineAlignment(StringAlignmentCenter);
            g.DrawString(line,-1,&font,RectF(0,0,float(w),float(h)),&format,&text);
        }
        opacity=1;age=0;lifetime=duration;
    }
    void follow(double dt,POINT p,int size,const Area& a,BYTE alpha) {
        if(!active())return;
        age+=dt;
        if(age>lifetime) {hide();return;}
        double fade=std::clamp(std::min((age+.012)/.14,(lifetime-age)/.24),0.,1.);
        BYTE next=BYTE(std::clamp(int(fade*alpha),2,255));
        int top=p.y+size/12-h-int(fade*5);
        if(top<a.top)top=p.y+size-h;
        POINT pos{std::clamp(int(p.x)+size/2-w/2,a.left,std::max(a.left,a.right-w)),
                  std::clamp(top,a.top,std::max(a.top,a.bottom-h))};
        if(next!=opacity || last.x!=pos.x || last.y!=pos.y) {
            if(!present(window,pos,next)){hide();return;}
            last=pos;opacity=next;
            if(!IsWindowVisible(window))ShowWindow(window,SW_SHOWNOACTIVATE);
        }
    }
};
}
