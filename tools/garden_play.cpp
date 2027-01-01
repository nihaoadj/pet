// Replay real controller input and renderer poses in six fixed squares.
#include "../src/garden/painter.h"
#include "../src/garden/play_window.h"
#include <io.h>
#include <fcntl.h>
#include <cstdio>
#include <vector>

using namespace garden;
namespace {
constexpr int width=960,height=504,n=168;
constexpr CLSID png={0x557cf406,0x1a04,0x11d3,{0x9a,0x73,0,0,0xf8,0x1e,0xf3,0x2e}};
struct Tile {
    play::Round r;
    play::Stage stage;
    play::Point base;
    Painter painter{L"resources/garden/emma.png"};
    void init(play::Mode m,int skin,play::Point at){
        painter.pixelStyle(true);painter.costume(costumeFrom(skin));
        base=at;r.start(m,57,{-.38f,1.38f,-.09f});
    }
    void draw(Gdiplus::Graphics& g,float t){
        Frame f;f.pose.age=f.pose.time=t;f.playPose=r.pose;
        auto save=g.Save();
        auto pos=base+r.offset*n;
        g.TranslateTransform(pos.x,pos.y);g.ScaleTransform(n/float(canvas),n/float(canvas));
        painter.draw(g,f);
        g.Restore(save);r.presented(painter.palms());
    }
    void props(Gdiplus::Graphics& g){
        play::Sprites sprites;sprites.sample(r,stage);
        sprites.draw(g,base*(-1),n);
    }
};
bool milestones(){
    using namespace Gdiplus;
    Bitmap page(width,246,PixelFormat32bppPARGB);
    {
        Graphics g(&page);
        g.SetTextRenderingHint(TextRenderingHintAntiAliasGridFit);
        Font font(L"Microsoft YaHei UI",16,FontStyleBold,UnitPixel);
        StringFormat centered;centered.SetAlignment(StringAlignmentCenter);
        const wchar_t* names[]{L"第 7 天  ·  手写信",L"第 30 天  ·  花环",L"第 100 天  ·  纪念画",L"第 365 天  ·  回忆册"};
        const int skins[]{0,2,5,1};
        for(int i=0;i<4;++i){
            const int x=width/4*i;
            SolidBrush bg(Color(i%2?0xff224b47:0xfffcf5df)),ink(Color(i%2?0xffffefca:0xff245147));
            g.FillRectangle(&bg,x,0,width/4,246);
            g.DrawString(names[i],-1,&font,PointF(x+120.f,202.f),&centered,&ink);
            Tile tile;
            tile.init(play::Mode::Gift,skins[i],{x+36.f,16.f});
            tile.stage.level=i+1;
            tile.stage.sample(tile.r,2.5f,-1);
            tile.draw(g,2.5f);
        }
    }
    return page.Save(L"build/gardener-milestones.png",&png)==Ok;
}
bool render(bool movie){
    using namespace Gdiplus;
    using namespace garden::play;
    std::vector<unsigned> buf(width*height);
    Bitmap art(width,height,width*4,PixelFormat32bppPARGB,reinterpret_cast<BYTE*>(buf.data()));
    Bitmap paper(width,height,PixelFormat32bppPARGB);
    {
        Graphics g(&paper);
        g.SetTextRenderingHint(TextRenderingHintAntiAliasGridFit);
        Font title(L"Microsoft YaHei UI",17,FontStyleBold,UnitPixel);
        Font caption(L"Microsoft YaHei UI",13,FontStyleRegular,UnitPixel);
        StringFormat centered;centered.SetAlignment(StringAlignmentCenter);
        const wchar_t* names[]{L"抛球与接球",L"猜猜在哪只手",L"一起接花瓣",L"你当模特我来画",L"借我一朵花",L"一起追蝶"};
        const wchar_t* help[]{L"拖球松手，圈变绿时点击",L"等她伸出双拳，点一只手",L"按住篮柄，左右移动",L"把你的样子画下来",L"接稳了，再松手",L"嘘，它落下来了"};
        for(int i=0;i<6;++i){
            int x=i%3*320,y=i/3*252;
            SolidBrush bg(Color(i%2?0xff224b47:0xfffcf5df)),ink(Color(i%2?0xffffefca:0xff245147));
            SolidBrush note(Color(i%2?0xffc2e2ce:0xff577669));
            g.FillRectangle(&bg,x,y,320,252);
            g.DrawString(names[i],-1,&title,PointF(x+160.f,y+12.f),&centered,&ink);
            g.DrawString(help[i],-1,&caption,PointF(x+160.f,y+220.f),&centered,&note);
        }
    }
    Tile cells[9];
    int skins[]{0,1,2,5,3,0,1,4,7};
    for(int i=0;i<3;++i){
        float x=160.f+320*i;
        cells[i].init(Mode(i+1),skins[i],{x-84,44});
        Actor a{{x-68,378},n,skins[3+i]},b{{x+68,378},n,skins[6+i]};
        for(int k:{0,1}){
            auto& cell=cells[3+i+3*k];
            cell.init(Mode(4+i),k?b.costume:a.costume,(k?b:a).center-play::Point{84,84});
            cell.stage.setup(a,b,k!=0,{x-160,252},{x+160,504});
        }
    }
    if(movie)_setmode(_fileno(stdout),_O_BINARY);
    for(int k=0;k<480;++k){
        float t=k/60.f;
        {
            Graphics g(&art);g.DrawImage(&paper,0,0,width,height);
            for(int i=0;i<3;++i){
                auto& c=cells[i];auto& r=c.r;
                if(i==0){
                    if(k==63 || k==372)r.press(r.palms.hand[0],t);
                    if(r.captured()){
                        float u=float(k-(k<300?63:372))*.01f;
                        r.move({.34f+u,.45f-u},t);
                        if(u>=.11f)r.release({.34f+u,.45f-u},t);
                    }
                }else if(i==1 && (movie?(k==146 || k==364):k==275)){
                    auto p=r.palms.hand[r.answer];r.press(p,t);r.release(p,t);
                }else if(i==2){
                    if(k==56)r.press(r.rim(),t);
                    r.move({.5f+.32f*std::sin(2*t),.50f},t);
                }
                if(i==0 && r.catchable() && r.age>=play::throwTime)r.catchAt(r.ring);
                r.tick(1.f/60);c.draw(g,t);c.props(g);
                auto& left=cells[3+i];auto& right=cells[6+i];
                for(auto* tile:{&left,&right}){
                    tile->stage.sample(tile->r,t,t<3.5f?-1.f:t-3.5f);tile->draw(g,t);
                }
                if(left.r.mode==Mode::Flower && t<3.5f){
                    left.stage.token=left.r.palms.hand[1];
                    left.stage.grip[0]=left.base+left.stage.token*n;
                    left.stage.grip[1]=right.base+right.r.palms.hand[0]*n;
                }
                left.props(g);
            }
        }
        if(!movie && k==338){
            return art.Save(L"build/gardener-play.png",&png)==Ok;
        }
        if(movie && fwrite(buf.data(),4,buf.size(),stdout)!=buf.size())return false;
    }
    return true;
}
}
int main(int argc,char**){
    Gdiplus::GdiplusStartupInput init;ULONG_PTR token{};
    if(Gdiplus::GdiplusStartup(&token,&init,nullptr)!=Gdiplus::Ok)return 1;
    bool ok=(argc>1 || milestones()) && render(argc>1);
    Gdiplus::GdiplusShutdown(token);
    return ok?0:1;
}
