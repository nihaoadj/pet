#pragma once
#include "../layer.h"
#include "play_stage.h"

namespace garden::play {
// Sparse sprites use a single transparent owner popup. Coordinates are
// relative to the original square, so a moving pet never drags the rain.
struct Sprites {
    enum Shape { Ball,Ring,PetalPink,PetalGold,Butterfly,Flower,Leaf };
    struct Item {Shape shape;Point p;float size,phase;};
    std::array<Item,12> items{};
    int count=0;
    bool clickable=false;
    void add(Shape s,Point p,float size,float phase=0){
        if(count<int(items.size()))items[count++]={s,p,size,phase};
    }
    void sample(const Round& r,const Stage& stage){
        count=0;
        clickable=r.mode==Mode::Ball && r.phase==Phase::Return;
        if(r.mode==Mode::Ball){
            if(clickable)add(Ring,r.ring,2*ringRadius,r.missed?-1.f:r.catchable()?1.f:0.f);
            else if(r.phase==Phase::Reveal && r.age<.22f)add(Ring,r.ring,2*ringRadius,2);
            else if(r.phase==Phase::Drop && r.age<.24f)add(Ring,r.ring,2*ringRadius,-1);
            // The sweep may acquire the ball after the rig has drawn this
            // frame. Keep one last free sprite until the palm takes over.
            if(r.pose.prop!=Prop::Ball && (r.phase==Phase::Drag || r.phase==Phase::Flight ||
               r.phase==Phase::Return || r.phase==Phase::Drop || r.phase==Phase::Reveal || r.phase==Phase::Pickup))
                add(Ball,r.ball,2*radius,r.ball.x*8);
        }else if(r.mode==Mode::Petals){
            if(r.falling){
                bool guide=true;
                for(auto& d:r.drops)if(d.active){
                    add(d.gold?PetalGold:PetalPink,d.pos,d.gold?.066f:.054f,d.phase+r.elapsed*4);
                    if(guide && d.gold && d.pos.y<.31f){
                        add(Butterfly,d.pos+Point{.066f,-.03f},.08f,r.elapsed);
                        guide=false;
                    }
                }
                add(Leaf,{.4f+.55f*std::sin(r.fall),std::fmod(.23f*r.fall,1.f)},.042f,r.fall*3);
            }else if(r.phase==Phase::Finale && !r.petals)
                add(Butterfly,r.palms.hand[1]+Point{.06f*std::sin(r.age*6),-.065f},.09f*r.pose.weight,r.age);
        }else if(!stage.role && stage.alpha>0){
            bool flower=r.mode==Mode::Flower;
            add(flower?Flower:Butterfly,stage.token,(flower?.16f:.115f)*stage.alpha,r.elapsed);
        }
    }
    void draw(Gdiplus::Graphics& g,Point origin,float scale)const{
        using namespace Gdiplus;
        for(int i=0;i<count;++i){
            const auto& a=items[i];
            auto p=a.p*scale-origin;
            float s=std::max(.32f,a.size*scale/16.f);
            auto save=g.Save();
            g.TranslateTransform(std::round(p.x),std::round(p.y));g.ScaleTransform(s,s);
            auto rect=[&](int x,int y,int w,int h,ARGB c){
                SolidBrush brush(c);g.FillRectangle(&brush,x,y,w,h);
            };
            auto disk=[&](int x,int y,int w,int h,ARGB c){
                SolidBrush brush(c);g.FillEllipse(&brush,x,y,w,h);
            };
            switch(a.shape){
            case Ball:
                if(clickable)disk(-12,-12,24,24,0x18fff5b8);
                disk(-8,-8,16,16,0xff264154);disk(-7,-7,14,14,0xff197380);
                disk(-7,-7,13,12,0xff39c6c2);
                g.RotateTransform(32+a.phase*57);
                rect(-7,-2,14,4,0xffffc35b);rect(-7,-2,14,1,0xfffff0b2);
                rect(-5,-4,3,2,0xfff7ffeb);break;
            case Ring:{
                // A layered window passes fully transparent pixels through.
                // A light fill makes the centre of the ring a real target.
                const bool open=a.phase==1,miss=a.phase<0,hit=a.phase==2;
                disk(-8,-8,16,16,miss?0x88ef997d:open||hit?0x9940d992:0x33fff5b8);
                Pen outside(Color(miss?0xff893953:open?0xff12674e:0xb6296258),open?2.5f:1.85f);
                Pen inside(Color(miss?0xffffc3bd:open||hit?0xffbcffce:0xffffe89c),open?1.5f:.93f);
                g.DrawEllipse(&outside,-7,-7,14,14);g.DrawEllipse(&inside,-7,-7,14,14);
                if(open){
                    // Keep the cue visible beyond the ball at the centre.
                    for(int d:{-1,1}){
                        rect(d*10-1,-1,3,2,0xff57f3a0);
                        rect(-1,d*10-1,2,3,0xff57f3a0);
                    }
                }else if(hit || miss){
                    Pen mark(Color(miss?0xff822839:0xff285746),1.4f);
                    if(miss){
                        g.DrawLine(&mark,-2,-2,2,2);g.DrawLine(&mark,-2,2,2,-2);
                    }else{
                        g.DrawLine(&mark,-3,0,-1,2);g.DrawLine(&mark,-1,2,3,-2);
                    }
                }else rect(-1,-1,2,2,0xffffefbf);
                break;
            }
            case Flower:
                // Leave a break in the stem where two gloved fingers close.
                rect(-1,-5,2,4,0xff388558);rect(-1,1,2,5,0xff347353);
                rect(1,2,3,2,0xff7fc454);rect(-4,-3,3,2,0xff75bb66);
                disk(-5,-12,10,10,0xff993c55);
                for(int j=0;j<5;++j){
                    float b=j*1.25664f;
                    disk(int(std::round(3*std::cos(b)))-2,int(std::round(3*std::sin(b)))-9,4,4,0xffff8090);
                }
                disk(-2,-9,4,4,0xffffdb79);break;
            case Butterfly:{
                float wing=.45f+.54f*std::abs(std::sin(a.phase*12));
                g.ScaleTransform(wing,1);
                for(int x:{-1,1}){
                    disk(x<0?-8:0,-6,8,9,0xff285372);disk(x<0?-7:1,-5,6,7,0xff6adeea);
                    disk(x<0?-6:1,1,5,5,0xff3289ac);rect(x*4-1,-4,2,3,0xfffcffcf);
                }
                rect(-1,-4,2,9,0xff2c425a);break;
            }
            default:{
                const bool gold=a.shape==PetalGold,leaf=a.shape==Leaf;
                g.RotateTransform(57*a.phase);
                disk(-5,-7,10,14,leaf?0xbb50895c:gold?0xffad641b:0xffbc5272);
                disk(-4,-6,8,12,leaf?0xcc99c172:gold?0xffffbd42:0xffff9baa);
                rect(-2,-4,3,5,gold?0xfffff5aa:leaf?0xffdfe898:0xffffe3cb);
                if(gold)rect(4,-7,3,3,0xfffff1c1);
            }}
            g.Restore(save);
        }
    }
};
class Overlay:private Layer {
    HWND window=nullptr;
    int w=0,h=0;
    bool active=false;
    static LRESULT CALLBACK route(HWND hwnd,UINT code,WPARAM wp,LPARAM lp){
        if(code==WM_MOUSEACTIVATE)return MA_NOACTIVATE;
        if(code==WM_LBUTTONDOWN){
            POINT p{short(LOWORD(lp)),short(HIWORD(lp))};
            ClientToScreen(hwnd,&p);
            return SendMessageW(GetWindow(hwnd,GW_OWNER),catchEvent,WPARAM(p.x),LPARAM(p.y));
        }
        return DefWindowProcW(hwnd,code,wp,lp);
    }
public:
    static constexpr wchar_t name[]=L"EmmaWoods.Pixel.Play";
    static constexpr UINT catchEvent=WM_APP+84;
    ~Overlay(){close();}
    void close(){
        if(window && IsWindow(window))DestroyWindow(window);
        window=nullptr;w=h=0;active=false;reset();
    }
    bool show(HWND owner,POINT base,int size,BYTE opacity,const Sprites& sprites){
        if(!sprites.count){
            if(window && IsWindowVisible(window))ShowWindow(window,SW_HIDE);
            return true;
        }
        if(!window){
            WNDCLASSW wc{};
            wc.lpfnWndProc=route;wc.hInstance=GetModuleHandleW(nullptr);
            wc.lpszClassName=name;wc.hCursor=LoadCursorW(nullptr,IDC_HAND);
            if(!RegisterClassW(&wc) && GetLastError()!=ERROR_CLASS_ALREADY_EXISTS)return false;
            window=CreateWindowExW(WS_EX_TRANSPARENT|WS_EX_LAYERED|WS_EX_TOOLWINDOW|WS_EX_NOACTIVATE,
                name,L"Gardener.Play",WS_POPUP,0,0,0,0,owner,nullptr,wc.hInstance,nullptr);
            if(!window)return false;
        }
        if(active!=sprites.clickable){
            const LONG style=GetWindowLongW(window,GWL_EXSTYLE);
            if(!SetWindowLongW(window,GWL_EXSTYLE,sprites.clickable?
                style&~WS_EX_TRANSPARENT:style|WS_EX_TRANSPARENT))return false;
            active=sprites.clickable;
        }
        Point lo{1e6f,1e6f},hi{-1e6f,-1e6f};
        for(int i=0;i<sprites.count;++i){
            const auto& a=sprites.items[i];auto p=a.p*float(size);
            const float pad=std::ceil(.8f*a.size*size)+3;
            lo.x=std::min(lo.x,p.x-pad);lo.y=std::min(lo.y,p.y-pad);
            hi.x=std::max(hi.x,p.x+pad);hi.y=std::max(hi.y,p.y+pad);
        }
        lo={std::floor(lo.x),std::floor(lo.y)};
        // Grow in small blocks, reuse the DIB while petals approach the rim.
        w=std::max(w,(int(hi.x-lo.x)+32)&~31);h=std::max(h,(int(hi.y-lo.y)+32)&~31);
        if(!resize(w,h))return false;
        {
            Gdiplus::Graphics g(buffer());g.Clear(Gdiplus::Color(0,0,0,0));
            sprites.draw(g,lo,float(size));
        }
        if(!present(window,{base.x+LONG(lo.x),base.y+LONG(lo.y)},opacity))return false;
        if(!IsWindowVisible(window))ShowWindow(window,SW_SHOWNOACTIVATE);
        return true;
    }
};
}
