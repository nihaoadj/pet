#include "../src/drawing.h"
#include <cstdio>
#include <vector>

using namespace Gdiplus;
namespace {
const CLSID png = {0x557cf406,0x1a04,0x11d3,{0x9a,0x73,0,0,0xf8,0x1e,0xf3,0x2e}};

#include "icon.h"

bool poolPreview(Artist& artist) {
    constexpr Area area{0,0,820,458};
    constexpr int size=82;
    Bitmap image(area.right,area.bottom,PixelFormat32bppPARGB);
    Graphics g(&image);
    LinearGradientBrush cloth(Point(0,0),Point(area.right,area.bottom),Color(255,22,101,94),Color(255,9,49,61));
    g.FillRectangle(&cloth,0,0,area.right,area.bottom);
    pool::Table table;
    table.rack(area,size,{245,310});
    table.aim(table.direction*(-78));
    drawRails(g,table);
    auto saved=g.Save();
    g.TranslateTransform(float(table.balls.pet.pos.x)-size*.5f,float(table.balls.pet.pos.y)-size*.5f);
    g.ScaleTransform(float(size)/canvas,float(size)/canvas);
    Pose pose{Action::Pool,1,0,-.7,.5};
    pose.charge=table.power;
    pose.ballScale=table.radius/(size*72./224);
    artist.draw(g,pose);
    g.Restore(saved);
    saved=g.Save();
    g.TranslateTransform(float(table.balls.eight.pos.x),float(table.balls.eight.pos.y));
    artist.eight(g,float(table.radius),0);
    g.Restore(saved);
    CueShape stick(table);
    g.TranslateTransform(float(stick.center.x),float(stick.center.y));
    drawCue(g,stick);
    return image.Save(L"build/billiards.png",&png)==Ok;
}

bool generate() {
    Artist artist;
    Bitmap sheet(4*canvas,3*canvas,PixelFormat32bppPARGB);
    Graphics g(&sheet);
    g.Clear(Color(255,244,244,248));
    SolidBrush dark(Color(255,36,43,61));
    g.FillRectangle(&dark,0,canvas,4*canvas,canvas);
    Pose poses[] = {
        {Action::Idle,0,0}, {Action::Walk,1,.75,.4,0,1}, {Action::Run,.21,.36,-1,0,-1}, {Action::Roll,.6,.69},
        {Action::Jump,.5,.63}, {Action::Dance,.4,.16}, {Action::Curious,1.5,1.5,-.5,-.9}, {Action::Joy,.4,.4},
        {Action::Wave,.8,.8}, {Action::Eat,1.1,1.1}, {Action::Sit,1,1}, {Action::Sleep,.6,.6}
    };
    for (int i=0; i<12; ++i) {
        g.ResetTransform();
        g.TranslateTransform(float((i%4)*canvas),float((i/4)*canvas));
        artist.draw(g,poses[i]);
    }
    return sheet.Save(L"build/poses.png",&png) == Ok && icon("build/pet.ico",[&](Graphics& ctx,int n) {
        float scale=n/198.f;
        ctx.ScaleTransform(scale,scale);
        ctx.TranslateTransform(-13,-13);
        artist.draw(ctx,{Action::Idle,0,4});
    }) && poolPreview(artist);
}
} // namespace

int main() {
    ULONG_PTR token;
    GdiplusStartupInput input;
    if (GdiplusStartup(&token,&input,nullptr) != Ok) return 1;
    bool ok = generate();
    GdiplusShutdown(token);
    return ok ? 0 : 1;
}
