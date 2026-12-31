#pragma once
#include "../layer.h"
#include "dispatch.h"
#include "../pet.h"

namespace garden::study {
constexpr UINT input=WM_APP+83;
enum Button {Pause=10,Resume,More,Stop,Rest,Again,Dismiss,ChooseTime};
inline Button control(int column,bool done,bool paused){
    constexpr Button complete[]{Rest,Again,Dismiss};
    constexpr Button active[]{Pause,More,Stop};
    return done?complete[column]:!column && paused?Resume:active[column];
}

// Both surfaces are non-activating. Only the elected timekeeper runs the
// one-second UI timer. The actual deadline belongs to Company.
class Panel:private Layer {
    HWND window=nullptr;
    std::shared_ptr<const companion::View> view;
    POINT pos{},press{},base{},anchor{};
    Area area{};
    int job=-1,width=0,height=0,hot=-1,pressed=-1,seconds=-1;
    float scale=1;
    bool expanded=false,moving=false,pinned=false,finished=false;
    static LRESULT CALLBACK route(HWND h,UINT msg,WPARAM w,LPARAM l){
        auto self=reinterpret_cast<Panel*>(GetWindowLongPtrW(h,GWLP_USERDATA));
        if(msg==WM_NCCREATE){
            self=static_cast<Panel*>(reinterpret_cast<CREATESTRUCTW*>(l)->lpCreateParams);
            SetWindowLongPtrW(h,GWLP_USERDATA,reinterpret_cast<LONG_PTR>(self));
        }
        if(msg==WM_MOUSEACTIVATE)return MA_NOACTIVATE;
        if(self && self->view){
            int x=int(short(LOWORD(l))/self->scale),y=int(short(HIWORD(l))/self->scale);
            if(self->handle(msg,x,y))return 0;
        }
        return DefWindowProcW(h,msg,w,l);
    }
    int hit(int x,int y)const{
        if(x<0||y<0||x>=width||y>=height)return -1;
        if(job>=0){
            if(y>=36 && y<148)return (y-36)/56*3+std::min(2,x/80);
            if(y>=148)return lessons;
            return x>=205?Dismiss:-1;
        }
        if(!expanded || y<34)return -1;
        auto action=control(std::min(x/52,2),finished,view->session.paused);
        if(action==More && (view->session.rest||view->session.minutes>175))return -1;
        return action;
    }
    int px(int n) const {return int(std::ceil(n*scale));}
    void clamp(){
        pos.x=std::clamp<long>(pos.x,area.left,std::max(area.left,area.right-px(width)));
        pos.y=std::clamp<long>(pos.y,area.top,std::max(area.top,area.bottom-px(height)));
    }
    void place(){
        // Both clock sizes grow up from the same point. The open panel
        // contains the entire hover target even beside a screen edge.
        pos={anchor.x-px(width)/2,anchor.y-px(height)-(job>=0?px(7):0)};
        clamp();
    }
    bool handle(UINT msg,int x,int y){
        if(msg==WM_TIMER){
            if(finished){close();return true;}
            if(seconds!=view->seconds())redraw();
            return true;
        }
        if(msg==WM_MOUSEMOVE){
            if(moving){
                POINT p{};GetCursorPos(&p);
                pos={base.x+p.x-press.x,base.y+p.y-press.y};
                pinned=true;clamp();
                anchor={pos.x+px(width)/2,pos.y+px(height)};
                SetWindowPos(window,nullptr,pos.x,pos.y,0,0,SWP_NOACTIVATE|SWP_NOSIZE|SWP_NOZORDER);return true;
            }
            TRACKMOUSEEVENT watch{sizeof(watch),TME_LEAVE,window,0};TrackMouseEvent(&watch);
            int target=hit(x,y);
            if((job<0 && !expanded) || hot!=target){hot=target;expanded=true;redraw();}
            return true;
        }
        if(msg==WM_MOUSELEAVE && !moving){
            hot=pressed=-1;expanded=false;redraw();return true;
        }
        if(msg==WM_RBUTTONUP || msg==WM_CLOSE){
            if(job>=0 || finished)close();
            else PostMessageW(GetWindow(window,GW_OWNER),WM_RBUTTONUP,0,0);
            return true;
        }
        if(msg==WM_CAPTURECHANGED){
            moving=false;if(job>=0)close();return true;
        }
        if(msg==WM_LBUTTONDOWN){
            if(job>=0 && (x<0||y<0||x>=width||y>=height)){close();return true;}
            pressed=hit(x,y);
            if(job<0 && y<34){moving=true;base=pos;GetCursorPos(&press);SetCapture(window);}
            return true;
        }
        if(msg==WM_LBUTTONUP){
            if(moving){moving=false;ReleaseCapture();return true;}
            int id=pressed;pressed=-1;
            if(id>=0 && hit(x,y)==id){
                if(id!=Dismiss)PostMessageW(GetWindow(window,GW_OWNER),input,id,LPARAM(view->session.id));
                if(job>=0 || finished)close();
            }
            return true;
        }
        return false;
    }
    void redraw(){
        if(!view)return;
        seconds=view->seconds();
        height=job>=0?181:expanded?65:compactHeight;
        width=job>=0?240:expanded?156:compactWidth(seconds);
        if(!resize(px(width),px(height)))return;
        {
            Gdiplus::Graphics g(buffer());g.ScaleTransform(scale,scale);
            draw(g,view->session,seconds,job,hot,expanded,finished);
        }
        place();present(window,pos,255);
    }
public:
    static constexpr int compactHeight=20;
    static constexpr int compactWidth(int sec){return sec>=3600?74:54;}
    ~Panel(){if(window && IsWindow(window))DestroyWindow(window);}
    bool visible()const{return bool(view);}
    void follow(int x,int y){
        if(pinned || expanded || moving || (anchor.x==x && anchor.y==y))return;
        anchor={x,y};
        POINT old=pos;
        place();
        if(old.x!=pos.x || old.y!=pos.y)
            SetWindowPos(window,nullptr,pos.x,pos.y,0,0,SWP_NOACTIVATE|SWP_NOSIZE|SWP_NOZORDER);
    }
    void close(){
        if(!view)return;
        view.reset();moving=expanded=finished=false;hot=pressed=-1;
        KillTimer(window,1);if(GetCapture()==window)ReleaseCapture();
        ShowWindow(window,SW_HIDE);reset();
    }
    void open(HWND owner,std::shared_ptr<const companion::View> next,const Area& bounds,
              int x,int y,int role=-1,bool done=false){
        if(!window){
            WNDCLASSW wc{};wc.lpfnWndProc=route;wc.hInstance=GetModuleHandleW(nullptr);
            wc.lpszClassName=role<0?L"EmmaWoods.Pixel.Clock":L"EmmaWoods.Pixel.Lessons";
            wc.hCursor=LoadCursorW(nullptr,IDC_HAND);
            if(!RegisterClassW(&wc) && GetLastError()!=ERROR_CLASS_ALREADY_EXISTS)return;
            window=CreateWindowExW(WS_EX_NOACTIVATE|WS_EX_LAYERED|WS_EX_TOOLWINDOW,wc.lpszClassName,
                L"陪伴与专注",WS_POPUP,0,0,0,0,owner,nullptr,wc.hInstance,this);
            if(!window)return;
        }
        bool fresh=!view || next->session.id!=view->session.id || finished!=done;
        if(fresh){pinned=expanded=false;hot=pressed=-1;}
        const bool dirty=fresh || job!=role || next->session.paused!=view->session.paused ||
            next->session.minutes!=view->session.minutes;
        view=next;area=bounds;job=role;finished=done;
        float dpi=GetDpiForWindow(owner)/96.f;
        POINT old=anchor;
        if(!pinned && (job>=0 || !expanded))anchor={x,y};
        if(dirty || scale!=dpi || old.x!=anchor.x || old.y!=anchor.y){scale=dpi;redraw();}
        if(fresh){
            ShowWindow(window,SW_SHOWNOACTIVATE);
            if(job>=0)SetCapture(window);
            else if(done)SetTimer(window,1,16000,nullptr);

        }
        if(job<0 && dirty && !done){
            if(view->session.paused)KillTimer(window,1);
            else SetTimer(window,1,1000,nullptr);
        }
    }
    static void draw(Gdiplus::Graphics& g,const Session& s,int sec,int job,int hot,bool wide,bool done){
        using namespace Gdiplus;
        constexpr ARGB green=0xff204b41,leaf=0xff47916d,gold=0xffffcf73,paper=0xfffff6df;
        wchar_t time[24]{};
        if(sec>=3600)swprintf_s(time,L"%d:%02d:%02d",sec/3600,sec/60%60,sec%60);
        else swprintf_s(time,L"%02d:%02d",sec/60,sec%60);
        if(job<0 && !wide){
            // Alpha zero is click-through on a layered window. Keep gaps
            // between digits hoverable without showing a background plate.
            g.Clear(Color(1,0,0,0));
            auto saved=g.Save();
            g.SetSmoothingMode(SmoothingModeAntiAlias);
            FontFamily family(L"Consolas");
            GraphicsPath glyphs;
            glyphs.AddString(time,-1,&family,FontStyleBold,16,PointF(0,0),StringFormat::GenericTypographic());
            RectF ink{};glyphs.GetBounds(&ink);
            g.TranslateTransform((compactWidth(sec)-ink.Width)*.5f-ink.X,
                                 (compactHeight-ink.Height)*.5f-ink.Y);
            Pen outline(Color(0xf0203833),2.2f);outline.SetLineJoin(LineJoinRound);
            SolidBrush fill(Color(s.paused?0xffffdb98:paper));
            g.DrawPath(&outline,&glyphs);g.FillPath(&fill,&glyphs);
            g.Restore(saved);
            return;
        }
        g.Clear(Color(0u));g.SetTextRenderingHint(TextRenderingHintAntiAliasGridFit);
        Font label(L"Microsoft YaHei UI",12,FontStyleBold,UnitPixel),digits(L"Consolas",17,FontStyleBold,UnitPixel);
        auto box=[&](int x,int y,int w,int h,ARGB c){SolidBrush b(c);g.FillRectangle(&b,x,y,w,h);};
        auto text=[&](int x,int y,int w,const wchar_t* str,ARGB c,bool number=false){
            SolidBrush b(c);StringFormat fmt;fmt.SetAlignment(StringAlignmentCenter);
            fmt.SetLineAlignment(StringAlignmentCenter);fmt.SetFormatFlags(StringFormatFlagsNoWrap);
            g.DrawString(str,-1,number?&digits:&label,RectF(float(x),float(y),float(w),22),&fmt,&b);
        };
        int w=job>=0?240:156,h=job>=0?181:65;
        box(4,0,w-8,h,green);box(0,4,w,h-8,green);
        box(5,2,w-10,h-4,paper);box(2,5,w-4,h-10,paper);
        if(job>=0){
            text(10,7,200,L"今天学点什么？",green);text(208,7,22,L"×",green);
            for(int i=0;i<6;++i){
                int x=4+78*(i%3),y=36+56*(i/3);
                box(x,y,76,52,i==job?gold:hot==i?0xffc7e5ce:0xfff3e9cc);
                text(x,y+27,76,labels[i],green);
                icon(g,i,x+38,y+15);
            }
            text(5,151,230,L"换个随机任务",hot==lessons?leaf:green);
            return;
        }
        int progress=std::clamp(140-sec*140/(s.minutes*60),0,140);
        box(8,26,140,4,0xffe5dabb);box(8,26,progress,4,leaf);
        box(11,19,11,3,0xff965136);
        if(progress>=35){box(15,10,3,10,green);box(10,11,6,4,leaf);}
        if(progress>=70)box(18,8,6,5,leaf);
        if(progress>=105){box(12,5,8,6,0xffee855f);if(done)box(14,6,4,4,gold);}
        text(24,3,42,s.rest?L"休息":s.paused?L"暂停":L"专注",green);
        text(62,3,90,done?L"完成啦":time,green,!done);
        for(int i=0;i<3;++i){
            auto id=control(i,done,s.paused);
            const wchar_t* names[]{L"暂停",L"继续",L"+5 分",L"结束",L"休息",L"再来",L"收起"};
            static_assert(sizeof(names)/sizeof(names[0])==Dismiss-Pause+1);
            box(4+i*50,35,48,25,hot==id?gold:0xffe5edd6);
            text(4+i*50,36,48,names[id-Pause],id==More && (s.rest||s.minutes>175)?0xff99aa9a:green);
        }
    }
    static void icon(Gdiplus::Graphics& g,int i,int x,int y){
        auto rect=[&](int a,int b,int w,int h,unsigned c){Gdiplus::SolidBrush brush{Gdiplus::Color(c)};g.FillRectangle(&brush,x+a,y+b,w,h);};
        constexpr unsigned ink=0xff23473e,warm=0xfffdedb3,coral=0xffda6845,sky=0xff83bbb4;
        if(i==Book){rect(-15,-8,30,18,ink);rect(-13,-7,11,13,warm);rect(2,-7,11,13,warm);rect(6,1,3,10,coral);}
        if(i==Notes){rect(-12,-9,20,19,ink);rect(-10,-7,16,15,warm);for(int k=0;k<3;++k)rect(-8,-4+k*4,10,2,ink);
            for(int k=0;k<12;++k)rect(12-k,k-9,3,4,coral);}
        if(i==Computer){rect(-13,-9,26,18,ink);rect(-10,-6,20,11,sky);rect(-16,8,32,3,ink);}
        if(i==Drawing){rect(-2,-12,4,24,ink);rect(-12,-7,24,16,ink);rect(-10,-5,20,12,warm);rect(-4,-4,8,8,coral);}
        if(i==Tablet){rect(-14,-9,28,19,ink);rect(-12,-7,24,14,0xffb2bed5);rect(6,-6,4,4,ink);}
        if(i==Cards){rect(-13,-9,26,18,ink);rect(-11,-7,22,14,warm);rect(-11,-7,22,3,coral);rect(-6,-1,12,2,ink);rect(-6,3,7,2,ink);}
    }
};
}
