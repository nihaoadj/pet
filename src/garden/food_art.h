#pragma once
#include "feeding.h"
#include <array>

namespace garden::feeding {
enum class Piece { Whole, Portion, Bite, Fruit, Open, Water, Platter };
struct Appearance {
    Food food;
    int recipe=0,people=1,used=0,total=1;
    Piece piece=Piece::Whole;
    bool highlight=false;
    int sector=0;
    bool matches(const Appearance& b) const {
        return food==b.food && recipe==b.recipe && people==b.people && used==b.used &&
               total==b.total && piece==b.piece && highlight==b.highlight && sector==b.sector;
    }
};
struct Sprite {
    static constexpr int n=32;
    std::array<unsigned,n*n> pixels{};
    unsigned at(int x,int y) const {
        return unsigned(x)<n && unsigned(y)<n?pixels[y*n+x]:0;
    }
    void put(int x,int y,unsigned rgb) {
        if(unsigned(x)<n && unsigned(y)<n)pixels[y*n+x]=0xff000000|rgb;
    }
    void plate(int center) {
        for(int y=-9;y<=9;++y)for(int x=-15;x<=15;++x){
            const int edge=x*x*81+y*y*225;
            if(edge>18225)continue;
            put(16+x,center+y,edge>14900?0x578aa7:edge>11000?0xc5f0f5:0xfdf6e7);
        }
    }
    void cake(Appearance a);
    void pizza(Appearance a) {
        constexpr float turn=6.283185307f;
        constexpr int top=13,depth=4,radius=10;
        const float left=float(a.total-a.used)/a.total;
        const bool loose=a.piece==Piece::Portion,wedge=loose||a.piece==Piece::Bite;
        if(!wedge)plate(top+depth);
        if(a.used==a.total)return;
        // Compute all cuts from the same center, without accumulating a
        // rounded pixel offset from one wedge to the next.
        const float slice=turn/a.people;
        const float edge=wedge?slice:turn;
        const float extent=left*edge;
        for(int y=-radius;y<=radius;++y)for(int x=-14;x<=14;++x) {
            float rx=x/14.f,ry=float(y)/radius;
            const float r=rx*rx+ry*ry;
            if(r>1.001f)continue;
            float angle=std::atan2(rx,-ry);
            if(loose || a.piece==Piece::Platter){
                // Half-open cuts assign each texel to exactly one piece.
                // Keep the crust towards the fingers when the pizza lifts.
                float theta=std::atan2(rx,ry)+.5f*slice;
                if(theta<0)theta+=turn;
                const int sector=r==0?0:int(theta/slice)%a.people;
                if(a.piece==Piece::Platter){
                    if(sector<a.used)continue;
                }else{
                    if(sector!=a.sector)continue;
                    if(a.used && ry<.85f*(1-left))continue;
                }
            }
            if(a.piece==Piece::Bite)angle+=edge*.5f;
            if(angle<0)angle+=turn;
            if(!loose && a.piece!=Piece::Platter && angle>extent)continue;
            int col=16+x,row=top+y;
            if(a.piece==Piece::Bite)row+=radius/2;
            for(int h=depth;h>0;--h){
                unsigned shade=0xbc5123;
                if(x>6 || x<-11){
                    const unsigned k=x>10?172:218;
                    shade=((((shade&0xff00ff)*k)>>8)&0xff00ff)|((((shade&0xff00)*k)>>8)&0xff00);
                }
                put(col,row+h,shade);
            }
            int seed=std::abs(x*47+y*19+x*y*5);
            unsigned color=r>.86f?0xd7762e:r>.7f?0xffb642:0xffdf61;
            if(r<.66f){
                if((x*x+(y-1)*(y-1)<7) || (r>.17f && r<.51f && std::cos(angle*6)>.36f))
                    color=seed%4==0?0xff7144:0xc62c30;
                else if(seed%13<2)color=seed%2?0x4c8338:0x93b640;
                else if(seed%11==0)color=0xfff5c4;
            }
            put(col,row,color);
        }
        if(a.people>1 && !wedge && a.used==0)for(int i=0;i<a.people;++i) {
            float theta=slice*(i+.5f)+turn*.5f;
            for(int step=0;step<=26;++step)
                put(16+int(std::round(13*std::sin(theta)*step/26)),
                    top-int(std::round(radius*std::cos(theta)*step/26)),0x9d3b28);
        }
    }
    // The handle and the waffle stay in place as the edible edge moves.
    // Keep large, connected patches of light and dark at the 168px size.
    void drumstick(Appearance a) {
        for(int y=1;y<31;++y)for(int x=1;x<31;++x){
            auto dot=[&](int u,int v,int r){return (x-u)*(x-u)+(y-v)*(y-v)<=r*r;};
            const int dx=x-y,along=x+y;
            if((along>=36 && along<=52 && std::abs(dx)<=3) || dot(27,24,3) || dot(24,27,3))
                put(x,y,dx<-1 || y>=29?0xc88762:dx<1?0xffdfa3:0xfff9e4);
            if(a.used>=a.total)continue;
            // Asymmetric knuckles of crust, flaring at the meaty end.
            if(!(dot(11,11,9)||dot(15,14,7)||dot(17,17,5)||dot(19,19,4)||
                 dot(6,7,4)||dot(13,5,4)||dot(18,8,3)||dot(5,13,4)||dot(9,18,3)))continue;
            const int edge=10+26*a.used/a.total+(std::abs(dx+9)%9<5?2:0);
            if(a.used && along<edge)continue;
            unsigned c=!dot(11,10,10)&&!dot(17,15,6)?0xa23f21:
                       dx<-4 || along>34?0xd8581e:along<19?0xffbd44:0xf68622;
            if(dot(6,9,2)||dot(11,6,2)||dot(15,10,2)||dot(10,14,2)||
               dot(18,16,2)||dot(14,18,1)||dot(4,13,1)){
                c=(x+2*y)%5<2?0xffda64:0xffb531;
            }
            if((y==5 && x>=9 && x<=13)||(x==5 && y>=7 && y<=10)||
                (y==9 && x>=14 && x<=16)||dot(10,12,1)||dot(18,14,1))c=0xffef9c;
            if((y==12 && x>=14 && x<=16)||dot(7,15,1)||dot(13,8,1)||
               (x==14 && y>=18 && y<=20)||dot(20,18,1))c=0xbc4519;
            if(a.used && along<=edge+2)c=along<=edge+1?0xffedb6:0xffb054;
            put(x,y,c);
        }
    }
    void sundae(Appearance a) {
        const int top=1+21*a.used/a.total;
        for(int y=1;y<31;++y)for(int x=1;x<31;++x){
            auto oval=[&](int u,int v,int w,int h){
                return (x-u)*(x-u)*h*h+(y-v)*(y-v)*w*w<=w*w*h*h;
            };
            const int d=std::abs(x-16);
            if(top>=16 && y<top+((x+1)%6<3?1:0))continue;
            if(y>=16 && d*2<=31-y){
                const bool lattice=(x+y)%6==0 || (x-y+30)%6==0;
                put(x,y,y==18?0xb45a2e:lattice?0xc56b32:x>17?0xe88a32:x<14?0xffdd83:0xffb944);
            }
            if(y>=16 && y<=18 && d<=8)put(x,y,y==16?0xffe49b:y==17?0xffb444:0xb95a29);
            if(top>=16){
                if(y==top+1 && d*2<=31-y)put(x,y,0xffe69b);
                continue;
            }
            // A scalloped vanilla layer remains beneath the berry scoop.
            if((oval(16,16,10,16-std::max(9,top)) && y<=16) ||
               oval(9,16,3,2)||oval(15,16,4,2)||oval(22,16,3,2)||
               oval(12,17,1,3)){
                put(x,y,y==18||x>=23?0xdb874d:y>=16?0xffd577:y<=12?0xfffcee:0xffedac);
            }
            const int eaten=std::max(0,top-4),v=y-eaten;
            if(top<=11 && y<16 && (oval(16,13,9,9-eaten) || oval(9,13,4,3)||
                        oval(22,13,4,3)) && (y<=13 || x<=11 || x>=20 || d<3)){
                unsigned c=x>=22 || y==15?0xce3c6b:x>17||v>12?0xfa6291:0xff98ae;
                if((v<=8 && x<=19) || oval(11,9+eaten,2,2))c=0xffcbd0;
                if((v==10 && x>=10 && x<=12)||(x==14 && v==7))c=0xfff5eb;
                if((v==9 && x>=17 && x<=18)||(x==9 && (v==12||v==13)))c=0x7b3e45;
                if((v==12 && x>=13 && x<=14)||(v==10 && x==21))c=0xffdf57;
                if((x==18 && v>=12 && v<=13)||(v==7 && x==12))c=0x2cafa9;
                put(x,y,c);
            }
            if(!a.used){
                if(oval(20,3,3,1) || oval(19,4,2,1))put(x,y,y==3?0x90c838:0x28865a);
                if(oval(15,4,3,3))put(x,y,x>16 || y>=6?0xac1640:0xf62948);
                if(x==14 && (y==3||y==4))put(x,y,0xfff5cf);
            }
        }
    }
    void build(Appearance a) {
        pixels.fill(0);
        const auto food=a.food;
        constexpr unsigned white=0xfffdf0,ink=0x653345;
        if(food==Food::Cake)cake(a);
        else if(food==Food::Pizza)pizza(a);
        else if(food==Food::Chicken)drumstick(a);
        else if(food==Food::IceCream)sundae(a);
        else for(int y=1;y<n-1;++y)for(int x=1;x<n-1;++x) {
            unsigned c=0;
            auto oval=[&](int u,int v,int aa,int b){
                return (x-u)*(x-u)*b*b+(y-v)*(y-v)*aa*aa<=aa*aa*b*b;
            };
            int d=std::abs(x-16);
            switch(food) {
            case Food::Strawberry:
                if((oval(11,14,7,7)||oval(21,14,7,7)||oval(16,17,10,11)) &&
                   y+std::max(0,d-2)*4/3<=28) {
                    c=x>22||y>24?0xaa203f:x+y>33?0xdf2242:oval(11,13,6,6)?0xff7071:0xff4050;
                    if(y>=11 && (x+(y/5%2)*3)%6==0 && y%5<2)c=y%5?0xffe6a0:0xc71c35;
                    if(oval(8,13,1,2)||oval(10,11,1,1))c=white;
                }
                if((y>=4&&y<=8&&x==18-y/4)||(y>=5&&y<=10&&d<=8&&
                    y>=4+(8-d)/3&&y<=8+(8-d)/3)||(d<=2&&y>=6&&y+d<=13))
                    c=y<7?0x96d945:y>=10?0x19754b:0x4eae43;
                break;
            case Food::Cookie:
                if(oval(16,16,12,12) && !(y>=12&&y<15&&x<=5)) {
                    c=!oval(15,14,11,11)?0xb25d30:!oval(14,13,10,10)?0xea9535:0xffc761;
                    if(oval(12,8,2,2)||oval(9,17,2,2)||oval(18,14,2,2)||
                       oval(23,20,2,2)||oval(15,23,2,2)||oval(22,9,1,1))
                        c=(y==7||y==13||y==16||y==19||y==22)?0xaa5134:0x682d2b;
                    else if((x*7+y*11)%29==0)c=0xffe9a4;
                    else if((x*5+y*3)%31==0)c=0xce7836;
                }
                break;
            case Food::Milk:
                if(y>=5&&y<=27&&d<=9-(y-5)/9) {
                    c=d>=6?0x77b7e0:0xc7edff;
                    if(y>=9+17*a.used/a.total&&y<=25)c=a.piece==Piece::Water?0x6fe1ed:x>20?0xe7dbbd:white;
                    if(x==10&&y>9&&y<19)c=white;
                    if(y==6||y==26)c=0x4b92bd;
                    if(oval(16,7,9,2))c=d==9?0x5c99c7:y==5?0xa2daed:0x5290c1;
                    if(oval(16,8,7,1))c=a.used?0x9cc9e0:a.piece==Piece::Water?0x73e1f7:white;
                    if(oval(14,16,2,2)||oval(18,16,2,2)||(y>=16&&y+d<21))c=0xff7891;
                }
                break;
            case Food::MilkTea: {
                // A clear tapered cup, brown sugar, pearls and a wide straw.
                const int level=12+16*a.used/a.total;
                if(y>=10 && y<=29 && d<=10-(y-10)/7){
                    c=d>=9-(y-10)/7?0xca8b80:y==29?0xffeddb:0xffeadd;
                    if(y>=level && y<=27){
                        c=y==level?0xffe4ad:x>=21?0xd28a60:y>22?0xd28a52:0xffbf82;
                        if(x==11 && y<=20)c=0xffda9b;
                    }
                    if(d<=1 && y<25)c=y<level?0xe67b87:0xc06053;
                    if((x==9 && y<=20)||(x==10 && y>20 && y<26))c=0xfff6df;
                    auto pearl=[&](int u,int v){
                        const int dx=x-u,dy=y-v;
                        if(dx*dx+dy*dy<=5)c=dx==-1&&dy==-1?0xb8706c:dy<0?0x693646:0x432039;
                    };
                    pearl(10,25);pearl(16,26);pearl(22,25);
                    if(level<23){pearl(13,20);pearl(19,20);}
                }
                if(y>=8 && y<=11 && d<=11)c=y==8?white:y==11?0xc04d68:0xff8c9b;
                if(oval(16,8,10,2))c=y==6?0xffbfc0:0xfff6e0;
                if(y<=8 && d<=1)c=x==15?0xff9e9a:0xb62552;
                if(y==1 && d<=1)c=0x682942;
                if(oval(10,16,1,2))c=white;
                if(y==10 && x>=8 && x<=13)c=0xffc7ac;
                break;
            }
            default:break;
            }
            if(a.used && food==Food::Strawberry && y>=28-18*a.used/a.total-((x+2)%7<4?2:0))c=0;
            if(a.used && food==Food::Cookie){
                const int rim=4+17*a.used/a.total;
                if(y<rim || oval(13,rim-1,5,4)||oval(21,rim-1,4,3))c=0;
            }
            if(c)put(x,y,c);
        }
        const Sprite core=*this;
        for(int y=0;y<n;++y)for(int x=0;x<n;++x) {
            if(!at(x,y)&&(core.at(x-1,y)||core.at(x+1,y)||core.at(x,y-1)||core.at(x,y+1)))
                put(x,y,a.highlight?0xffdf74:food==Food::Milk?0x35577c:ink);
        }
    }
};
#include "cake_art.inl"
// The small static picker atlas is shared. Keep just the last few dynamic
// combinations in the window thread so a meal never locks the painter.
inline const Sprite& sprite(Appearance a) {
    struct Entry { Appearance key{Food::Count}; Sprite art; };
    static thread_local Entry recent[10]; // plate, up to eight slices, utensil
    static thread_local int cursor=0;
    for(auto& e:recent)if(a.matches(e.key))return e.art;
    auto& e=recent[cursor];
    cursor=(cursor+1)%std::size(recent);
    e.key=a;e.art.build(a);
    return e.art;
}
inline const Sprite& sprite(Food food,bool bitten=false,int recipe=0,int people=1) {
    if(recipe==0 && people==1 && !bitten){
        static const auto atlas=[]{
            std::array<Sprite,std::size(treats)> icons;
            for(size_t i=0;i<icons.size();++i)icons[i].build({Food(i)});
            return icons;
        }();
        return atlas[int(food)];
    }
    return sprite({food,recipe,people,int(bitten),2});
}
}
