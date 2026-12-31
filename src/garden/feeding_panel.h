#pragma once
#include "food_art.h"
#include "../layer.h"
#include <bitset>
#include <string>

namespace garden::feeding {
constexpr int panelWidth=352,panelHeight=282;
constexpr POINT cakeCenter{42,64},platterCenter{48,73};
struct Cell {
    int x,y,w,h;
    constexpr bool contains(float px,float py) const {
        return px>=x && py>=y && px<x+w && py<y+h;
    }
};
// Food IDs are saved in the diary. Rank tiles at compile time, keeping ties in ID order.
inline constexpr auto foodSlots=[]{
    std::array<int,std::size(treats)> slots{};
    for(int i=0;i<int(Food::Count);++i)
        for(int j=0;j<int(Food::Count);++j)
            if(treats[j].seconds<treats[i].seconds ||
               (treats[j].seconds==treats[i].seconds && j<i))++slots[i];
    return slots;
}();
constexpr Cell tileRect(int id) {
    int slot=foodSlots[id];
    return {14+82*(slot%4),46+88*(slot/4),78,84};
}
constexpr POINT tileCenter(int i) {return {tileRect(i).x+39,tileRect(i).y+22};}
constexpr Cell optionRect(int i) {return {14+110*(i/5),106+25*(i%5),104,23};}
constexpr Cell personRect(int i) {return {14+164*(i%2),108+31*(i/2),160,28};}
constexpr Cell savedRect(int row) {return {14,49+36*row,324,33};}
constexpr Cell dismiss{314,6,30,31},back{9,6,49,31},share{220,8,86,27};
constexpr Cell cakeTile=tileRect(int(Food::Cake));
constexpr Cell editCake{cakeTile.x+4,cakeTile.y+60,cakeTile.w-8,21};
constexpr Cell shuffle{177,53,73,29},star{256,53,82,29};
constexpr Cell serveCake{14,238,190,29},splitCake{210,238,128,29};
constexpr Cell prevPage{14,237,95,30},nextPage{243,237,95,30},confirm{14,238,324,29};
enum Control {
    closeButton=int(Food::Count),editButton,shareButton,returnButton,shuffleButton,starButton,
    serveButton,savedButton,prevButton,nextButton,confirmButton,
    optionBase,personBase=optionBase+15,savedBase=personBase+8
};
constexpr int choiceAt(float x,float y) {
    if(dismiss.contains(x,y))return closeButton;
    if(share.contains(x,y))return shareButton;
    if(editCake.contains(x,y))return editButton;
    for(int i=0;i<int(Food::Count);++i)if(tileRect(i).contains(x,y))return i;
    return -1;
}

enum class Page { Menu, Recipe, Saved, Guests };
struct TrayView {
    // These are snapshots from the coordinator. Only the draft belongs to the editor.
    unsigned available=0,slot=0;
    int satiety=60,reserved=0;
    int recipe=0;
    std::bitset<125> favorites;
    Food favoriteFood=Food::Strawberry;
    int favoriteRecipe=-1;
    std::array<std::wstring,8> names;

    Page page=Page::Menu;
    bool sharing=false,fromRecipe=false;
    Food food=Food::Cake;
    int draft=0,offset=0;
    unsigned guests=0;
    unsigned host() const {return 1u<<slot;}
    unsigned participants() const {return (guests & available & 255u) | host();}
    int people() const {return int(std::bitset<8>(participants()).count());}
    bool liked(Food f,int code) const {
        return f==favoriteFood || (f==Food::Cake && code==favoriteRecipe);
    }
    MealValue estimate(Food f,int code) const {
        return mealValue(f,liked(f,code),satiety+reserved);
    }
    int savedRecipe(int row) const {
        int n=offset+row;
        for(int i=0;i<125;++i)if(favorites[i] && n--==0)return i;
        return -1;
    }
    int controlAt(float x,float y) const {
        if(page==Page::Menu)return choiceAt(x,y);
        if(dismiss.contains(x,y))return closeButton;
        if(back.contains(x,y))return returnButton;
        if(page==Page::Recipe){
            if(share.contains(x,y) && favorites.any())return savedButton;
            if(star.contains(x,y))return starButton;
            if(shuffle.contains(x,y))return shuffleButton;
            if(serveCake.contains(x,y))return serveButton;
            if(splitCake.contains(x,y))return shareButton;
            for(int i=0;i<15;++i)if(optionRect(i).contains(x,y))return optionBase+i;
        } else if(page==Page::Saved){
            if(prevPage.contains(x,y) && offset>0)return prevButton;
            if(nextPage.contains(x,y) && offset+5<int(favorites.count()))return nextButton;
            for(int i=0;i<5;++i)if(savedRect(i).contains(x,y) && savedRecipe(i)>=0)return savedBase+i;
        } else {
            if(confirm.contains(x,y) && people()>1)return confirmButton;
            for(int i=0;i<8;++i)if(personRect(i).contains(x,y) && (available & ~host() & (1u<<i)))return personBase+i;
        }
        return -1;
    }
};

inline void icon(Gdiplus::Graphics& g,Food food,float x,float y,float width,int recipe=0,int people=1) {
    using namespace Gdiplus;
    auto saved=g.Save();
    const auto& art=sprite(food,false,food==Food::Cake?recipe:0,people);
    Bitmap bitmap(art.n,art.n,art.n*4,PixelFormat32bppPARGB,
        reinterpret_cast<BYTE*>(const_cast<unsigned*>(art.pixels.data())));
    g.SetInterpolationMode(InterpolationModeNearestNeighbor);
    g.SetPixelOffsetMode(PixelOffsetModeHalf);
    g.DrawImage(&bitmap,x-width/2,y-width/2,width,width);
    g.Restore(saved);
}

// Paint only when a choice or hover changes. The same rectangles drive input and artwork.
class TrayPainter {
    using Color=Gdiplus::Color;
    using Ink=Gdiplus::ARGB;
    static constexpr Ink pine=0xff204e43,fern=0xff34755a,muted=0xff55766b,
        cream=0xfffdf6e4,light=0xfffffcf3,honey=0xffffdf97,pale=0xffe2eddc,edge=0xffd7daca;
    Gdiplus::Graphics& g;
    const TrayView& v;
    int hot;
    Gdiplus::Font heading{L"Microsoft YaHei UI",15,Gdiplus::FontStyleBold,Gdiplus::UnitPixel};
    Gdiplus::Font body{L"Microsoft YaHei UI",13,Gdiplus::FontStyleRegular,Gdiplus::UnitPixel};
    Gdiplus::Font caption{L"Microsoft YaHei UI",12,Gdiplus::FontStyleRegular,Gdiplus::UnitPixel};
    void text(Cell r,const std::wstring& label,Ink color,bool left=false,int size=0){
        using namespace Gdiplus;
        StringFormat style;
        style.SetAlignment(left?StringAlignmentNear:StringAlignmentCenter);
        style.SetLineAlignment(StringAlignmentCenter);
        style.SetFormatFlags(StringFormatFlagsNoWrap);
        style.SetTrimming(StringTrimmingEllipsisCharacter);
        SolidBrush brush{Color(color)};
        g.DrawString(label.c_str(),-1,size>0?&heading:size<0?&caption:&body,
            RectF(float(r.x),float(r.y),float(r.w),float(r.h)),&style,&brush);
    }
    void box(Cell r,Ink color,Ink outline,int radius=6){
        using namespace Gdiplus;
        GraphicsPath p;
        int d=radius*2;
        p.AddArc(r.x,r.y,d,d,180,90);
        p.AddArc(r.x+r.w-d,r.y,d,d,270,90);
        p.AddArc(r.x+r.w-d,r.y+r.h-d,d,d,0,90);
        p.AddArc(r.x,r.y+r.h-d,d,d,90,90);
        p.CloseFigure();
        SolidBrush fill{Color(color)};Pen pen(Color(outline),1);
        g.FillPath(&fill,&p);g.DrawPath(&pen,&p);
    }
    void button(Cell r,int id,const std::wstring& label,bool active=false,bool disabled=false){
        Ink bg=disabled?edge:id==hot?honey:active?fern:pale;
        box(r,bg,active&&!disabled?pine:bg);
        text(r,label,disabled?muted:active&&id!=hot?light:pine);
    }
    void title(){
        using namespace Gdiplus;
        box({3,5,346,275},0x49373b33,0x22373b33,14);
        box({2,2,348,273},cream,pine,14);
        box({3,3,346,37},pine,pine,12);
        SolidBrush header{Color(pine)};
        g.FillRectangle(&header,3,21,346,19);
        if(v.page==Page::Menu){
            SolidBrush center{Color(0xffefa945)},petals{Color(light)},leaf{Color(0xff98cf80)};
            g.FillRectangle(&leaf,23,20,3,13);
            g.FillRectangle(&leaf,18,26,5,5);
            g.FillRectangle(&leaf,15,26,4,3);
            g.FillRectangle(&leaf,26,28,5,4);
            g.FillRectangle(&leaf,30,26,4,4);
            for(int x:{18,25})for(int y:{11,17})g.FillRectangle(&petals,x,y,6,6);
            g.FillRectangle(&petals,21,14,7,7);
            g.FillRectangle(&center,22,15,5,5);
            text({43,5,170,32},v.sharing?L"选一份分享":L"投喂园丁",light,true,1);
            button(share,shareButton,v.sharing?L"单独投喂":L"一起吃");
        } else {
            text(back,L"‹ 返回",hot==returnButton?honey:light);
            text({69,5,148,32},v.page==Page::Recipe?L"定制蛋糕":
                v.page==Page::Guests?L"一起吃":L"收藏的配方",light,true,1);
            if(v.page==Page::Recipe)
                button(share,savedButton,L"收藏夹 "+std::to_wstring(v.favorites.count()),false,v.favorites.none());
        }
        if(hot==closeButton)box(dismiss,fern,fern);
        Pen cross(Color(light),1.7f);
        g.DrawLine(&cross,324,16,334,26);
        g.DrawLine(&cross,324,26,334,16);
    }
    void foods(bool dragging,bool overPet){
        for(int i=0;i<int(Food::Count);++i){
            auto cell=tileRect(i);
            const auto center=tileCenter(i);
            bool active=i==hot || (hot==editButton && Food(i)==Food::Cake);
            box(cell,active?pale:light,active?fern:edge,9);
            icon(g,Food(i),float(center.x),float(center.y),40,v.recipe);
            text({cell.x,cell.y+39,cell.w,23},treats[i].name,pine);
            auto time=std::to_wstring(treats[i].seconds)+L" 秒";
            if(Food(i)==Food::Cake){
                box(editCake,hot==editButton?honey:pine,pine,5);
                text(editCake,time+L" · DIY",hot==editButton?pine:cream,false,-1);
            } else text({cell.x,cell.y+59,cell.w,22},time,muted,false,-1);
            if(v.liked(Food(i),v.recipe))text({cell.x+58,cell.y+3,18,18},L"♥",0xffca554d);
        }
        int i=hot==editButton?int(Food::Cake):hot;
        std::wstring note;
        if(dragging)note=overPet?L"松开就能接住啦":L"拖到园丁身上，松开投喂";
        else if(i>=0 && i<int(Food::Count)){
            const Treat& t=treats[i];
            const auto value=v.estimate(Food(i),v.recipe);
            note=std::wstring(t.name)+(v.liked(Food(i),v.recipe)?L" · 偏爱":L"")+
                L" · 饱腹 +"+std::to_wstring(value.nutrition)+L" · 好感 +"+std::to_wstring(value.affection);
        } else if(v.sharing)note=L"先选食物，再勾选一起吃的园丁";
        else if(v.satiety>=100)note=L"吃饱啦，还能一起吃，好感不再增加";
        else if(v.satiety+v.reserved>=100)note=L"这餐的份量够啦，再喂不加好感";
        else if(appetite(v.satiety)==Appetite::Hungry)note=L"肚子咕咕叫啦，想吃点小点心。";
        else note=L"单击食物，或拖给园丁";
        box({14,229,324,37},overPet?honey:pale,overPet?honey:pale,8);
        text({14,229,324,37},note,pine);
    }
    void recipe(){
        icon(g,Food::Cake,float(cakeCenter.x),float(cakeCenter.y),50,v.draft);
        const auto fruit=ingredients[0][ingredient(v.draft,0)];
        text({75,45,96,21},std::wstring(fruit)+treats[int(Food::Cake)].name,pine,true);
        if(v.liked(Food::Cake,v.draft))text({153,46,18,18},L"♥",0xffca554d);
        const auto& cake=treats[int(Food::Cake)];
        const auto value=v.estimate(Food::Cake,v.draft);
        text({75,65,99,20},std::to_wstring(cake.seconds)+L" 秒 · 好感 +"+std::to_wstring(value.affection),muted,true,-1);
        button(shuffle,shuffleButton,L"随机搭配");
        button(star,starButton,v.favorites[v.draft]?L"取消收藏":L"收藏配方",v.favorites[v.draft]);
        const wchar_t* layer[]{L"水果",L"奶冻",L"慕斯与脆脆"};
        for(int i=0;i<3;++i){
            text({14+i*110,85,104,20},layer[i],muted,false,-1);
            for(int j=0;j<5;++j){
                auto cell=optionRect(i*5+j);
                bool selected=ingredient(v.draft,i)==j;
                Ink bg=hot==optionBase+i*5+j?honey:selected?pine:light;
                box(cell,bg,selected?pine:edge,5);
                text(cell,ingredients[i][j],bg==pine?light:pine);
            }
        }
        button(serveCake,serveButton,L"做好啦",!v.sharing);
        button(splitCake,shareButton,L"一起吃",v.sharing);
    }
    void saved(){
        const int count=int(v.favorites.count());
        for(int i=0;i<5;++i){
            int recipe=v.savedRecipe(i);
            if(recipe<0)break;
            Cell r=savedRect(i);
            box(r,hot==savedBase+i?honey:light,v.draft==recipe?fern:edge);
            icon(g,Food::Cake,35,float(r.y+16),32,recipe);
            std::wstring label=ingredients[0][ingredient(recipe,0)];
            for(int k=1;k<3;++k){label+=L" · ";label+=ingredients[k][ingredient(recipe,k)];}
            text({55,r.y,278,r.h},label,pine,true);
        }
        button(prevPage,prevButton,L"上一页",false,v.offset==0);
        button(nextPage,nextButton,L"下一页",false,v.offset+5>=count);
        text({114,237,124,30},std::to_wstring(v.offset/5+1)+L" / "+std::to_wstring((count+4)/5),muted);
    }
    void guests(){
        const int n=v.people();
        auto count=std::to_wstring(n);
        icon(g,v.food,float(platterCenter.x),float(platterCenter.y),65,v.draft,n);
        text({93,45,230,28},std::wstring(treats[int(v.food)].name)+L"   ·   "+count+L" 人",pine,true,1);
        bool hasOthers=(v.available & ~v.host())!=0;
        std::wstring summary=hasOthers?L"请选择至少一位空闲的同伴":L"现在只有我能接住食物";
        if(n>1){
            const auto value=v.estimate(v.food,v.draft);
            summary=(v.food==Food::Cake||v.food==Food::Pizza)?L"每人 1 块":
                    (v.food==Food::MilkTea||v.food==Food::Milk)?L"每人 1 小杯":L"每人 1 份";
            summary+=L" · 整餐好感 +"+std::to_wstring(value.affection);
        }
        text({93,72,238,25},summary,muted,true);
        for(int i=0;i<8;++i){
            auto r=personRect(i);
            bool host=unsigned(i)==v.slot,checked=(v.participants()&(1u<<i))!=0;
            bool disabled=!host && !(v.available&(1u<<i));
            if(disabled && v.names[i].empty())continue;
            Ink bg=hot==personBase+i?honey:checked?pale:light;
            box(r,bg,checked?fern:edge);
            box({r.x+8,r.y+7,14,14},checked?fern:disabled?edge:light,checked?fern:edge,3);
            if(checked) {
                Gdiplus::Pen tick(Color(light),1.7f);
                g.DrawLine(&tick,r.x+11,r.y+14,r.x+14,r.y+17);
                g.DrawLine(&tick,r.x+14,r.y+17,r.x+19,r.y+11);
            }
            auto label=std::to_wstring(i+1)+L"  "+(v.names[i].empty()?L"园丁":v.names[i]);
            if(host)label+=L" · 我";
            if(disabled)label+=L" · 忙";
            text({r.x+27,r.y,131,r.h},label,disabled?muted:pine,true,-1);
        }
        button(confirm,confirmButton,n>1?L"一起开动":hasOthers?L"勾选同伴后一起开动":L"等待其他园丁空闲",true,n<2);
    }
public:
    TrayPainter(Gdiplus::Graphics& graphics,const TrayView& view,int highlight)
        :g(graphics),v(view),hot(highlight){}
    void draw(bool dragging=false,bool overPet=false){
        g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
        g.SetTextRenderingHint(Gdiplus::TextRenderingHintAntiAliasGridFit);
        title();
        switch(v.page){
            case Page::Menu:foods(dragging,overPet);break;
            case Page::Recipe:recipe();break;
            case Page::Saved:saved();break;
            case Page::Guests:guests();break;
        }
    }
};
}
