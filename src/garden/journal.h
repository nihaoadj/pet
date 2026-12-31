#pragma once
#include "company.h"
#include "../pet.h"
#include "../layer.h"
#include <ctime>

namespace garden::companion {
inline const wchar_t* outfit(int i){
    constexpr const wchar_t* names[]{L"经典",L"偶像",L"宁芙",L"凯蒂",L"维丽斯"};
    return names[i];
}
inline std::wstring itemName(const Entry& e){
    if(e.detail!=int(Food::Cake))return treats[e.detail].name;
    return std::wstring(ingredients[0][ingredient(e.recipe,0)])+L"源麦甜";
}
inline std::wstring memory(const Entry& e){
    switch(e.kind){
    case Kind::Meal:return (e.costumes.size()>1?L"我们一起分了":L"你喂我吃了")+itemName(e);
    case Kind::Gift:return L"你接过了我送的"+itemName(e);
    case Kind::ReunionGift:return L"重逢那天，我把"+itemName(e)+L"递给了你";
    case Kind::Touch:return e.detail==0?L"你摸了摸我的头":e.detail==1?L"你轻轻碰了碰我的脸":L"我们牵了一会儿手";
    case Kind::Focus:return L"陪你安静读了 25 分钟书";
    case Kind::Reunion:return L"好久不见，今天又见到你了";
    case Kind::Social:return e.detail==int(Act::Dance)?L"我们一起跳了支舞":e.detail==int(Act::Share)?L"我们分了一颗草莓":L"我们隔着花园招了招手";
    case Kind::Care:return e.detail==int(Act::Water)?L"给你递了一杯水":e.detail==int(Act::Night)?L"和你道了晚安":L"给你带了一束花";
    }
    return L"";
}
inline std::wstring flavor(int recipe){
    return std::wstring(ingredients[0][ingredient(recipe,0)])+L" · "+ingredients[1][ingredient(recipe,1)]+L" · "+ingredients[2][ingredient(recipe,2)];
}
inline std::wstring dateLabel(int day){
    __time64_t t=day*86400LL;
    struct tm d{};
    _gmtime64_s(&d,&t);
    return std::to_wstring(d.tm_year+1900)+L" 年 "+std::to_wstring(d.tm_mon+1)+L" 月 "+std::to_wstring(d.tm_mday)+L" 日";
}
struct Page {
    int date=0,row=0;
    bool expanded=false;
    void next(const State& s,int today,int dir){
        if(!date)date=today;
        int dst=dir>0?today:0;
        for(auto& d:s.days){
            if(dir>0 && d.day>date)dst=std::min(dst,d.day);
            if(dir<0 && d.day<date)dst=std::max(dst,d.day);
        }
        if(dst && dst!=date){date=dst;row=0;}
    }
    const Day* current(const State& s,int today) const {
        for(auto& d:s.days)if(d.day==(date?date:today))return &d;
        return nullptr;
    }
};
class Journal:private Layer {
    HWND window=nullptr;
    float scale=1;
    POINT pos{};
    Page page;
    std::shared_ptr<const State> state;
    int today=0;
    static constexpr int width=390,height=448;
    static LRESULT CALLBACK route(HWND hwnd,UINT msg,WPARAM w,LPARAM l){
        auto self=reinterpret_cast<Journal*>(GetWindowLongPtrW(hwnd,GWLP_USERDATA));
        if(msg==WM_NCCREATE){
            self=static_cast<Journal*>(reinterpret_cast<CREATESTRUCTW*>(l)->lpCreateParams);
            SetWindowLongPtrW(hwnd,GWLP_USERDATA,reinterpret_cast<LONG_PTR>(self));
        }
        if(msg==WM_MOUSEACTIVATE)return MA_NOACTIVATE;
        if(self && self->state){
            if(msg==WM_LBUTTONUP){self->click(int(short(LOWORD(l))/self->scale),int(short(HIWORD(l))/self->scale));return 0;}
            if(msg==WM_RBUTTONUP || msg==WM_CLOSE){self->close();return 0;}
        }
        if(self && msg==WM_NCDESTROY)self->window=nullptr;
        return DefWindowProcW(hwnd,msg,w,l);
    }
    void click(int x,int y){
        if(x>=345 && y<48){close();return;}
        if(y>=52 && y<104){
            if(state->level.size()>11)MessageBoxW(window,state->level.c_str(),L"好感等级",MB_OK);
        }else if(y>=128 && y<188){
            page.expanded=!page.expanded;
        }else if(y>=189 && y<=224){
            page.next(*state,today,x<108?-1:1);
        }else if(y>=395){
            if(x<130)page.row-=3;
            else if(x>260)page.row+=3;
            else page={};
        }
        redraw();
    }
    void redraw(){
        if(!state || !window)return;
        { Gdiplus::Graphics g(buffer());g.ScaleTransform(scale,scale);draw(g,*state,today,page); }
        present(window,pos,255);
    }
public:
    ~Journal(){if(window)DestroyWindow(window);}
    bool visible() const {return window && bool(state);}
    void close(){
        if(window)ShowWindow(window,SW_HIDE);
        reset();state.reset();
    }
    void update(std::shared_ptr<const State> next,int day){
        if(!visible() || (next==state && day==today))return;
        state=std::move(next);today=day;redraw();
    }
    void open(HWND owner,std::shared_ptr<const State> next,int day,const Area& area,int x,int y){
        if(visible()){close();return;}
        if(!window){
            WNDCLASSW wc{};
            wc.lpfnWndProc=route;wc.lpszClassName=L"EmmaWoods.Pixel.Journal";
            wc.hCursor=LoadCursorW(nullptr,IDC_HAND);wc.hInstance=GetModuleHandleW(nullptr);
            if(!RegisterClassW(&wc) && GetLastError()!=ERROR_CLASS_ALREADY_EXISTS)return;
            window=CreateWindowExW(WS_EX_TOOLWINDOW|WS_EX_LAYERED|WS_EX_NOACTIVATE,wc.lpszClassName,
                    L"艾玛的陪伴日记",WS_POPUP,0,0,0,0,owner,nullptr,wc.hInstance,this);
        }
        if(!window)return;
        scale=std::min({GetDpiForWindow(owner)/96.f,(area.right-area.left)/float(width),(area.bottom-area.top)/float(height)});
        int w=int(std::ceil(width*scale)),h=int(std::ceil(height*scale));
        if(!resize(w,h))return;
        pos={std::clamp(x-w/2,area.left,std::max(area.left,area.right-w)),
             std::clamp(y-h,area.top,std::max(area.top,area.bottom-h))};
        page={};state=std::move(next);today=day;redraw();
        ShowWindow(window,SW_SHOWNOACTIVATE);
    }
    static void draw(Gdiplus::Graphics& g,const State& s,int today,Page& pg){
        using namespace Gdiplus;
        using std::to_wstring;
        constexpr ARGB ink=0xff204e43,muted=0xff537469,paper=0xfffff8e8,gold=0xffffcf73,leaf=0xff458867,white=0xfffffef5;
        g.Clear(Color(0u));
        g.SetTextRenderingHint(TextRenderingHintAntiAliasGridFit);
        Font title(L"Microsoft YaHei UI",17,FontStyleBold,UnitPixel),body(L"Microsoft YaHei UI",14,0,UnitPixel),
             captionFont(L"Microsoft YaHei UI",12,0,UnitPixel);
        auto box=[&](int x,int y,int w,int h,ARGB c){
            SolidBrush b(c);g.FillRectangle(&b,x,y,w,h);
        };
        auto text=[&](int x,int y,int w,const std::wstring& t,ARGB c=0xff204e43,int size=0,bool center=false){
            SolidBrush b(c);
            StringFormat fmt;fmt.SetAlignment(center?StringAlignmentCenter:StringAlignmentNear);
            fmt.SetLineAlignment(StringAlignmentCenter);fmt.SetFormatFlags(StringFormatFlagsNoWrap);
            fmt.SetTrimming(StringTrimmingEllipsisCharacter);
            g.DrawString(t.c_str(),-1,size>0?&title:size<0?&captionFont:&body,RectF(float(x),float(y),float(w),24),&fmt,&b);
        };
        auto flower=[&](int x,int y,int unit,ARGB color){
            for(int d:{-1,1}){
                box(x+d*unit*2-unit,y-unit,2*unit,2*unit,color);
                box(x-unit,y+d*unit*2-unit,2*unit,2*unit,color);
            }
            box(x-unit,y-unit,2*unit,2*unit,gold);
        };
        box(6,0,378,448,ink);box(0,6,390,436,ink);
        box(3,45,384,395,paper);box(7,440,376,5,paper);
        flower(26,23,4,paper);text(48,10,156,L"艾玛的陪伴日记",white,1);
        text(211,11,133,L"相伴第 "+to_wstring(std::max(1,today-s.firstDay+1))+L" 天",gold,0,true);
        text(346,10,36,L"×",paper,1,true);
        text(21,54,206,L"好感   Lv. "+s.level,ink,1);
        text(222,55,153,L"再攒 "+to_wstring(100-s.xp)+L" 点开花",muted,0,true);
        box(23,85,314,10,0xffeadfca);box(23,85,314*s.xp/100,10,0xffe28c76);
        flower(355,89,3,0xffd56963);
        text(21,103,93,L"饱腹  "+to_wstring(s.satiety));
        for(int i=0;i<10;++i){box(114+i*26,111,21,9,0xffe5e5d2);box(114+i*26,111,21*std::clamp(s.satiety-i*10,0,10)/10,9,leaf);}
        box(16,136,358,45,0xffe3eddc);
        text(24,137,342,L"偏爱  "+std::wstring(treats[int(s.favored)].name)+L"  ·  "+ingredients[0][ingredient(s.favoredRecipe,0)]+L"源麦甜",ink);
        text(24,156,342,pg.expanded?flavor(s.favoredRecipe):L"投喂 "+to_wstring(s.totalMeals)+L" 份    陪读 "+to_wstring(s.totalFocus)+L" 次    轻触 "+to_wstring(s.totalTouches)+L" 次    查看配方 ›",muted,-1);
        text(16,193,93,L"‹  前一天",leaf,0,true);
        text(100,193,190,dateLabel(pg.date?pg.date:today),ink,0,true);
        text(285,193,90,L"后一天  ›",leaf,0,true);
        auto d=pg.current(s,today);
        int n=d?int(d->entries.size()):0;
        pg.row=std::clamp(pg.row,0,n?(n-1)/3*3:0);
        if(!n){
            flower(195,268,6,0xffdf8b7c);
            text(20,302,350,L"这页还空着呢。",ink,1,true);
            text(20,331,350,L"摸摸我的头，或是选颗草莓喂我吧。",muted,0,true);
        }
        for(int j=0;j<3 && j+pg.row<n;++j){
            const auto& e=d->entries[j+pg.row];
            int y=228+56*j;
            box(17,y,356,52,white);
            box(17,y,4,52,e.kind==Kind::Meal?0xffefa36c:leaf);
            auto msg=memory(e);
            if(e.count>1)msg+=L"  ×"+to_wstring(e.count);
            text(30,y+3,333,msg);
            std::wstring detail;
            for(int i:e.costumes){
                if(!detail.empty())detail+=L"、";
                detail+=outfit(i);
            }
            if((e.kind==Kind::Meal||e.kind==Kind::Gift||e.kind==Kind::ReunionGift)&&e.detail==int(Food::Cake))
                detail=flavor(e.recipe)+L"  ·  "+detail;
            text(30,y+25,335,detail,muted,-1);
        }
        if(pg.row)text(25,404,80,L"‹ 上页",leaf,0,true);
        text(124,404,142,L"今天  ·  "+to_wstring(pg.row/3+1)+L" / "+to_wstring(std::max(1,(n+2)/3)),ink,0,true);
        if(pg.row+3<n)text(285,404,80,L"下页 ›",leaf,0,true);
    }
};
}
