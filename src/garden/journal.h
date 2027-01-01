#pragma once
#include "company.h"
#include "../pet.h"
#include "../layer.h"
#include <ctime>
#include <optional>

namespace garden::companion {
inline const wchar_t* outfit(int i){
    if(int(costumeFrom(i))!=i)return L"旧装扮";
    return roleNames[costumeIndex(i)];
}
inline std::wstring itemName(const Entry& e){
    if(e.detail==int(Food::MilkTea) && e.recipe!=milkTeaRecipe)return L"糖果";
    if(e.detail!=int(Food::Cake))return treats[e.detail].name;
    return std::wstring(ingredients[0][ingredient(e.recipe,0)])+treats[int(Food::Cake)].name;
}
inline std::wstring memory(const Entry& e){
    switch(e.kind){
    case Kind::Meal:{
        const bool drink=e.detail==int(Food::Milk) ||
                         (e.detail==int(Food::MilkTea) && e.recipe==milkTeaRecipe);
        if(drink)return (e.costumes.size()>1?L"我们一起喝了":L"你给我喝了")+itemName(e);
        return (e.costumes.size()>1?L"我们一起分了":L"你喂我吃了")+itemName(e);
    }
    case Kind::Gift:return L"你接过了我送的"+itemName(e);
    case Kind::ReunionGift:return L"重逢那天，我把"+itemName(e)+L"递给了你";
    case Kind::Touch:return e.detail==0?L"你摸了摸我的头":e.detail==1?L"你轻轻碰了碰我的脸":L"我们牵了一会儿手";
    case Kind::Focus:return L"和你一起专注了 "+std::to_wstring(e.detail?e.detail:25)+L" 分钟";
    case Kind::Play:
        if(e.detail==3)return L"我们在花园里打了一场羽毛球";
        return e.detail==0?L"和你玩了一会儿抛接球":e.detail==1?L"你猜了猜草莓藏在哪只手":L"我们看了一场花瓣雨";
    case Kind::Theatre:
        return e.detail==0?L"我为同伴画了一张像":e.detail==1?L"我送给同伴一朵花":L"我们一起追着蝴蝶跑";
    case Kind::Milestone:
        return e.detail==0?L"相伴一周，送你一封手写信":e.detail==1?L"相伴三十天，送你一个花环":
               e.detail==2?L"相伴百日，送你一幅纪念画":L"相伴 365 天，和你翻开回忆册";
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
constexpr int summaryHeight=54;
struct Page {
    int date=0,row=0;

    std::optional<Entry> detail;
    static constexpr int capacity=3;
    static bool backHit(int x,int y){return x>=0 && x<64 && y>=0 && y<38;}
    int adjacent(const State& s,int today,int dir)const{
        int from=date?date:today;
        int dst=dir>0 && from<today?today:0;
        for(auto& d:s.days){
            if(dir>0 && d.day>from && d.day<=today)dst=std::min(dst,d.day);
            if(dir<0 && d.day<from)dst=std::max(dst,d.day);
        }
        return dst;
    }
    void next(const State& s,int today,int dir){
        if(int dst=adjacent(s,today,dir)){date=dst;row=0;}
    }
    const Day* current(const State& s,int today) const {
        for(auto& d:s.days)if(d.day==(date?date:today))return &d;
        return nullptr;
    }
    void turn(const State& s,int today,int dir){
        auto d=current(s,today);
        int last=d && !d->entries.empty()?(int(d->entries.size())-1)/capacity*capacity:0;
        row=std::clamp(row+dir*capacity,0,last);
    }
    void select(const State& s,int today,int x,int y){
        if(y<38){
            if(backHit(x,y))detail.reset();
            return;
        }
        if(detail)return;
        y-=summaryHeight;
        if(y<38)return;
        if(y<74){
            if(x<53 || x>=215)next(s,today,x<53?-1:1);
        }else if(y<230){
            auto d=current(s,today);
            int index=row+(y-74)/52;
            if(d && index<int(d->entries.size()) && x>=12 && x<256 && (y-74)%52<48){
                // Pin the selected facts while new entries arrive at the front.
                detail=d->entries[index];
                if(!date)date=today;
            }
        }else if(x<84 || x>=184)turn(s,today,x<84?-1:1);
        else *this={};
    }
};
class Journal:private Layer {
    HWND window=nullptr;
    float scale=1;
    POINT pos{};
    Page page;
    std::shared_ptr<const State> state;
    int today=0;
    int wheel=0;
    unsigned turns=0;
    static LRESULT CALLBACK route(HWND hwnd,UINT msg,WPARAM w,LPARAM l){
        auto self=reinterpret_cast<Journal*>(GetWindowLongPtrW(hwnd,GWLP_USERDATA));
        if(msg==WM_NCCREATE){
            self=static_cast<Journal*>(reinterpret_cast<CREATESTRUCTW*>(l)->lpCreateParams);
            SetWindowLongPtrW(hwnd,GWLP_USERDATA,reinterpret_cast<LONG_PTR>(self));
        }
        if(msg==WM_MOUSEACTIVATE)return MA_NOACTIVATE;
        if(self && self->state){
            if(msg==WM_LBUTTONUP){self->click(int(short(LOWORD(l))/self->scale),int(short(HIWORD(l))/self->scale));return 0;}
            if(msg==WM_MOUSEWHEEL && !self->page.detail){
                self->wheel+=GET_WHEEL_DELTA_WPARAM(w);
                int steps=self->wheel/WHEEL_DELTA;
                self->wheel%=WHEEL_DELTA;
                if(steps){
                    int old=self->page.row;
                    self->page.turn(*self->state,self->today,-steps);
                    if(old!=self->page.row){++self->turns;self->redraw();}
                }
                return 0;
            }
            if(msg==WM_RBUTTONUP || msg==WM_CLOSE){self->close();return 0;}
        }
        if(self && msg==WM_NCDESTROY)self->window=nullptr;
        return DefWindowProcW(hwnd,msg,w,l);
    }
    void click(int x,int y){
        if(x>=232 && y<38){close();return;}
        if(Page::backHit(x,y) && !page.detail){
            HWND owner=GetWindow(window,GW_OWNER);
            close();
            if(owner)SendMessageW(owner,backToMenu,0,0);
            return;
        }
        if(!page.detail && y>=42 && y<72 && state->level.size()>6)
            MessageBoxW(window,state->level.c_str(),L"好感等级",MB_OK);
        wheel=0;
        auto old=page.date? page.date:today;
        int row=page.row;
        bool detail=page.detail.has_value();
        page.select(*state,today,x,y);
        if(old!=(page.date?page.date:today) || row!=page.row ||
           detail!=page.detail.has_value())++turns;
        redraw();
    }
    void redraw(){
        if(!state || !window)return;
        { Gdiplus::Graphics g(buffer());g.ScaleTransform(scale,scale);draw(g,*state,today,page); }
        present(window,pos,255);
    }
public:
    static constexpr UINT backToMenu=WM_APP+73;
    static constexpr int width=268,height=268+summaryHeight;
    unsigned pageTurns()const{return turns;}
    ~Journal(){if(window)DestroyWindow(window);}
    bool visible() const {return window && bool(state);}
    void close(){
        if(window)ShowWindow(window,SW_HIDE);
        reset();state.reset();page={};wheel=0;
    }
    uint64_t revision=0;
    void update(std::shared_ptr<const State> next,int day,uint64_t generation=0){
        if(revision!=generation){revision=generation;page={};wheel=0;}
        if(!visible() || (next==state && day==today))return;
        if(day!=today && !page.date)page.row=0;
        state=std::move(next);today=day;
        if(!page.detail && page.date && page.date!=day && !page.current(*state,today))page={};
        redraw();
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
        constexpr ARGB faint=0xff9baa98,peach=0xffe78768,sage=0xffe4efd9;
        auto pill=[&](int x,int y,int w,int h,ARGB color){
            box(x+3,y,w-6,h,color);box(x,y+3,w,h-6,color);
        };
        auto arrow=[&](int x,int y,int dir,ARGB color){
            for(int i=-3;i<=3;++i)box(x-dir*2*std::abs(i),y+i*2,3,2,color);
        };
        box(6,0,width-12,height,ink);box(0,6,width,height-12,ink);
        box(3,38,width-6,height-46,paper);box(8,height-8,width-16,5,paper);
        pill(7,7,54,24,0xff38695b);
        for(int k=0;k<4;++k)for(int sign:{-1,1})box(12+2*k,18+sign*2*k,2,2,paper);
        box(13,18,12,2,paper);
        text(25,7,34,L"返回",paper,-1,true);
        text(64,6,width-128,pg.detail?L"这段回忆":L"艾玛的陪伴日记",white,1,true);
        text(231,6,32,L"×",paper,1,true);

        // Keep the essentials on every diary page, including individual memories.
        box(3,38,262,summaryHeight,sage);
        text(12,41,118,L"Lv. "+s.level,ink,0);
        auto days=to_wstring(std::max(1,today-s.firstDay+1));
        const int badgeWidth=12+10*int(days.size()),badgeX=203-badgeWidth/2;
        text(badgeX-47,42,45,L"相伴第",muted,-1,true);
        pill(badgeX,41,badgeWidth,23,0xffffdc86);
        text(badgeX,40,badgeWidth,days,ink,1,true);
        text(badgeX+badgeWidth+1,42,18,L"天",muted,-1,true);
        auto gauge=[&](int x,const wchar_t* label,int value,ARGB color){
            text(x,63,62,std::wstring(label)+L" "+to_wstring(value),ink,-1);
            box(x+63,72,51,7,0xffcbdac3);
            if(value>0)box(x+63,72,std::max(1,51*value/100),7,color);
        };
        gauge(12,L"好感",s.xp,0xffdf7d70);
        gauge(139,L"饱腹",s.satiety,0xffe6a038);
        auto original=g.Save();
        g.TranslateTransform(0,float(summaryHeight));
        text(43,44,182,dateLabel(pg.date?pg.date:today),ink,0,true);
        auto cake=[](const Entry& e){
            return (e.kind==Kind::Meal || e.kind==Kind::Gift || e.kind==Kind::ReunionGift)
                && e.detail==int(Food::Cake);
        };
        auto who=[](const Entry& e,size_t start,size_t end){
            std::wstring label;
            for(size_t i=start;i<std::min(end,e.costumes.size());++i){
                if(i>start)label+=L"、";
                label+=outfit(e.costumes[i]);
            }
            return label;
        };
        if(pg.detail){
            auto& e=*pg.detail;
            pill(12,75,244,173,white);
            // A pair of full outfit names fits each line, including the Latin titles.
            int lines=int(e.costumes.size()+1)/2;
            int shift=std::max(0,lines-2)*7;
            flower(134,93-shift/2,3,peach);
            text(14,112-shift,240,memory(e),ink,0,true);
            if(cake(e))text(14,139-shift,240,flavor(e.recipe),muted,-1,true);
            int y=166-shift-(lines>2?7:0);
            for(int i=0;i<lines;++i)
                text(14,y+i*18,240,who(e,i*2,i*2+2),leaf,-1,true);
            if(e.count>1)text(14,217,240,L"共 "+to_wstring(e.count)+L" 次",muted,-1,true);
            g.Restore(original);
            return;
        }
        arrow(21,55,-1,pg.adjacent(s,today,-1)?leaf:faint);
        arrow(244,55,1,pg.adjacent(s,today,1)?leaf:faint);
        auto d=pg.current(s,today);
        int n=d?int(d->entries.size()):0;
        pg.turn(s,today,0);
        if(!n){
            flower(134,114,5,peach);
            text(12,145,244,L"这页还空着呢。",ink,1,true);
            text(9,173,250,L"摸摸我的头，或是选颗草莓喂我吧。",muted,0,true);
        }
        for(int j=0;j<Page::capacity && j+pg.row<n;++j){
            const auto& e=d->entries[j+pg.row];
            int y=74+52*j;
            box(12,y,244,48,white);
            box(12,y,3,48,e.kind==Kind::Meal?peach:e.kind==Kind::Focus?0xff76a3b1:leaf);
            text(20,y+1,218,memory(e));
            std::wstring detail=e.costumes.size()>2?
                who(e,0,1)+L" 等 "+to_wstring(e.costumes.size())+L" 位":who(e,0,2);
            if(e.count>1)detail=L"×"+to_wstring(e.count)+L"  "+detail;
            text(20,y+22,218,detail,muted,-1);
            arrow(245,y+23,1,0xffacbeac);
        }
        const bool past=pg.date && pg.date!=today;
        if(pg.row)text(7,234,74,L"‹ 上页",leaf,0,true);
        if(past || n>Page::capacity){
            auto label=past?L"回今天":L"今天";
            text(79,234,110,label+std::wstring(L" · ")+to_wstring(pg.row/Page::capacity+1)+L" / "+
                to_wstring(std::max(1,(n+Page::capacity-1)/Page::capacity)),ink,-1,true);
        }else text(67,234,134,L"今天",muted,-1,true);
        if(pg.row+Page::capacity<n)text(187,234,74,L"下页 ›",leaf,0,true);
        g.Restore(original);
    }
};
}
