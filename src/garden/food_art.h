#pragma once
#include "feeding.h"
#include <array>

namespace garden::feeding {
enum class Piece { Whole, Portion, Bite, Fruit, Open, Water };
struct Appearance {
    Food food;
    int recipe=0,people=1,used=0,total=1;
    Piece piece=Piece::Whole;
    bool highlight=false;
    bool matches(const Appearance& b) const {
        return food==b.food && recipe==b.recipe && people==b.people && used==b.used &&
               total==b.total && piece==b.piece && highlight==b.highlight;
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
    // Each pie is projected from above the plate. Build only the columns
    // that are still present, so the exposed sides show all three layers.
    void pie(Appearance a) {
        constexpr float turn=6.283185307f;
        constexpr unsigned fruit[]{0xf34758,0xffba1e,0xff8650,0x6855aa,0xe4db5d};
        constexpr unsigned jelly[]{0xffefd6,0xbada70,0xf59ab6,0x9adcff,0xe7fff8};
        constexpr unsigned crumbs[]{0x834621,0x47293a,0x83a432,0xf08093,0xc07022};
        const bool cake=a.food==Food::Cake,wedge=a.piece==Piece::Portion||a.piece==Piece::Bite;
        const unsigned f=fruit[ingredient(a.recipe,0)],j=jelly[ingredient(a.recipe,1)],c=crumbs[ingredient(a.recipe,2)];
        if(a.piece==Piece::Fruit){
            for(int y=-6;y<=6;++y)for(int x=-6;x<=6;++x)if(x*x+y*y<35)
                put(x+16,y+16,x==-3&&y<0?0xfffef4:f);
            return;
        }
        if(a.piece==Piece::Bite && cake){
            for(int y=7;y<=23;++y)for(int x=8;x<24;++x)
                put(x,y,y<10?f:y<13?0xfffccb:y<16?c:y<19?j:y<22?f:0xe58843);
            return;
        }
        const int top=cake?9:13,depth=cake?12:4,radius=cake?6:10;
        const float left=float(a.total-a.used)/a.total;
        if(a.piece!=Piece::Bite){
            for(int y=-9;y<=9;++y)for(int x=-15;x<=15;++x){
                const int edge=x*x*81+y*y*225;
                if(edge>18225)continue;
                put(16+x,top+depth+y,edge>14900?0x578aa7:edge>11000?0xc5f0f5:0xfdf6e7);
            }
        }
        if(a.used==a.total)return;
        // Compute all cuts from the same center, without accumulating a
        // rounded pixel offset from one wedge to the next.
        const float edge=turn/(wedge?a.people:1);
        const float extent=left*edge;
        for(int y=-radius;y<=radius;++y)for(int x=-14;x<=14;++x) {
            float rx=x/14.f,ry=float(y)/radius;
            const float r=rx*rx+ry*ry;
            if(r>1.001f)continue;
            float angle=std::atan2(rx,-ry)+(wedge?edge*.5f:0);
            if(angle<0)angle+=turn;
            if(angle>extent)continue;
            int col=16+x,row=top+y;
            if(wedge)row+=radius/2;
            for(int h=depth;h>0;--h){
                unsigned shade=0xbc5123;
                if(cake)shade=h==1||h==2?0xfff5dc:h==3?c:h==4||h==8||h==12?0xffb755:
                              h==9||h==10?f:h==6||h==7?j:0xffe4a0;
                // Side seams and tiny areas of cream between the fruit.
                if(cake && ((h==2 || h==3) && (col+4)%6<2))shade=0xffeed6;
                if(cake && h==10 && (col+2)%4==0)shade=0xfffae1;
                if(x>6 || x<-11){
                    const unsigned k=x>10?172:218;
                    shade=((((shade&0xff00ff)*k)>>8)&0xff00ff)|((((shade&0xff00)*k)>>8)&0xff00);
                }
                put(col,row+h,shade);
            }
            unsigned color;
            int seed=std::abs(x*47+y*19+x*y*5);
            if(cake){
                color=r>.80f?0xffca9a:0xfff4de;
                if(seed%8==0)color=c;
                if(r<.55f && seed%5==0)color=j;
                if(a.piece!=Piece::Open && ((r>.25f && r<.55f && std::cos(angle*7)>.35f) || r<.085f))
                    color=seed%3==0?0xfff3d2:f;
            } else {
                color=r>.86f?0xd7762e:r>.7f?0xffb642:0xffdf61;
                if(r<.66f){
                    if((x*x+(y-1)*(y-1)<7) || (r>.17f && r<.51f && std::cos(angle*6)>.36f))
                        color=seed%4==0?0xff7144:0xc62c30;
                    else if(seed%13<2)color=seed%2?0x4c8338:0x93b640;
                    else if(seed%11==0)color=0xfff5c4;
                }
            }
            put(col,row,color);
        }
        if(cake && !wedge && a.used*2<a.total && a.piece!=Piece::Open) {
            for(int y=-3;y<=3;++y)for(int x=-3;x<=3;++x)
                if(x*x+y*y<=10)put(16+x,6+y,x==-1&&y<0?0xffefd0:f);
            put(16,3,0x628d31);put(17,2,0x96bf2e);put(14,2,0x7fb438);
        }
        if(a.people>1 && !wedge && a.used==0)for(int i=0;i<a.people;++i) {
            float theta=turn*i/a.people;
            for(int step=0;step<=26;++step)
                put(16+int(std::round(13*std::sin(theta)*step/26)),
                    top-int(std::round(radius*std::cos(theta)*step/26)),cake?0x97624d:0x9d3b28);
        }
    }
    void build(Appearance a) {
        pixels.fill(0);
        const auto food=a.food;
        constexpr unsigned white=0xfffdf0,ink=0x653345;
        if(food==Food::Cake || food==Food::Pizza)pie(a);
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
                    c=x>21||y>24?0xbb2845:x+y>33?0xeb3048:0xff5960;
                    if((x+(y/5%2)*3)%6==0 && y%5<2)c=0xffdd90;
                    if(oval(8,13,1,2)||oval(10,11,1,1))c=white;
                }
                if((y>=4&&y<=8&&x==18-y/4)||(y>=5&&y<=10&&d<=8&&
                    y>=4+(8-d)/3&&y<=8+(8-d)/3)||(d<=2&&y>=6&&y+d<=13))
                    c=y<8?0xaedc47:0x3b9d4c;
                break;
            case Food::Cookie:
                if(oval(16,16,12,12) && !(y>=12&&y<15&&x<=5)) {
                    c=!oval(15,14,11,11)?0xb25d30:!oval(14,13,10,10)?0xea9535:0xffc761;
                    if(oval(12,8,2,2)||oval(9,17,2,2)||oval(18,14,2,2)||
                       oval(23,20,2,2)||oval(15,23,2,2)||oval(22,9,1,1))
                        c=y%3?0x713527:0x97452a;
                    else if((x*7+y*11)%29==0)c=0xffe9a4;
                    else if((x*5+y*3)%31==0)c=0xce7836;
                }
                break;
            case Food::IceCream: {
                if(y>=14 && y<30 && d<=(30-y)/2)
                    c=(x+y)%5==0||(x-y+32)%5==0?0xc56c35:0xffc35e;
                int rim=4+12*a.used/a.total;
                if(y>=rim && (oval(16,12,9,9)||oval(9,16,4,3)||oval(22,15,5,4)))
                    c=y<=rim+2?white:y>15?0xdf6498:(x*7+y*11)%13==0?0xf8485d:0xff99b6;
                break;
            }
            case Food::Chicken:
                if(a.piece!=Piece::Bite) {
                    if(y>=14&&y<=29&&d<=11-(y-14)/4)c=(x+y/4)%8<4?0xe43540:white;
                    if(y==14&&d<=12)c=0xd73a44;
                    if(oval(16,21,5,4))c=0xffc333;
                    if(oval(16,21,3,2))c=0xec5540;
                }
                for(int k=0;k<(a.piece==Piece::Bite?1:5);++k) {
                    if(a.piece!=Piece::Bite && k*a.total>=(a.total-a.used)*5)break;
                    int xx=a.piece==Piece::Bite?16:6+(k*9)%18+(k%3==2?9:0), yy=a.piece==Piece::Bite?17:11+(k*11)%5;
                    if(oval(xx+2,yy-5,2,5)||oval(xx+4,yy-9,2,1))c=white;
                    if(oval(xx,yy,5,5)||oval(xx+1,yy-2,4,6))
                        c=(x*11+y*7)%7<2?0xffcf61:x>xx+2||y>yy+2?0x943315:0xe17924;
                }
                break;
            case Food::Milk:
                if(y>=5&&y<=27&&d<=9-(y-5)/9) {
                    c=d>=6?0x77b7e0:0xc7edff;
                    if(y>=9+17*a.used/a.total&&y<=25)c=a.piece==Piece::Water?0x6fe1ed:x>20?0xe7dbbd:white;
                    if(x==10&&y>9&&y<19)c=white;
                    if(y==6||y==26)c=0x4b92bd;
                    if(oval(14,16,2,2)||oval(18,16,2,2)||(y>=16&&y+d<21))c=0xff7891;
                }
                break;
            case Food::Candy:
                if(a.piece!=Piece::Open && d>=6&&d<=14&&std::abs(y-16)<=d/2-1)c=y<14?0xffdbf7:y>18?0x9759cd:0xe992ed;
                if(oval(16,16,9,9)) {
                    c=(x+y)%8<4?0xb46bed:0xffd1f7;
                    if(!oval(15,15,8,8))c=0x8544c3;
                    if(oval(12,12,2,1)||oval(14,10,1,1))c=white;
                }
                break;
            default:break;
            }
            if(a.used>0 && (food==Food::Strawberry||food==Food::Cookie) &&
               (y<=21*a.used/a.total||oval(18,4,6,7)||oval(24,8,6,5)))c=0;
            if(c)put(x,y,c);
        }
        const Sprite core=*this;
        for(int y=0;y<n;++y)for(int x=0;x<n;++x) {
            if(!at(x,y)&&(core.at(x-1,y)||core.at(x+1,y)||core.at(x,y-1)||core.at(x,y+1)))
                put(x,y,a.highlight?0xffdf74:food==Food::Milk?0x35577c:ink);
        }
    }
};
// The small static picker atlas is shared. Keep just the last few dynamic
// combinations in the window thread so a meal never locks the painter.
inline const Sprite& sprite(Appearance a) {
    struct Entry { Appearance key{Food::Count}; Sprite art; };
    static thread_local Entry recent[4];
    static thread_local int cursor=0;
    for(auto& e:recent)if(a.matches(e.key))return e.art;
    auto& e=recent[cursor];
    cursor=(cursor+1)%4;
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
