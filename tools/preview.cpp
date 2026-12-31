#include "../src/drawing.h"
#include <cstdio>
#include <fcntl.h>
#include <io.h>

using namespace Gdiplus;
namespace {
constexpr int width=640, height=340, edge=200, fps=25;
constexpr Area arena{0,0,width,height};
struct Clip { Action action; int facing, frames; };

bool render() {
    Artist artist;
    Pet pet(1);
    pet.roam = false;
    pet.x = 18;
    pet.y = 119;
    Bitmap frame(width,height,PixelFormat32bppPARGB);
    const Clip sequence[] = {
        {Action::Wave,1,67}, {Action::Roll,1,43}, {Action::Jump,1,38},
        {Action::Run,-1,44}, {Action::Dance,-1,101}, {Action::Curious,1,68},
        {Action::Run,1,44}, {Action::Roll,-1,43}, {Action::Idle,1,12}
    };
    for (auto clip : sequence) {
        pet.start(clip.action);
        pet.pose.facing=clip.facing;
        for (int i=0;i<clip.frames;++i) {
            {
                Graphics g(&frame);
                g.Clear(Color(255,237,243,255));
                SolidBrush floor(Color(255,213,225,247));
                g.FillRectangle(&floor,0,298,width,height-298);
                float jump = float(pet.pose.jumpHeight());
                if (jump>.04f) {
                    SolidBrush shadow(Color(34,38,39,61));
                    float radius = 42-15*jump;
                    g.FillEllipse(&shadow,float(pet.x)+edge*.5f-radius,296.f,2*radius,9.f);
                }
                g.TranslateTransform(float(pet.x),pet.y-jump*edge*.56f);
                g.ScaleTransform(float(edge)/canvas,float(edge)/canvas);
                artist.draw(g,pet.pose);
            }
            BitmapData data{};
            Rect r(0,0,width,height);
            if (frame.LockBits(&r,ImageLockModeRead,PixelFormat32bppPARGB,&data)!=Ok) return false;
            size_t length=size_t(width)*height*4;
            bool ok=std::fwrite(data.Scan0,1,length,stdout)==length;
            frame.UnlockBits(&data);
            if (!ok) return false;
            pet.tick(1./fps,arena,edge,(320-pet.x-edge*.5)/250.,0);
        }
    }
    return true;
}
}

int main() {
    _setmode(_fileno(stdout),_O_BINARY);
    ULONG_PTR token{};
    GdiplusStartupInput input;
    if (GdiplusStartup(&token,&input,nullptr)!=Ok) return 1;
    bool ok=render();
    GdiplusShutdown(token);
    return ok?0:1;
}
