// Included inside garden::feeding. The nine-pixel motifs also fit the fork.
namespace cakeArt {
enum Flavor { Strawberry, Mango, Peach, Blueberry, Durian };
struct Fruit {
    unsigned ink,shadow,body,light,shine;
    char rows[9][10];
};
inline constexpr Fruit fruits[]{
    // Leaf crown, stippled shoulders and a pointed strawberry.
    {0x9b203d,0xd71a36,0xff3445,0xff7880,0xffed92,{
        "....L....",
        ".gL.g.Lg.",
        "..LgggL..",
        ".144g332.",
        "14W333432",
        "143533332",
        ".2333521.",
        "..25221..",
        "...121..."}},
    // Flat cuts on three planes, including at the five-pixel picker size.
    {0xb95109,0xeb7705,0xffaa07,0xffd83e,0xffef81,{
        "..1555551",
        ".45WWW542",
        "45WW55532",
        "155555412",
        "144444212",
        "143333212",
        "143333211",
        "13333321.",
        "1222221.."}},
    // Crescent of yellow peach with a rosy curved skin.
    {0xb93538,0xef5140,0xff8327,0xffbd4e,0xffed92,{
        ".........",
        ".......1.",
        "......143",
        ".....1W43",
        "...15W543",
        ".15554432",
        "14WW44321",
        "13333221.",
        ".122211.."}},
    // Bloom, star-shaped calyx and blue-violet reflected light.
    {0x322457,0x473694,0x5457cc,0x849aff,0xc3e9ff,{
        ".........",
        "...111...",
        ".1441411.",
        ".4W11143.",
        "14W414332",
        "144333321",
        ".2333221.",
        ".1222211.",
        "...111..."}},
    // A forkful of durian mille crêpes. The purée is inside the cream.
    {0xc47925,0xe8a536,0xffd454,0xffed9b,0xfff9d6,{
        ".........",
        "...233321",
        ".35444332",
        "233333321",
        "5WW555542",
        "222222221",
        "5W5555542",
        "433333331",
        "12222221."}}
};
static_assert(std::size(fruits)==std::size(ingredients[0]));
inline void fruit(Sprite& dst,int type,int x,int y,int size,bool flip=false){
    const auto& f=fruits[type];
    const unsigned tone[]{f.ink,f.shadow,f.body,f.light,f.shine};
    for(int v=0;v<size;++v)for(int u=0;u<size;++u){
        const int col=(2*u+1)*9/(size*2),row=(2*v+1)*9/(size*2);
        const char p=f.rows[row][flip?8-col:col];
        if(p=='.')continue;
        const unsigned c=p=='L'?0x9ade47:p=='g'?0x248148:p=='W'?0xfffdf1:tone[p-'1'];
        dst.put(x+u-size/2,y+v-size+1,c);
    }
}
inline unsigned shade(unsigned c,unsigned k){
    return ((((c&0xff00ff)*k)>>8)&0xff00ff)|((((c&0xff00)*k)>>8)&0xff00);
}
inline void leaf(Sprite& dst,int x,int y,int side){
    dst.put(x,y,0x217950);
    dst.put(x+side,y,0x3f9950);
    dst.put(x+side,y-1,0x95d848);
    dst.put(x+2*side,y-1,0x49ac44);
    dst.put(x+2*side,y-2,0xbce967);
}
inline void daisy(Sprite& dst,int cx,int cy){
    leaf(dst,cx-2,cy,-1);leaf(dst,cx+2,cy,1);
    for(int y=-3;y<=3;++y)for(int x=-3;x<=3;++x){
        const int k=x*x+y*y;
        if(k<=10 && (std::abs(x)<=1 || std::abs(y)<=1))
            dst.put(cx+x,cy+y,k<=1?0xffab22:y==3?0xefad80:0xfffef3);
    }
}
inline unsigned crepeLayer(int h,int col,unsigned filling,unsigned crunch){
    const auto& f=fruits[Durian];
    if(h==5)return filling;
    if(h==9 && col%5<2)return crunch;
    if(h%3==1)return (h==13 || (col+h)%7<2)?f.ink:f.shadow;
    return h%3==2?0xfffef0:(col+2*h)%9<3?f.shine:f.light;
}
inline unsigned crepeTop(int x,int y,int r){
    const auto& f=fruits[Durian];
    // A thin, gently browned rim and a few pinpricks on the top crêpe.
    const int mark=(x*x*7+y*y*13+3*x*y)%53;
    if(r>6050 || mark==1 || mark==27)return f.shadow;
    if(r>4740 && (x<0 || y<0))return f.light;
    return mark==2 || mark==35?f.light:f.body;
}
}

inline void Sprite::cake(Appearance a){
    constexpr unsigned jelly[]{0xffe0a1,0x94c85c,0xff899d,0x72cdf1,0xf2ead4};
    constexpr unsigned crumbs[]{0x783a27,0x38243d,0x5c9439,0xe9507e,0xc76425};
    const int type=ingredient(a.recipe,0);
    const auto& f=cakeArt::fruits[type];
    const bool crepe=type==cakeArt::Durian;
    const auto filling=jelly[ingredient(a.recipe,1)],crunch=crumbs[ingredient(a.recipe,2)];
    if(a.piece==Piece::Fruit || (crepe && a.piece==Piece::Bite)){
        cakeArt::fruit(*this,type,16,23,17);
        return;
    }
    if(a.piece==Piece::Bite){
        for(int y=13;y<24;++y)for(int x=8;x<24;++x){
            unsigned c=y<15?0xfffcee:y==15?crunch:y==16||y==20?0xffb457:
                       y<19?filling:y==22?f.body:0xffefd0;
            put(x,y,x>=20?cakeArt::shade(c,197):c);
        }
        cakeArt::fruit(*this,type,15,14,10);
        return;
    }
    const bool slice=a.piece==Piece::Portion;
    const int depth=crepe?13:10,top=21-depth;
    constexpr float turn=6.283185307f;
    if(!slice)plate(top+depth);
    if(a.used>=a.total)return;
    // Reserve one piece of fruit or one layered bite for the last forkful.
    if(a.used && a.used==a.total-1){
        for(int x=13;x<=21;++x)put(x,21,0xd3b091);
        cakeArt::fruit(*this,type,17,20,8);
        return;
    }
    const float sector=turn/a.people,remaining=float(a.total-a.used)/a.total;

    // Slice the top and its garnish in the same coordinates. Each piece of
    // fruit belongs to the slice under its base and travels with that slice.
    auto visible=[&](int x,int y){
        if(!slice && !a.used)return true;
        if(!x && !y)return !slice || !a.sector;
        float angle=std::atan2(x/14.f,-y/6.f);
        if(!slice)return (angle<0?angle+turn:angle)<=turn*remaining;
        float phase=angle/sector+.5f;
        if(phase<0)phase+=a.people;
        const int index=int(phase);
        return index%a.people==a.sector && (!a.used || std::abs(phase-index-.5f)<=.5f*remaining);
    };
    for(int y=-6;y<=6;++y)for(int x=-14;x<=14;++x){
        const int r=x*x*36+y*y*196;
        // Flatten the last raster row so the exposed crêpe rim has no spike.
        if(r>7056 && !(crepe && std::abs(y)==6 && std::abs(x)<=4))continue;
        if(!visible(x,y))continue;
        const int col=16+x,row=top+y;
        const unsigned light=x>11?166:x>7?205:x<-10?224:256;
        for(int h=depth;h>0;--h){
            if(crepe){
                put(col,row+h,cakeArt::shade(cakeArt::crepeLayer(h,col,filling,crunch),light));
                continue;
            }
            // Fresh fruit windows, mousse band and scalloped cream.
            const int u=(col+2)%7;
            unsigned c=0xfff1d9;
            if(h==10)c=0xec9540;
            if(h==9 || h==5)c=0xffcf68;
            if(h==7 || h==8)c=(u>=1 && u<=5)?(u==5?f.shadow:u==2?f.light:f.body):0xfff5df;
            if(h==6 && u>=2 && u<=4)c=f.light;
            if(h==4 || (h==5 && u>0))c=filling;
            if(h==3)c=crunch;
            if(h==1 || h==2)c=h==1?0xfffef1:0xffe3bf;
            if((u==0 || u==1) && h<=3)c=0xfffcf1;
            if(type==cakeArt::Mango){
                if(h==1)c=f.body;
                if(h>=6 && h<=8)c=col%5<3?(h==6?f.light:f.body):0xfffcf1;
            }
            put(col,row+h,cakeArt::shade(c,light));
        }
        put(col,row,crepe?cakeArt::crepeTop(x,y,r):r>6000?0xfff4cf:r>4900?0xffd798:0xfff9e7);
    }
    if(!slice && a.people>1 && !a.used)for(int i=0;i<a.people;++i){
        const float theta=sector*(i+.5f);
        for(int step=0;step<=14;++step)
            put(16+int(std::round(step*std::sin(theta))),
                top-int(std::round(6*step*std::cos(theta)/14)),0xb57856);
    }
    if(crepe){
        if(a.people==1 && visible(-7,-1))cakeArt::daisy(*this,9,top-1);
        return;
    }
    auto garnish=[&](int x,int y,int width,bool flip=false){
        if(!visible(x,y) || (a.piece==Piece::Open && !x && y<0))return;
        int u=16+x,v=top+y;
        for(int i=-width/2+1;i<width/2;++i)put(u+i,v,0xe0a077);
        cakeArt::fruit(*this,type,u,v,width,flip);
    };
    if(type==cakeArt::Mango){
        // Small, staggered dice. Three rows also give every eighth a cube.
        for(int x:{-6,0,6})garnish(x,-4,6);
        for(int x:{-10,-3,4,10})garnish(x,0,x==-3?7:6);
        for(int x:{-8,-2,4,9})garnish(x,4-std::abs(x)/7,6);
        if(a.people==1 && visible(-10,-2))cakeArt::daisy(*this,6,top-2);
        return;
    }
    if(a.people>1){
        // Even a narrow eighth has its own fruit. Draw the back row first.
        for(int row=-4;row<=4;++row)for(int i=0;i<a.people;++i){
            const float theta=sector*i;
            if(row!=int(std::round(-4*std::cos(theta))))continue;
            const int x=int(std::round(10*std::sin(theta)));
            garnish(x,row,a.people>5?6:8,x<0);
            if(a.people<=3){
                const int dx=int(std::round(6*std::cos(theta)));
                garnish(x/2+dx,row/2+int(std::round(2*std::sin(theta))),6,true);
            }
        }
        return;
    }
    if(type==cakeArt::Peach){
        for(int x:{-8,-4,0,4,8})garnish(x,-3+std::abs(x)/4,9);
        garnish(-7,4,9,true);garnish(7,4,9);
    }else if(type==cakeArt::Blueberry){
        for(int x:{-7,0,7})garnish(x,-3,8);
        for(int x:{-10,-4,4,10})garnish(x,1,7);
        garnish(-6,4,7);garnish(6,4,7,true);
    }else{
        garnish(-9,-1,7,true);garnish(0,-3,9);garnish(9,-1,7);
        garnish(-7,4,9,true);garnish(7,4,9);
    }
    if(visible(0,2))cakeArt::daisy(*this,16,12);
}
