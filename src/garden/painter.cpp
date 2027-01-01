#include "painter.h"
#include <cstring>
#include <vector>
#include <shlwapi.h>
#include "model.h"
#pragma comment(lib,"shlwapi.lib")

namespace garden {
namespace {
using namespace Gdiplus;
using F=float;
constexpr F pi=3.14159265f;
constexpr unsigned ink=0x201b18, bark=0x553729, cream=0xeadcbb, leaf=0x245b4a;
Color color(unsigned v) { return Color(v<=0xffffff ? 0xff000000|v : v); }
F unit(F t) { return std::clamp(t,0.f,1.f); }
F ease(F t) { t=unit(t); return t*t*(3-2*t); }
F pulse(F t) { return std::sin(pi*unit(t)); }
struct Save {
    Graphics& g;
    GraphicsState saved;
    explicit Save(Graphics& ctx):g(ctx),saved(ctx.Save()){}
    ~Save(){g.Restore(saved);}
};
void oval(Graphics& g,F x,F y,F rx,F ry,unsigned fill,F w=0,unsigned stroke=ink) {
    if (rx<=0 || ry<=0) return;
    SolidBrush brush(color(fill));
    g.FillEllipse(&brush,x-rx,y-ry,2*rx,2*ry);
    if(w>0){ Pen pen(color(stroke),w);g.DrawEllipse(&pen,x-rx,y-ry,2*rx,2*ry); }
}
struct Path {
    GraphicsPath p;
    PointF a;
    Path(F x,F y):a(x,y){}
    Path& l(F x,F y) {
        PointF b(x,y); p.AddLine(a,b);a=b;return *this;
    }
    Path& c(F x1,F y1,F x2,F y2,F x,F y) {
        PointF b(x,y);p.AddBezier(a,{x1,y1},{x2,y2},b);a=b;return *this;
    }
    void line(Graphics& g,unsigned v,F w) {
        Pen pen(color(v),w);
        pen.SetLineJoin(LineJoinRound);
        pen.SetLineCap(LineCapRound,LineCapRound,DashCapRound);
        g.DrawPath(&pen,&p);
    }
    void fill(Graphics& g,unsigned v,F w=0,unsigned stroke=ink) {
        p.CloseFigure();SolidBrush b(color(v));g.FillPath(&b,&p);
        if(w>0)line(g,stroke,w);
    }
    void gradient(Graphics& g,unsigned top,unsigned bottom,F w=0,unsigned stroke=ink) {
        p.CloseFigure();RectF r{};p.GetBounds(&r);
        LinearGradientBrush b(PointF(0,r.Y-1),PointF(0,r.Y+r.Height+1),color(top),color(bottom));
        g.FillPath(&b,&p);
        if(w>0)line(g,stroke,w);
    }
};

// Draw after the pixel grid is resolved so the translucent strokes can
// drift by fractions of a pixel without shimmering or a second timer.
void sleepMarks(Graphics& g,const Frame& f,float amount,bool fairies=false){
    if(amount<=0)return;
    Save save(g);
    g.SetSmoothingMode(SmoothingModeAntiAlias);
    g.SetPixelOffsetMode(PixelOffsetModeHalf);
    // Leave the orbit of the Nymph's fairy companions clear.
    const float base=fairies?(f.restPose==RestPose::Standing?239.f:350.f):
        f.restPose==RestPose::Desk?438.f:f.restPose==RestPose::Seated?389.f:266.f;
    const float phase=float(std::fmod(f.pose.time,3.9)/3.9);
    for(int j=0;j<3;++j){
        float u=phase+j/3.f;
        if(u>=1)u-=1;
        int alpha=int(255*amount*ease(u/.15f)*ease((1-u)/.23f));
        if(alpha<2)continue;
        float x=637+70*u+13*std::sin(2*pi*u);
        float y=base-174*u;
        float radius=10+12*u;
        float tilt=.14f*std::sin(2*pi*u-.4f);
        auto point=[&](float a,float b){
            return PointF(x+radius*(a-tilt*b),y+radius*(b+tilt*a));
        };
        PointF path[]{point(-.85f,-.85f),point(.85f,-.85f),point(-.85f,.85f),point(.85f,.85f)};
        auto stroke=[&](unsigned rgb,float width){
            Pen pen(Color((unsigned(alpha)<<24)|rgb),width);
            pen.SetLineJoin(LineJoinRound);
            pen.SetStartCap(LineCapRound);pen.SetEndCap(LineCapRound);
            g.DrawLines(&pen,path,4);
        };
        stroke(0x382738,8+radius*.34f);
        stroke(0xffedb3,3+radius*.22f);
    }
}

struct Tile {
    std::unique_ptr<Bitmap> image;
    F left=0,top=0,width=0,height=0;
    template<class Paint> void make(int x,int y,int w,int h,Paint paint) {
        left=F(x);top=F(y);width=F(w);height=F(h);
        image=std::make_unique<Bitmap>(w*2,h*2,PixelFormat32bppPARGB);
        Graphics g(image.get());
        g.Clear(Color(0,0,0,0));
        g.SetSmoothingMode(SmoothingModeAntiAlias);
        g.SetPixelOffsetMode(PixelOffsetModeHalf);
        g.ScaleTransform(2.f,2.f);
        g.TranslateTransform(-left,-top);
        paint(g);
    }
    void draw(Graphics& g,F x=0,F y=0,F angle=0,F sx=1,F sy=1) const {
        if (!image || std::abs(sx)<.008f || std::abs(sy)<.008f) return;
        Save s(g);
        g.TranslateTransform(x,y);
        if(angle)g.RotateTransform(angle);
        g.ScaleTransform(sx,sy);
        g.DrawImage(image.get(),left,top,width,height);
    }
};
void petal(Graphics& g,F x,F y,F size,F rotation,unsigned light,unsigned dark) {
    Save save(g);g.TranslateTransform(x,y);g.RotateTransform(rotation);
    g.ScaleTransform(size,size);
    Path(0,0).c(-12,-5,-10,-18,0,-26).c(10,-17,12,-5,0,0).gradient(g,light,dark,2.4f,leaf);
    Path(0,-2).l(0,-16).line(g,0xb5d87b,1.6f);
}
void flower(Graphics& g,F x,F y,F size,unsigned petals=0xfffbe5) {
    Save save(g);g.TranslateTransform(x,y);g.ScaleTransform(size,size);
    for(int i=0;i<8;++i) {
        oval(g,0,-11,6,9,petals,1.7f,0x995326);
        g.RotateTransform(45);
    }
    oval(g,0,0,8,8,0xffab24,2,0x984329);
    oval(g,-2,-3,4,2.3f,0xffed86);
}
void bouquet(Graphics& g) {
    Path(-29,-26).l(24,-26).l(9,23).l(-10,23).fill(g,0xbe9963,3);
    petal(g,-11,-33,1.3f,-68,0xc9ee73,0x498065);
    petal(g,13,-32,1.3f,68,0xc9ee73,0x498065);
    flower(g,0,-48,1,0xd68978);
    flower(g,-20,-30,.96f);
    flower(g,19,-31,.95f,0xecc56f);
    flower(g,0,-19,.87f,0xd06456);
    Path(0,3).c(-23,-10,-27,14,0,8).c(25,15,23,-12,0,3).fill(g,0xf55443,2.7f);
    oval(g,0,5,5.5f,5.5f,0xffb641,2);
}
void book(Graphics& g) {
    Path(-47,-19).l(-2,-9).l(47,-19).l(45,20).l(0,32).l(-45,21).gradient(g,0x486056,0x182d29,3);
    Path(-44,-18).c(-34,-27,-10,-23,0,-13).c(17,-24,32,-23,43,-19)
        .l(0,-6).fill(g,0xfff4c8,3);
    Path(-1,-6).l(0,31).line(g,0x152e3b,4);
    flower(g,23,4,.61f,0xffce58);
    Path(-34,-3).l(-9,4).line(g,0x8ac4ac,2);
    Path(-34,4).l(-16,9).line(g,0x8ac4ac,2);
    Path(-11,27).l(-11,38).l(-18,34).l(-23,37).l(-23,24).fill(g,0xf55a36,2);
}
#include "study_art.inl"
void spark(Graphics& g,F x,F y,F r) {
    if(r<1) return;
    Path(x,y-r).l(x+r*.34f,y-r*.24f).l(x+r*.81f,y).l(x+r*.29f,y+r*.24f)
        .l(x,y+r).l(x-r*.25f,y+r*.3f).l(x-r*.78f,y).l(x-r*.25f,y-r*.25f)
        .fill(g,0xffeb73,1.7f,0xb76323);
}
}

namespace {
void lantern(Graphics& g) {
    for(int i=-2;i<=2;++i) {
        Save save(g);g.RotateTransform(i*32.f);
        Path(0,23).c(-21,6,-27,-17,0,-48).c(23,-19,19,11,0,23)
            .gradient(g,0xffbf4e,0xcf5017,1.8f,0xffda78);
    }
    Path(-45,8).c(-14,-2,-16,12,0,14).c(20,1,34,2,45,8)
        .c(20,36,-26,36,-45,8).gradient(g,0x6e8b49,0x243f35,2);
    oval(g,0,-8,13,17,0xb5fff7b3);
    Path(0,28).l(0,56).line(g,0xb83621,6);
    oval(g,0,35,6,6,0xeab944);
}
}
struct Painter::Art {
    Model model;
    float seatOffset=0,asleep=0;
    std::unique_ptr<PixelArt> pixel;
    Tile light,flowers,journal,skin;
    void build(Bitmap& src) {
        model.init(src);
        light.make(-63,-58,126,125,lantern);
        journal.make(-54,-29,108,74,book);
        flowers.make(-50,-73,100,102,bouquet);
    }
};

Painter::Painter(const wchar_t* reference):art(std::make_unique<Art>()) {
    if(reference) { Bitmap source(reference);art->build(source);return; }
    HMODULE module=GetModuleHandleW(nullptr);
    HRSRC resource=FindResourceW(module,MAKEINTRESOURCEW(102),RT_RCDATA);
    if(!resource) return;
    auto data=static_cast<const BYTE*>(LockResource(LoadResource(module,resource)));
    IStream* stream=data?SHCreateMemStream(data,SizeofResource(module,resource)):nullptr;
    if(stream) {
        {Bitmap source(stream,FALSE);art->build(source);}
        stream->Release();
    }
}
Painter::~Painter()=default;
bool Painter::ready() const {return art->model.ready();}
void Painter::reset(){art->skin=Tile{};}
bool Painter::custom() const {return bool(art->skin.image);}
bool Painter::load(const std::wstring& file) {
    Bitmap src(file.c_str(),FALSE);
    GUID type{};
    if(src.GetLastStatus()!=Ok || src.GetRawFormat(&type)!=Ok || type!=ImageFormatPNG)return false;
    int w=int(src.GetWidth()),h=int(src.GetHeight());
    if(w<8 || h<8 || w>4096 || h>4096 || w*h>12000000)return false;
    Tile skin;
    F scale=std::min(650.f/w,850.f/h);
    skin.width=w*scale;skin.height=h*scale;skin.left=-skin.width*.5f;skin.top=-skin.height;
    int tw=int(std::ceil(skin.width)),th=int(std::ceil(skin.height));
    skin.image=std::make_unique<Bitmap>(tw,th,PixelFormat32bppPARGB);
    {
        Graphics g(skin.image.get());g.Clear(Color(0,0,0,0));
        g.SetInterpolationMode(InterpolationModeHighQualityBicubic);
        if(g.DrawImage(&src,0,0,tw,th)!=Ok)return false;
    }
    art->skin=std::move(skin);return true;
}

void Painter::pixelStyle(bool enabled) {
    if(enabled && !art->pixel)art->pixel=std::make_unique<PixelArt>();
    if(!enabled){art->pixel.reset();art->model.detailMap=nullptr;}
}

void Painter::costume(Costume skin) {
    if(!art->pixel)return;
    {
        // Decode once for all windows. The preview tool has no resources
        // so it reads the same atlas from the source tree.
        auto readMap=[](int id,int w,int h,const wchar_t* path) {
            std::vector<unsigned> pixels;
            auto decode=[&](Bitmap& source) {
                Rect area(0,0,w,h);
                if(source.GetWidth()!=UINT(w) || source.GetHeight()!=UINT(h))return;
                BitmapData data{};
                if(source.LockBits(&area,ImageLockModeRead,PixelFormat32bppARGB,&data)!=Ok)return;
                pixels.resize(area.Width*area.Height);
                for(int y=0;y<area.Height;++y) {
                    auto row=static_cast<BYTE*>(data.Scan0)+y*data.Stride;
                    std::memcpy(pixels.data()+y*area.Width,row,4*area.Width);
                }
                source.UnlockBits(&data);
            };
            HMODULE module=GetModuleHandleW(nullptr);
            HRSRC resource=FindResourceW(module,MAKEINTRESOURCEW(id),RT_RCDATA);
            if(resource) {
                auto bytes=static_cast<const BYTE*>(LockResource(LoadResource(module,resource)));
                auto stream=bytes?SHCreateMemStream(bytes,SizeofResource(module,resource)):nullptr;
                if(stream) {
                    {Bitmap source(stream,FALSE);decode(source);}
                    stream->Release();
                }
            } else {
                Bitmap source(path);
                decode(source);
            }
            return pixels;
        };
        if(skin==Costume::Leo) {
            static const auto atlas=readMap(120,Model::leoWidth,Model::leoHeight,L"resources/garden/leo.png");
            if(atlas.empty())return;
            art->model.detailMap=atlas.data();
        } else if(skin==Costume::Classic) {
            static const auto atlas=[&] {
                auto map=readMap(108,Model::classicWidth,Model::classicHeight,L"resources/garden/classic.png");
                if(!map.empty())Model::prepareClassicMap(map);
                return map;
            }();
            if(atlas.empty())return;
            art->model.detailMap=atlas.data();
        } else if(skin==Costume::Tulip) {
            static const auto atlas=[&] {
                auto map=readMap(118,Model::tulipWidth,Model::tulipHeight,L"resources/garden/tulip.png");
                if(!map.empty())Model::prepareTulipMap(map);
                return map;
            }();
            if(atlas.empty())return;
            art->model.detailMap=atlas.data();
        } else if(skin==Costume::Chuqing) {
            static const auto atlas=[&] {
                auto map=readMap(114,Model::qingWidth,Model::qingHeight,L"resources/garden/chuqing.png");
                if(!map.empty())Model::prepareQingMap(map);
                return map;
            }();
            if(atlas.empty())return;
            art->model.detailMap=atlas.data();
        } else if(skin==Costume::Wilis) {
            static const auto atlas=[&] {
                auto map=readMap(112,Model::wilisWidth,Model::wilisHeight,L"resources/garden/wilis.png");
                if(!map.empty())Model::prepareWilisMap(map);
                return map;
            }();
            if(atlas.empty())return;
            art->model.detailMap=atlas.data();
        } else if(skin==Costume::Kitty) {
            static const auto atlas=[&] {
                auto map=readMap(110,Model::kittyWidth,Model::kittyHeight,L"resources/garden/kitty.png");
                if(!map.empty())Model::prepareKittyMap(map);
                return map;
            }();
            if(atlas.empty())return;
            art->model.detailMap=atlas.data();
        } else if(skin==Costume::Nymph) {
            static const auto atlas=[&] {
                auto map=readMap(105,Model::nymphWidth,Model::nymphHeight,L"resources/garden/nymph.png");
                if(!map.empty())Model::prepareNymphMap(map,readMap(205,Model::nymphProfileWidth,
                    Model::nymphProfileHeight,L"resources/garden/nymph-profile.png"));
                return map;
            }();
            if(atlas.empty())return;
            art->model.detailMap=atlas.data();
        } else {
            static const auto atlas=[&] {
                auto map=readMap(106,Model::idolSize,Model::idolSize,L"resources/garden/idol.png");
                if(!map.empty())Model::prepareIdolMap(map,readMap(107,Model::expressionWidth,
                    Model::expressionHeight,L"resources/garden/idol-expression.png"));
                return map;
            }();
            if(atlas.empty())return;
            art->model.detailMap=atlas.data();
        }
    }
    art->pixel->skin=skin;
}

bool Painter::embrace(Painter& father,unsigned* dib,int width,float seconds,bool fromRight,family::View camera){
    if(!ready() || !father.ready() || !art->pixel || !father.art->pixel || !dib || width<1 ||
        art->pixel->skin==Costume::Leo || father.art->pixel->skin!=Costume::Leo)return false;
    return art->model.embrace(father.art->model,*art->pixel,*father.art->pixel,dib,width,seconds,fromRight,camera);
}

bool Painter::approach(unsigned* dib,const family::Step& step){
    if(!ready() || !art->pixel || !dib || step.box.size<1)return false;
    art->model.approach(*art->pixel,dib,step);
    return true;
}

float Painter::studyTop() const {return (49+art->seatOffset)/canvas;}
int Painter::contact(float x,float y) const {
    return custom()?-1:art->model.contact(x,y);
}

play::Palms Painter::palms() const {
    return custom()?play::Palms{}:art->model.palms;
}

touch::Hit Painter::target(float x,float y) const {
    if(custom() || !art->pixel || !(x>=0 && y>=0 && x<1 && y<1))return {};
    const auto& style=*art->pixel;
    const int n=style.resolution();
    if(n<1 || style.samples.size()<size_t(n)*n)return {};
    const auto& m=art->model;
    V p{x*canvas-85,y*canvas};
    auto hit=[&](touch::Part zone,int side){return touch::Hit{zone,side,p.x-399,p.y-453};};
    const auto material=style.samples[std::min(n-1,int(y*n))*n+std::min(n-1,int(x*n))];
    const int legacy=m.contact(x,y);
    if(legacy==touch::Gift)return hit(touch::Gift,1);
    auto distanceTo=[&](play::Point q){return V{x-q.x,y-q.y}.length()*canvas;};
    const float left=distanceTo(m.palms.hand[0]),right=distanceTo(m.palms.hand[1]);
    const int hand=left<right?-1:1;
    const float distance=std::min(left,right);
    const int side=p.x<m.faceCenter.x?-1:1;
    const int bodySide=p.x<399?-1:1;
    // Use the frontmost material at the click. Some costumes share a
    // material for a glove, a ribbon and the skirt, so also check the joint.
    if(material==PixelArt::Box || material==PixelArt::Tools || material==PixelArt::Bottle)
        return hit(touch::Prop,hand);
    if(material==PixelArt::Boot || p.y>786)return hit(touch::Shoe,bodySide);
    if(distance<36 || (distance<56 && (material==PixelArt::Glove ||
        material==PixelArt::Grip || material==PixelArt::Skin || material==PixelArt::Porcelain ||
        material==PixelArt::None)))return hit(touch::Hand,hand);
    if(material==PixelArt::Hat || material==PixelArt::Band ||
       (material==PixelArt::Hair && p.y<m.faceCenter.y+100))return hit(touch::Head,side);
    if(material==PixelArt::Face || material==PixelArt::Jaw || legacy==touch::Cheek)
        return hit(p.y>=m.faceCenter.y-12?touch::Cheek:touch::Head,side);
    if(legacy==touch::Head || p.y<m.faceCenter.y-16)return hit(touch::Head,side);
    if(left<166 && p.x<m.grip[0].x+58 && p.y>m.grip[0].y+19 &&
       material!=PixelArt::Apron && material!=PixelArt::Jeans)return hit(touch::Prop,-1);
    return hit(touch::Coat,bodySide);
}

void Painter::draw(Graphics& g,const Frame& f,unsigned* dib) {
    if(!art->pixel || custom()) {
        scene(g,f,dib);
        if(!custom())sleepMarks(g,f,art->asleep);
        return;
    }
    auto& style=*art->pixel;
    F v[6]{};
    int width=0;
    if(!art->model.detailMap) {
        costume(style.skin);
        if(!art->model.detailMap)return;
    }
    {
        Matrix m;g.GetTransform(&m);m.GetElements(v);
        width=std::max(1,int(std::round(canvas*std::hypot(v[0],v[1]))));
        // Exported pixel-art sheets use integer magnification. The 378 px
        // motion reel follows the same sampling as the desktop.
        if(!dib && width>672 && style.skin!=Costume::Wilis && style.skin!=Costume::Chuqing &&
           style.skin!=Costume::Tulip && style.skin!=Costume::Leo)width=0;
    }
    style.begin(width);
    const int n=style.resolution();
    {
        Bitmap src(n,n,n*4,PixelFormat32bppPARGB,reinterpret_cast<BYTE*>(style.source.data()));
        Graphics ctx(&src);
        if(dib) {
            // Keep the fraction lost when the desktop window position is
            // rounded. Quantize only once, on the final sprite grid.
            ctx.TranslateTransform(v[4]*n/width,v[5]*n/width);
        }
        ctx.ScaleTransform(float(n)/canvas,float(n)/canvas);
        scene(ctx,f,style.source.data());
    }
    style.finish();
    if(dib) {
        style.blit(dib,width);
    } else {
        Save saved(g);
        Bitmap img(n,n,n*4,PixelFormat32bppPARGB,reinterpret_cast<BYTE*>(style.result.data()));
        g.SetInterpolationMode(InterpolationModeNearestNeighbor);
        g.SetPixelOffsetMode(PixelOffsetModeHalf);
        g.DrawImage(&img,0,0,canvas,canvas);
    }
    // Raw sprite exports retain binary alpha. Compose the floating
    // sleep cue only for the live window and presentation surfaces.
    if(f.live || !dib)sleepMarks(g,f,art->asleep,style.skin==Costume::Nymph);
}

void Painter::scene(Graphics& g,const Frame& f,unsigned* dib) {
    Save saved(g);
    g.SetSmoothingMode(SmoothingModeAntiAlias);
    g.SetInterpolationMode(InterpolationModeBilinear);
    g.SetPixelOffsetMode(PixelOffsetModeHalf);
    Matrix m;g.GetTransform(&m);
    F v[6]{};m.GetElements(v);
    F scale=std::hypot(v[0],v[1]);
    const bool leo=art->pixel && art->pixel->skin==Costume::Leo;
    const Rig r=leo?Rig{}:solve(f);
    art->seatOffset=r.lowering;
    art->asleep=r.nap.asleep;
    const auto s=f.scene;
    const F a=F(std::fmod(f.pose.age,7200.)), k=r.amount;
    if(custom()) {
        if(dib)g.Clear(Color(0,0,0,0));
        art->skin.draw(g,490,950+(r.belt.y-453)*.2f,r.tilt*.22f);
        return;
    }
    art->model.live=art->pixel && f.live;
    art->model.draw(g,r,f,scale*canvas,dib,{v[4],v[5]},art->pixel.get());
    if(leo || k<.02f) return;
    if(art->pixel && (s==Scene::Read || s==Scene::Gift || s==Scene::Lantern ||
                      s==Scene::Kiss || s==Scene::Sparkler || s==Scene::Cheer)) {
        art->pixel->props=true;art->pixel->desk=s==Scene::Read;
        art->pixel->result=art->pixel->source;
    }
    g.TranslateTransform(85,0);
    V tip=art->model.grip[0];
    if(s==Scene::Lantern) {
        V handle=tip+rodDirection(s,a)*k;
        V center=handle+V{19*std::sin(a*2.31f-.8f),144}*k;
        Path(tip.x,tip.y).l(handle.x,handle.y).line(g,0x542e18,6*k);
        Path(handle.x,handle.y).l(center.x,center.y-15*k).line(g,0x9a5f33,3*k);
        for(int j=0;j<6;++j)oval(g,center.x,center.y,(88-7.f*j)*k,(80-8.f*j)*k,0x0affa643);
        art->light.draw(g,center.x,center.y,7*std::sin(a*2.31f),k*1.25f,k*1.25f);
    } else if(s==Scene::Read || s==Scene::Gift) {
        V center=mix(tip,art->model.grip[1],.5f);
        if(s==Scene::Read) {
            studyProp(g,r.desk,art->model.deskOrigin,art->journal);
        } else {
            bool gathered=art->pixel && art->pixel->skin!=Costume::Idol;
            art->flowers.draw(g,center.x,center.y+(gathered?-12*k:21),-6,1.66f*k,1.66f*k);
        }
    } else if(s==Scene::Sparkler) {
        V end=tip+rodDirection(s,a)*k;
        Path(tip.x,tip.y).l(end.x,end.y).line(g,bark,5*k);
        for(int i=0;i<12;++i) {
            F u=std::fmod(2.1f*a+i/12.f,1.f);
            V d=end+V{u*74*k,0}.turn(137.f*i)+V{0,39*u*u};
            spark(g,d.x,d.y,(9-5*u)*pulse(u)*k);
        }
        oval(g,end.x,end.y,10*k,10*k,0xfff4b0);
    } else if(s==Scene::Kiss && r.shine>.01f) {
        F u=unit((a-1.53f)/1.7f);
        Save heart(g);g.TranslateTransform(274-u*125,273-u*109);g.ScaleTransform(r.shine,r.shine);
        Path(0,18).c(-48,-14,-18,-38,0,-15).c(17,-38,48,-14,0,18).fill(g,0xdfad4551,2,0xffb493);
    } else if(s==Scene::Eat || s==Scene::Accept) {
        const F joy=f.meal().joy;
        if(joy>.01f) {
            Save savedHeart(g);
            g.TranslateTransform(532+22*joy,213-76*f.meal().finish);
            g.ScaleTransform(joy,joy);
            Path(0,24).c(-59,-15,-23,-47,0,-19).c(24,-47,59,-15,0,24)
                       .fill(g,0xff6383,4,0x832e51);
            oval(g,-15,-16,5,4,0xffece7);
            spark(g,39,-21,10);spark(g,-28,22,7);
        }
    } else if(s==Scene::Cheer){
        for(int i=0;i<7;++i) {
            F u=std::fmod(1.3f*a+i*.2f,1.f);
            spark(g,405+(i%2?1:-1)*(135+i*16.f),349-i*34.f-82*u,12*pulse(u)*k);
        }
    }
}
} // namespace garden
