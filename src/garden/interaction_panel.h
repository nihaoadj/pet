#pragma once
#include "../layer.h"
#include "costume.h"
#include <shlwapi.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <functional>
#include <string>
#include <vector>

namespace garden::interaction {
constexpr int width=268,height=308;
enum Page:UINT { Main=3000,Daily,Personality,Special,Closet,Add,Study,Settings,Meal,Data,Updates,Playroom,Stage,Close,News,Changes,Restart,Chat };
constexpr int newsHeight=116,chatHeight=124;
constexpr int pageHeight(UINT page){return page==Chat?chatHeight:page==News?newsHeight:height;}
inline UINT parentPage(UINT page){
    if(page==Main || page==News)return Close;
    if(page==Changes)return Data;
    if(page==Restart)return Updates;
    return page==Data || page==Updates?Settings:Main;
}
constexpr int footerEdges[]{2,60,111,162,213,width-2};
enum class Kind { Key,Foot,Button,Tab,Back,Dismiss,Portrait,Switch,Minutes,Start };
constexpr int trackLeft=22,trackRight=246;
inline int minuteAt(float x){
    return std::clamp(1+int(std::lround((x-trackLeft)*179/(trackRight-trackLeft))),1,180);
}
struct Button {
    UINT id;
    std::wstring label;
    int x,y,w,h;
    Kind kind=Kind::Button;
    int art=-1;
    bool enabled=true,chosen=false,dot=false;
    bool contains(float a,float b)const{return a>=x && a<x+w && b>=y && b<y+h;}
};
struct Layout {
    UINT page=Main;
    int minutes=0;
    std::wstring heading,level,days,focusTime,version,summary;
    int xp=0,satiety=0,avatar=0;
    std::vector<Button> items;
    struct Label {int y;std::wstring text;};
    std::vector<Label> groups;
    int hit(float x,float y)const{
        for(int i=0;i<int(items.size());++i)if(items[i].enabled && items[i].contains(x,y))return i;
        return -1;
    }
};

// The costume icon groups already contain a 64px PNG. Decode only those shown.
class Faces {
    std::array<std::unique_ptr<Gdiplus::Bitmap>,characterCount> cache;
public:
    Gdiplus::Bitmap* get(int slot,int group){
        if(slot<0 || slot>=int(cache.size()))return nullptr;
        auto& image=cache[slot];
        if(image)return image.get();
        auto module=GetModuleHandleW(nullptr);
        auto icon=FindResourceW(module,MAKEINTRESOURCEW(group),RT_GROUP_ICON);
        if(!icon)return nullptr;
        auto dir=static_cast<BYTE*>(LockResource(LoadResource(module,icon)));
        int id=dir?LookupIconIdFromDirectoryEx(dir,TRUE,64,64,LR_DEFAULTCOLOR):0;
        auto file=FindResourceW(module,MAKEINTRESOURCEW(id),RT_ICON);
        if(!file)return nullptr;
        auto bytes=static_cast<BYTE*>(LockResource(LoadResource(module,file)));
        auto stream=bytes?SHCreateMemStream(bytes,SizeofResource(module,file)):nullptr;
        if(stream){
            {
                Gdiplus::Bitmap source(stream,FALSE);
                if(source.GetLastStatus()==Gdiplus::Ok)
                    image.reset(source.Clone(0,0,int(source.GetWidth()),int(source.GetHeight()),PixelFormat32bppPARGB));
            }
            stream->Release();
        }
        return image.get();
    }
};

class Art {
    using Hue=Gdiplus::ARGB;
    static constexpr Hue ink=0xff214e43,paper=0xfffff9ea,sage=0xffe4efd9,muted=0xff597365,
        light=0xfffffef5,line=0xffc8d4b6,leaf=0xff368463,rose=0xffdd736b,gold=0xffefad49;
    Gdiplus::Graphics& g;
    Gdiplus::Font title{L"Microsoft YaHei UI",16,1,Gdiplus::UnitPixel},
        body{L"Microsoft YaHei UI",14,1,Gdiplus::UnitPixel},
        caption{L"Microsoft YaHei UI",12,0,Gdiplus::UnitPixel};
    void box(int x,int y,int w,int h,Hue c){
        if(w<=0 || h<=0)return;
        Gdiplus::SolidBrush b(c);g.FillRectangle(&b,x,y,w,h);
    }
    void cut(int x,int y,int w,int h,int r,Hue c){
        box(x,y+r,w,h-2*r,c);
        for(int d=0;d<r;d+=2){
            int inset=r-d,band=std::min(2,r-d);
            box(x+inset,y+d,w-2*inset,band,c);
            box(x+inset,y+h-d-band,w-2*inset,band,c);
        }
    }
    void text(int x,int y,int w,int h,const std::wstring& s,Hue c,int size=0,int align=1){
        Gdiplus::SolidBrush brush(c);
        Gdiplus::StringFormat f;
        f.SetLineAlignment(Gdiplus::StringAlignmentCenter);
        f.SetAlignment(Gdiplus::StringAlignment(align));
        f.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap);
        f.SetTrimming(Gdiplus::StringTrimmingEllipsisCharacter);
        g.DrawString(s.c_str(),-1,size>0?&title:size<0?&caption:&body,
            Gdiplus::RectF(float(x),float(y),float(w),float(h)),&f,&brush);
    }
    void portraitLabel(int x,int y,int w,int h,const std::wstring& label,Hue fg){
        // Keep the caption height and the grid fixed. Only condense labels that exceed their tile.
        Gdiplus::RectF bounds;
        g.MeasureString(label.c_str(),-1,&caption,Gdiplus::PointF(0,0),&bounds);
        int span=std::max(w,int(std::ceil(bounds.Width))+2);
        auto saved=g.Save();
        g.TranslateTransform(float(x),float(y));
        g.ScaleTransform(float(w)/span,1.f);
        text(0,0,span,h,label,fg,-1);
        g.Restore(saved);
    }
    void sprite(int x,int y,int index,int unit,bool disabled=false){
        // Chat, berry, alarm clock, journal, flower, dress, heart, loaf, striped ball, theatre.
        static constexpr const char* rows[][12]={
            {"............","..########..",".#wwwwwwww#.","#wwwwwwwwww#","#wggwggwggw#","#wggwggwggw#","#wwwwwwwwww#",".#gggggggg#.","..##gg####..","...#g#......","...##.......","............"},
            {".....##.....","..##.#g#.##.","..#ggggggg#.","..##gggg##..",".#pp#gg#rr#.","#pwwr##rrrd#","#pwyrrryrrd#","#rrryrrryrd#",".#yrrryrrd#.","..#rryrrd#..","...#rrrd#...","....####...."},
            {".###....###.","#yyy####yyy#","#yy#wwww#yy#",".##ww#www##.",".#www#wwww#.","#wwww#wwwww#","#wwww#rrwww#",".#wwwwwwww#.",".#gwwwwwwg#.","..##gggg##..","..########..",".##......##."},
            {"..#########.",".#gggggggg#.",".#g#bbbbbb#.",".#g#bwwwbb#.",".#g#bwywbb#.",".#g#bwwwbb#.",".#g#bbbbbb#.",".#g#bbbbbb#.",".##########.",".#wwwww#yw#.","..######yr#.","........#..."},
            {"....###.....","...#pwp#....","..##ppp##...",".#ppyyypw#..",".#wpyyypw#..","..##ppp##...","...#pwp#.##.","....###.#g#.",".###.#ggg#..",".#ggg#g##...","..####g#....",".....##....."},
            {"..###..###..",".#pp####pp#.","#pwppeepwpp#","#pppppppppp#",".##ppwwpp##.","...#pppp#...","...#yyyy#...","..#ppeepp#..","..#peppep#..",".#ppeppepp#.","#ppeppppepp#",".##########."},
            {"............","..###..###..",".#ppp##ppp#.","#pwwprrrrrr#","#pwrrrrrrrr#","#prrrrrrrrd#",".#rrrrrrrd#.","..#rrrrrd#..","...#rrrd#...","....#rd#....",".....##.....","............"},
            {"............","............","....######..","..##ywywyw#.",".#ywywywyyy#","#ywywywyyyy#","#yyyyyyyyyo#","#yyyyyyyyoo#",".#ooooooo##.","..#######...","............","............"},
            {"....####....","..##wwbb##..",".#bwwwbbbb#.",".#bwbbbbyy#.","#gbbbbyyyyw#","#gbbyyyywwg#","#gyyyywwggg#","#yyywwggggg#",".#wwgggggg#.",".#ggggggbb#.","..##bbbb##..","....####...."},
            {"############","#ryryyyryyr#","############","#prr#..#rrp#","#rr#....#rr#","#rd#.yy.#dr#","#y#..yy..#y#","#rd#....#dr#","#rr#....#rr#","#prr#..#rrp#","############","#yyyyyyyyyy#"}
        };
        for(int j=0;j<12;++j)for(int i=0;i<12;++i){
            char v=rows[index][j][i];
            if(v=='.')continue;
            Hue color=v=='#'?ink:v=='w'?light:v=='g'?0xff80c6a0:v=='y'?0xffffcf65:
                v=='p'?0xffffafa9:v=='r'?0xfff06c64:v=='d'?0xffc24551:v=='e'?0xffe68190:
                v=='b'?0xff619cad:0xffd78343;
            box(x+i*unit,y+j*unit,unit,unit,disabled?(v=='#'?0xff899886:0xffd9dfcd):color);
        }
    }
    void gauge(int y,int value,bool heart){
        sprite(17,y+4,heart?6:7,1);
        text(33,y,35,19,heart?L"好感":L"饱腹",ink,-1,0);
        cut(70,y+6,116,8,2,heart?0xfff3e0d6:0xfff3e7c9);
        int fill=std::clamp(value,0,100)*116/100;
        if(fill)cut(70,y+6,fill,8,std::min(2,fill/2),heart?rose:gold);
        text(187,y,64,19,std::to_wstring(value)+L" / 100",muted,-1,2);
    }
public:
    explicit Art(Gdiplus::Graphics& graphics):g(graphics){}
    template<class Face>
    void draw(const Layout& page,Face face,int hot=-1,int pushed=-1,bool bloom=false){
        g.Clear(Gdiplus::Color(0u));
        g.SetTextRenderingHint(Gdiplus::TextRenderingHintAntiAliasGridFit);
        g.SetInterpolationMode(Gdiplus::InterpolationModeNearestNeighbor);
        g.SetPixelOffsetMode(Gdiplus::PixelOffsetModeHalf);
        auto portrait=[&](int i,int x,int y,int n){
            if(auto f=face(i))g.DrawImage(f,Gdiplus::Rect(x,y,n,n));
            else sprite(x+n/2-12,y+n/2-12,4,2);
        };
        int extent=pageHeight(page.page)-(page.page==News?8:0);
        cut(0,0,width,extent,8,ink);
        cut(2,2,width-4,extent-4,6,paper);
        if(page.page==Chat){
            cut(2,2,width-4,32,6,sage);box(2,22,width-4,12,sage);
            portrait(page.avatar,82,3,29);
            text(110,5,74,24,page.heading,ink);
            Gdiplus::Font voice(L"Microsoft YaHei UI",14,0,Gdiplus::UnitPixel);
            Gdiplus::StringFormat f;
            f.SetAlignment(Gdiplus::StringAlignmentCenter);
            f.SetLineAlignment(Gdiplus::StringAlignmentCenter);
            Gdiplus::SolidBrush brush(ink);
            g.DrawString(page.summary.c_str(),-1,&voice,Gdiplus::RectF(8.f,34.f,252.f,48.f),&f,&brush);
        }else if(page.page==News){
            for(int j=0;j<4;++j)box(width/2-8+j*2,extent+j*2,16-j*4,2,ink);
            cut(13,11,44,44,6,sage);
            portrait(page.avatar,13,11,44);
            sprite(47,44,4,1);
            text(64,10,124,23,page.heading,ink,0,0);
            if(!page.version.empty()){
                cut(187,12,67,19,4,sage);
                text(187,11,67,20,page.version,ink,-1);
            }
            text(64,34,194,22,page.summary,muted,-1,0);
        }else if(page.page==Main && page.avatar==leoIndex){
            cut(14,13,72,72,8,0xffefe4c8);
            portrait(page.avatar,14,13,72);
            text(100,21,126,26,page.heading,ink,1,0);
            text(100,49,145,22,page.summary,muted,0,0);
        }else if(page.page==Main){
            cut(14,13,54,54,8,0xffdcead0);
            portrait(page.avatar,14,13,54);
            text(77,8,155,23,page.heading,ink,1,0);
            cut(79,33,58,18,4,ink);
            text(79,32,58,19,L"Lv. "+page.level,light,-1);
            text(142,32,113,19,page.days,muted,-1,0);
            sprite(79,56,2,1);
            text(94,52,56,19,L"累计专注",muted,-1,0);
            text(149,52,106,19,page.focusTime,ink,-1,0);
            if(bloom)sprite(56,50,4,2);
            gauge(74,page.xp,true);gauge(96,page.satiety,false);
        }else{
            text(42,11,184,28,page.heading,ink,1);
            box(14,47,240,1,line);
        }
        if(page.page==Main){
            cut(2,263,264,43,6,sage);box(2,263,264,18,sage);box(2,263,264,1,line);
            for(size_t i=1;i+1<std::size(footerEdges);++i)box(footerEdges[i],278,1,14,0xffc1d5b8);
        }
        if(page.page==Updates || page.page==Changes || page.page==Restart){
            bool compact=page.page==Updates;
            cut(14,57,240,compact?84:115,6,sage);
            if(compact){
                sprite(24,69,4,1);
                text(41,61,207,26,page.version,ink,0,0);
            }else{
                cut(24,67,42,42,6,light);
                portrait(page.avatar,24,67,42);
                text(74,64,168,26,L"Gardener",ink,1,0);
                text(74,88,168,21,page.version,muted,-1,0);
            }
            for(auto& group:page.groups){
                bool note=group.y<(compact?141:172);
                if(note)box(26,group.y+10,4,4,leaf);
                text(note?34:14,group.y,note?216:240,22,group.text,note?ink:muted,-1,note?0:1);
            }
        }else for(auto& group:page.groups)text(15,group.y,238,22,group.text,muted,-1,0);
        for(int i=0;i<int(page.items.size());++i){
            const auto& b=page.items[i];
            bool focus=i==hot && b.enabled;
            int x=b.x,y=b.y,w=b.w,h=b.h;
            Hue fg=!b.enabled?0xff889588:b.chosen?light:ink;
            if(b.kind==Kind::Minutes){
                int cx=trackLeft+((page.minutes-1)*(trackRight-trackLeft)+89)/179;
                int cy=y+34;
                text(x,y,w,20,b.label,b.enabled?muted:fg,-1,0);
                text(x,y,w,20,std::to_wstring(page.minutes)+L" 分钟",fg,0,2);
                cut(trackLeft,cy-3,trackRight-trackLeft,6,2,line);
                box(trackLeft,cy-3,cx-trackLeft,6,b.enabled?leaf:line);
                cut(cx-8,cy-9,16,18,4,b.enabled?ink:muted);
                cut(cx-6,cy-7,12,14,2,focus?gold:light);
                box(cx-1,cy-4,2,8,leaf);
                text(x,y+44,40,17,L"1",muted,-1,0);
                text(x+w-40,y+44,40,17,L"180",muted,-1,2);
                continue;
            }
            if(b.kind==Kind::Dismiss || b.kind==Kind::Back || b.kind==Kind::Foot){
                if(focus)cut(x,y,w,h,4,i==pushed?0xffb7d7b5:0xffcce4c6);
                if(b.kind==Kind::Foot){
                    text(x,y,w,h,b.label,fg,-1);
                    if(b.dot)cut(x+w-13,y+5,7,7,2,rose);
                }
                else {
                    int cx=x+w/2,cy=y+h/2;
                    if(b.kind==Kind::Back){
                        for(int k=0;k<4;++k)for(int sign:{-1,1})box(cx-6+2*k,cy-1+sign*2*k,2,2,ink);
                        box(cx-5,cy-1,12,2,ink);
                    }else for(int k=0;k<5;++k)for(int sign:{-1,1})
                        box(cx-5+2*k,cy-1+sign*(2*k-4),2,2,muted);
                }
                continue;
            }
            bool on=b.chosen && b.kind!=Kind::Switch;
            cut(x,y,w,h,4,focus?ink:on?0xff285d4b:line);
            cut(x+1,y+1,w-2,h-3,4,on?(focus?ink:leaf):!b.enabled?0xfff0efdf:
                i==pushed?0xffc5e4bb:focus?0xffe3f2d6:light);
            if(i==pushed)++y;
            if(b.kind==Kind::Start){
                text(x,y,w,h-1,L"陪我专注 "+std::to_wstring(page.minutes)+L" 分钟",fg);
            }else if(b.kind==Kind::Key){
                sprite(x+15,y+(h-24)/2,b.art,2,!b.enabled);
                text(x+40,y,w-46,h-1,b.label,fg);
                if(b.dot)cut(x+w-12,y+5,7,7,2,rose);
            }else if(b.kind==Kind::Portrait){
                portrait(b.art,x+(w-48)/2,y+5,48);
                portraitLabel(x+3,y+53,w-6,h-55,b.label,fg);
            }else if(b.kind==Kind::Switch){
                if(w<100){
                    text(x,y+2,w,20,b.label,ink,-1);
                    y+=21;h=20;
                }else text(x+7,y,w-47,h-1,b.label,ink,-1,0);
                int sx=w<100?x+w/2-15:x+w-38;
                cut(sx,y+h/2-7,30,14,4,b.chosen?leaf:0xffbacaba);
                cut(sx+(b.chosen?18:2),y+h/2-5,10,10,2,light);
            }else text(x+1,y,w-2,h-1,b.label,fg,w<70?-1:0);
            if(b.dot && b.kind==Kind::Button)cut(x+w-10,y+3,7,7,2,rose);
        }
    }
};
}
