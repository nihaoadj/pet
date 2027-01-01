#include "../src/garden/painter.h"
#include <chrono>
#include <cstdio>
#include <cstring>
#include <vector>
#include <fcntl.h>
#include <io.h>

using namespace garden;
using namespace Gdiplus;
namespace {
const CLSID png={0x557cf406,0x1a04,0x11d3,{0x9a,0x73,0,0,0xf8,0x1e,0xf3,0x2e}};
void draw(Graphics& g,Painter& artist,Frame f,int x,int y,int size){
    auto state=g.Save();
    g.TranslateTransform(float(x-size/2),float(y));
    g.ScaleTransform(float(size)/canvas,float(size)/canvas);
    artist.draw(g,f);
    g.Restore(state);
}
bool previous(Painter& artist){
    Bitmap sheet(1000,400,PixelFormat32bppPARGB);
    {
        Graphics g(&sheet);
        g.Clear(Color(0xfff9f3df));
        int x=125;
        for(auto s:{Scene::Idle,Scene::Nod,Scene::Shy,Scene::Beckon}){
            Frame f;f.scene=s;f.pose.age=f.pose.time=.78;
            draw(g,artist,f,x,0,392);x+=250;
        }
    }
    return sheet.Save(L"build/touch-before.png",&png)==Ok;
}
#ifndef TOUCH_BASELINE
// The circles explain the pointer path in the preview only. Pose sampling,
// filtering and transitions are shared with the desktop windows.
struct Demonstration {
    touch::Gesture moves[3];
    void paint(Graphics& g,Painter& artist,int col,int frame,bool pointer=true,bool render=true){
        constexpr int n=402;
        const float t=frame/60.f;
        const int center=160+320*col;
        auto& m=moves[col];
        touch::Hit target=col?touch::Hit{touch::Hand,1,125,86}:touch::Hit{touch::Head,1,1,-307};
        const bool high=col==2;
        const int stop=high?22:185;
        const float d=std::max(0.f,t-.86f);
        float x=col==1?.119f*std::sin(3.42f*d):.117f*std::sin(4.2f*d);
        float y=col==1?.121f*(std::cos(3.42f*d)-1):-.018f*std::sin(8.4f*d);
        m.tick(t);
        if(frame==12)m.begin(target,t);
        if(high){
            if(frame==22)m.change(touch::Invite,target,t,.17f);
            float q=touch::ease((t-.65f)/.95f);
            if(frame==100)m.begin({touch::Hand,1,158,-162},t);
            if(frame==107){
                m.change(touch::Clap,m.hit,t,.09f);
            }
            x=.033f*q;y=-.252f*q;
        }else{
            if(frame==42)m.hold(target,t);
            if(m.continuous()){
                m.follow(x*canvas,y*canvas,1/60.f);
            }
            if(frame==stop)m.end(t);
        }
        if(!render)return;
        Frame f;f.pose.age=f.pose.time=t;f.reaction=m.sample(t);
        f.pose.gazeX=col?.13f:0;f.pose.gazeY=col?.05f:-.35f;
        g.SetClip(Rect(center-160,0,320,504));
        draw(g,artist,f,center,66,n);
        g.ResetClip();
        if(!pointer)return;
        float down=(frame>=12 && frame<stop) || (high && frame>=100 && frame<107)?1.f:0.f;
        const float alpha=1-touch::ease((t-(high?1.95f:3.1f))/.36f);
        const float px=center+n*((target.x-6)/canvas+x),py=66+n*((target.y+453)/canvas+y);
        const auto state=g.Save();
        g.SetSmoothingMode(SmoothingModeAntiAlias);
        float radius=down?12.f:9.f;
        Pen outline(Color(BYTE(225*alpha),34,75,71),4.f);
        Pen edge(Color(BYTE(255*alpha),255,246,217),2.f);
        SolidBrush centerPoint(Color(BYTE(252*alpha),253,132,82));
        g.DrawEllipse(&outline,px-radius,py-radius,2*radius,2*radius);
        g.DrawEllipse(&edge,px-radius,py-radius,2*radius,2*radius);
        if(down)g.FillEllipse(&centerPoint,px-3,py-3,6.f,6.f);
        g.Restore(state);
    }
};
bool demo(Painter& artist,bool video){
    constexpr int w=960,h=504;
    std::vector<unsigned> data(w*h);
    Bitmap sheet(w,h,w*4,PixelFormat32bppPARGB,reinterpret_cast<BYTE*>(data.data()));
    Bitmap background(w,h,PixelFormat32bppPARGB);
    {
        Graphics g(&background);
        g.SetTextRenderingHint(TextRenderingHintAntiAliasGridFit);
        Font title(L"Microsoft YaHei UI",22,FontStyleBold,UnitPixel);
        Font hint(L"Microsoft YaHei UI",15,FontStyleRegular,UnitPixel);
        StringFormat center;center.SetAlignment(StringAlignmentCenter);
        const wchar_t* names[]{L"摸摸头",L"牵住手",L"击个掌"};
        const wchar_t* help[]{L"按住半秒，来回抚摸头发",L"按住手，画个大弧线",L"轻点手，等她抬手再点掌心"};
        for(int col=0;col<3;++col){
            SolidBrush text(Color(col==1?0xfffcf5da:0xff1d5148));
            SolidBrush detail(Color(col==1?0xffd6e8d7:0xff42645a));
            SolidBrush bg(Color(col==1?0xff234a46:0xfffaf4df));
            SolidBrush shadow(Color(col==1?0xff133d39:0xffe4ddbd));
            int x=320*col;g.FillRectangle(&bg,x,0,320,h);
            g.FillEllipse(&shadow,x+91,445,138,13);
            g.DrawString(names[col],-1,&title,PointF(x+160.f,18),&center,&text);
            g.DrawString(help[col],-1,&hint,PointF(x+160.f,49),&center,&detail);
        }
    }
    if(video)_setmode(_fileno(stdout),_O_BINARY);
    Demonstration sequence;
    for(int k=0;k<(video?246:94);++k){
        {
            Graphics g(&sheet);g.DrawImage(&background,0,0,w,h);
            for(int i=0;i<3;++i)sequence.paint(g,artist,i,k);
        }
        if(video && fwrite(data.data(),4,data.size(),stdout)!=data.size())return false;
    }
    return video || sheet.Save(L"build/gardener-touch.png",&png)==Ok;
}
// Same samples as the motion preview, without the pointer covering the
// wrist. Sample both sides of the shoulder crossing and the release.
bool wrists(Painter& artist){
    constexpr int frames[]{65,82,94,105,113,124,138,149,171,197};
    constexpr int w=160,h=154;
    Bitmap sheet(w*int(std::size(frames)),h*costumeCount,PixelFormat32bppPARGB);
    {
        Graphics g(&sheet);
        for(int i=0;i<costumeCount;++i){
            artist.costume(costumes[i]);
            Demonstration sequence;
            int last=-1;
            for(int j=0;j<int(std::size(frames));++j){
                Bitmap cell(320,504,PixelFormat32bppPARGB);
                {
                    Graphics layer(&cell);
                    layer.TranslateTransform(-320,0);
                    SolidBrush bg(Color(i%2?0xfffcf3de:0xff234a46));
                    for(int f=last+1;f<=frames[j];++f){
                        if(f==frames[j])layer.FillRectangle(&bg,320,0,320,504);
                        sequence.paint(layer,artist,1,f,false,f==frames[j]);
                    }
                }
                last=frames[j];
                g.DrawImage(&cell,j*w,i*h,113,151,w,h,UnitPixel);
            }
        }
    }
    return sheet.Save(L"build/touch-wrists.png",&png)==Ok;
}
// The same desktop pointer path for the before/after strips and the movie.
bool guide(Painter& artist,bool movie,bool baseline){
    constexpr int w=960,h=392,n=300,cell=194;
    constexpr int keys[]{95,176,260,376,428,506,546};
    std::vector<unsigned> pixels(w*h);
    Bitmap frame(w,h,w*4,PixelFormat32bppPARGB,reinterpret_cast<BYTE*>(pixels.data()));
    Bitmap strip(cell*int(std::size(keys)),200*(baseline?1:costumeCount),PixelFormat32bppPARGB);
    Graphics grid(&strip);
    if(movie)_setmode(_fileno(stdout),_O_BINARY);
    for(int i=0;i<(movie||baseline?1:costumeCount);++i){
        artist.costume(costumes[i]);
        touch::Gesture hand;
        HandGuide lead;
        touch::Hit target{touch::Hand,1,125,86};
        double x=0;
        int col=0;
        for(int k=0;k<564;++k){
            const float t=k/60.f;
            auto ramp=[&](float start,float span){return touch::ease((t-start)/span);};
            float arc=ramp(1,.72f);
            float dx=.106f*std::sin(arc*3.14159f)+.56f*ramp(1.74f,1.6f)
                     +1.13f*ramp(3.75f,.93f)-1.98f*ramp(6.5f,1.4f);
            float dy=-.15f*arc+.036f*std::sin(t*4)*arc;
            hand.tick(t);
            if(k==6)hand.begin(target,t);
            if(k==36)hand.hold(target,t);
            if(baseline){
                if(hand.continuous())hand.follow(dx*canvas,dy*canvas,1/60.f);
            }else if(hand.action==touch::Hold || lead.step.weight>0)
                lead.advance(hand,1/60.f,dx*n-x,dy*n,x,n,-30,w-180-n/2);
            if(k==513)hand.end(t);
            if(!movie && (col==int(std::size(keys)) || k!=keys[col]))continue;
            Frame f;f.pose.age=f.pose.time=t;f.reaction=hand.sample(t);
            f.guided=lead.step;
            f.pose.gazeX=std::clamp(dx-x/n+.12,-.5,.5);f.pose.gazeY=dy+.05f;
            if(!movie){
                int xx=cell*col++,yy=200*i;
                grid.SetClip(Rect(xx,yy,cell,200));
                SolidBrush bg(Color(i%2?0xff234a46:0xfffaf4df));
                grid.FillRectangle(&bg,xx,yy,cell,200);
                draw(grid,artist,f,xx+cell/2,yy+16,168);
                grid.ResetClip();
                continue;
            }
            {
                Graphics g(&frame);
                g.Clear(Color(0xfffaf4df));
                SolidBrush ink(Color(0xff204945)),dot(Color(0xffed7845));
                Font title(L"Microsoft YaHei UI",21,FontStyleBold,UnitPixel);
                const wchar_t* label=t<1.74f?L"长按空手，近处画弧":t<3.75f?L"慢慢拉远，跟着走":
                    t<6.5f?L"拉远小跑，靠近收步":k<513?L"反向牵引，先停再转身":L"松手，留在这里";
                g.DrawString(label,-1,&title,PointF(30,22),&ink);
                draw(g,artist,f,180+int(std::round(x)),68,n);
                g.SetSmoothingMode(SmoothingModeAntiAlias);
                float px=180+n*((target.x-6)/canvas+dx),py=68+n*((target.y+453)/canvas+dy);
                Pen edge(Color(0xff234a46),2);
                g.DrawEllipse(&edge,px-8,py-8,16.f,16.f);
                if(k>=6 && k<513)g.FillEllipse(&dot,px-5,py-5,10.f,10.f);
            }
            if(fwrite(pixels.data(),4,pixels.size(),stdout)!=pixels.size())return false;
        }
    }
    return movie || strip.Save(baseline?L"build/guide-before.png":L"build/guide-skins.png",&png)==Ok;
}
bool sizes(Painter& artist){
    constexpr int width=180*costumeCount;
    Bitmap sheet(width,420,PixelFormat32bppPARGB);
    {
        Graphics g(&sheet);
        SolidBrush dark(Color(0xff204945));
        g.Clear(Color(0xfffcf3de));g.FillRectangle(&dark,0,168,width,252);
        for(int i=0;i<costumeCount;++i){
            artist.costume(costumes[i]);
            for(int row=0;row<2;++row){
                int n=row?252:168;
                // Render into the same PARGB buffer as a native window.
                std::vector<unsigned> data(n*n);
                Bitmap image(n,n,n*4,PixelFormat32bppPARGB,reinterpret_cast<BYTE*>(data.data()));
                {
                    Graphics layer(&image);
                    layer.ScaleTransform(float(n)/canvas,float(n)/canvas);
                    Frame f;f.live=true;f.pose.age=f.pose.time=1;
                    f.reaction=touch::perform(row?touch::Clap:touch::Invite,1,row?.13f:.8f);
                    artist.draw(layer,f,data.data());
                }
                g.DrawImage(&image,180*i+(180-n)/2,row?168:0,n,n);
            }
        }
    }
    return sheet.Save(L"build/touch-sizes.png",&png)==Ok;
}
bool poses(Painter& artist,bool skins){
    const int w=skins?232:278,h=skins?360:414;
    Bitmap sheet(w*(skins?costumeCount:6),h*(skins?4:3),PixelFormat32bppPARGB);
    {
        Graphics g(&sheet);
        for(int i=0;i<(skins?costumeCount:6);++i){
            artist.costume(skins?costumes[i]:Costume::Classic);
            for(int j=0;j<(skins?4:3);++j){
                SolidBrush color(Color(j&1?0xff284646:0xfffcf3de));
                g.SetClip(Rect(i*w,j*h,w,h));g.FillRectangle(&color,i*w,j*h,w,h);
                Frame f;f.pose.time=f.pose.age=.78;
                if(skins){
                    if(j==1)f.reaction=touch::perform(touch::Invite,1,1);
                    if(j==2)f.reaction=touch::perform(touch::Clap,1,.13f);
                    if(j==3)f.reaction=touch::perform(touch::Stroke,1,.34f,.57f);
                }else f.reaction=touch::perform(touch::Action(i*3+j),1,j==0?.37f:.54f);
                draw(g,artist,f,i*w+w/2,j*h,h);
                g.ResetClip();
            }
        }
    }
    return sheet.Save(skins?L"build/touch-skins.png":L"build/touch-poses.png",&png)==Ok;
}
#endif
void bench(Painter& artist){
    using Clock=std::chrono::steady_clock;
    constexpr int n=168;
    std::vector<unsigned> pixels(n*n);
    Bitmap canvasImage(n,n,n*4,PixelFormat32bppPARGB,reinterpret_cast<BYTE*>(pixels.data()));
    Graphics g(&canvasImage);
    g.ScaleTransform(float(n)/canvas,float(n)/canvas);
    for(int run=0;run<3;++run){
        std::vector<double> times;
        for(int k=0;k<260;++k){
            Frame f;f.pose.time=f.pose.age=k/60.;f.live=true;
#ifdef TOUCH_BASELINE
            if(run==1)f.scene=Scene::Beckon;
            if(run==2)f.scene=Scene::Nod;
#else
            if(run==1)f.reaction=touch::perform(touch::Hold,1,k/60.f,125+116*std::sin(k/14.f),-30+116*std::cos(k/14.f));
            if(run==2)f.reaction=touch::perform(touch::Stroke,1,k/60.f,std::sin(k/14.f));
#endif
            auto a=Clock::now();
            artist.draw(g,f,pixels.data());
            if(k>=20)times.push_back(std::chrono::duration<double,std::milli>(Clock::now()-a).count());
        }
        std::sort(times.begin(),times.end());
        std::printf("%s n=%zu p50=%.3f ms p95=%.3f ms\n",run==2?"head":run?"hand":"idle",times.size(),times[120],times[227]);
    }
}
}
int main(int argc,char** argv){
    GdiplusStartupInput startup;ULONG_PTR token=0;
    if(GdiplusStartup(&token,&startup,nullptr)!=Ok)return 1;
    bool ok=false;
    {
        Painter artist(L"resources/garden/emma.png");artist.pixelStyle(true);
        if(artist.ready()){
            if(argc>1 && std::strcmp(argv[1],"bench")==0){bench(artist);ok=true;}
#ifndef TOUCH_BASELINE
            else if(argc>1 && std::strcmp(argv[1],"demo")==0)ok=demo(artist,false);
            else if(argc>1 && std::strcmp(argv[1],"reel")==0)ok=demo(artist,true);
            else if(argc>1 && std::strcmp(argv[1],"wrists")==0)ok=wrists(artist);
            else if(argc>1 && std::strcmp(argv[1],"guide")==0)ok=guide(artist,false,true) && guide(artist,false,false);
            else if(argc>1 && std::strcmp(argv[1],"guide-reel")==0)ok=guide(artist,true,false);
            else if(argc>1 && std::strcmp(argv[1],"poses")==0)ok=poses(artist,true) && poses(artist,false) && sizes(artist);
#endif
            else ok=previous(artist);
        }
    }
    GdiplusShutdown(token);
    return ok?0:1;
}
