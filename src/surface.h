#pragma once

#include "drawing.h"
#include "layer.h"

// Window origins are integer pixels. Preserve fractional motion in the
// bitmap, and apply impact compression along the contact normal before spin.
inline void ballTransform(Gdiplus::Graphics& g,const pool::Ball& ball,POINT origin) {
    g.SetPixelOffsetMode(Gdiplus::PixelOffsetModeHalf);
    g.SetInterpolationMode(Gdiplus::InterpolationModeBilinear);
    g.TranslateTransform(float(ball.pos.x-origin.x),float(ball.pos.y-origin.y));
    float squeeze=float(ball.squash());
    if (squeeze!=0) {
        float angle=float(std::atan2(ball.impactAxis.y,ball.impactAxis.x)*57.295779513);
        g.RotateTransform(angle);
        g.ScaleTransform(1-squeeze,1/(1-squeeze));
        g.RotateTransform(-angle);
    }
}

class Surface : private Layer {
    std::unique_ptr<Gdiplus::Bitmap> rolling;
public:
    Artist artist;
    bool draw(HWND hwnd, int size, const Pet& pet, BYTE opacity, int lift,const pool::Ball& ball) {
        if (!resize(size,size)) return false;
        POINT pos{LONG(std::round(pet.x)),pet.y-lift};
        constexpr int crop=168;
        if (pet.pose.action!=Action::Pool) rolling.reset();
        else if (!rolling) {
            // Cache the face for the whole game. Only the meter and the
            // transform change during the draw, stroke and roll.
            rolling=std::make_unique<Gdiplus::Bitmap>(crop,crop,PixelFormat32bppPARGB);
            Gdiplus::Graphics cached(rolling.get());
            cached.Clear(Gdiplus::Color(0,0,0,0));
            cached.TranslateTransform((crop-canvas)*.5f,(crop-canvas)*.5f);
            Pose pose=pet.pose;
            pose.charge=-1;
            pose.spin=0;
            pose.ballScale=1;
            pose.time=0;
            artist.draw(cached,pose);
        }
        {
            Gdiplus::Graphics g(buffer());
            g.Clear(Gdiplus::Color(0,0,0,0));
            if (rolling) {
                if (pet.pose.ballScale>.01) {
                    ballTransform(g,ball,pos);
                    const float scale=float(size*pet.pose.ballScale/canvas);
                    g.ScaleTransform(scale,scale);
                    g.RotateTransform(float(pet.pose.spin*57.295779513));
                    g.DrawImage(rolling.get(),-crop/2,-crop/2,crop,crop);
                    if (pet.pose.charge>=0) {
                        g.RotateTransform(-float(pet.pose.spin*57.295779513));
                        drawPower(g,pet.pose.charge);
                    }
                }
            } else {
                const float scale = float(size)/canvas;
                g.ScaleTransform(scale,scale);
                artist.draw(g,pet.pose);
            }
        }
        return present(hwnd,pos,opacity);
    }
};

// Small input-transparent windows keep the work area itself unobstructed.
class Overlay : private Layer {
    HWND window=nullptr;
    POINT last{};
public:
    void close() {
        if (window && IsWindow(window)) DestroyWindow(window);
        window=nullptr;
        reset();
    }
    ~Overlay() { close(); }

    bool move(POINT pos,BYTE opacity=255) {
        if (opacity<255) {
            last=pos;
            return present(window,pos,opacity);
        }
        if (last.x==pos.x && last.y==pos.y) return true;
        last=pos;
        return SetWindowPos(window,nullptr,pos.x,pos.y,0,0,
                            SWP_NOACTIVATE|SWP_NOSIZE|SWP_NOZORDER)!=FALSE;
    }
    bool prepare(HWND owner,const wchar_t* name) {
        if (!window) {
            DWORD style=WS_EX_LAYERED|WS_EX_NOACTIVATE|WS_EX_TOOLWINDOW|WS_EX_TRANSPARENT;
            window=CreateWindowExW(style,L"STATIC",name,WS_POPUP,0,0,0,0,owner,nullptr,
                                   GetModuleHandleW(nullptr),nullptr);
        }
        return window!=nullptr;
    }
    HDWP show(HDWP batch) const {
        return DeferWindowPos(batch,window,nullptr,0,0,0,0,
            SWP_SHOWWINDOW|SWP_NOACTIVATE|SWP_NOZORDER|SWP_NOMOVE|SWP_NOSIZE);
    }
    template<typename Paint>
    bool draw(HWND owner,const wchar_t* name,POINT pos,int width,int height,Paint paint,bool visible=true) {
        if (!prepare(owner,name) || !resize(width,height)) return false;
        {
            Gdiplus::Graphics g(buffer());
            g.Clear(Gdiplus::Color(0,0,0,0));
            paint(g);
        }
        if (!present(window,pos,255)) return false;
        last=pos;
        if (visible && !IsWindowVisible(window)) ShowWindow(window,SW_SHOWNOACTIVATE);
        return true;
    }
};

class PoolDisplay {
    Overlay rails[4], target, cue;
    std::unique_ptr<Gdiplus::Bitmap> shell;
    double lastSpin=0, lastScale=-1, lastAngle=0, lastLength=-1, lastSquash=0;
    int prepared=0;

    static POINT origin(pool::Vec center,int edge) {
        return {LONG(std::round(center.x-edge*.5)),LONG(std::round(center.y-edge*.5))};
    }
public:
    // Prepare one hidden layer per frame while the right button is held.
    bool prepareNext(HWND owner,const pool::Table& table,Artist& artist) {
        if (prepared>=6) return true;
        if (prepared<4) {
            if (!drawStrip(owner,table,prepared)) return false;
        } else if (prepared==4) {
            if (!drawEight(owner,table,artist,false)) return false;
        } else if (!cue.prepare(owner,L"DanXiaoHei.Cue")) return false;
        ++prepared;
        return true;
    }
    void hideCue() {
        if (lastLength<0) return;
        cue.close();
        lastLength=-1;
    }
    void close() {
        prepared=0;
        cue.close();
        lastLength=-1;
        target.close();
        shell.reset();
        lastScale=-1;
        for (auto& strip:rails) strip.close();
    }
    bool open(HWND owner,const pool::Table& table,Artist& artist) {
        while (prepared<6) if (!prepareNext(owner,table,artist)) return false;
        HDWP batch=BeginDeferWindowPos(5);
        for (auto& strip:rails) if (batch) batch=strip.show(batch);
        if (batch) batch=target.show(batch);
        return batch && EndDeferWindowPos(batch);
    }
    bool drawStrip(HWND owner,const pool::Table& table,int i) {
        const auto& a=table.area;
        int band=int(std::ceil(table.pocketDepth()+2)), side=int(std::ceil(table.rail()+3));
        Area parts[]={{a.left,a.top,a.right,a.top+band},{a.left,a.bottom-band,a.right,a.bottom},
                      {a.left,a.top+band,a.left+side,a.bottom-band},
                      {a.right-side,a.top+band,a.right,a.bottom-band}};
        auto r=parts[i];
        return rails[i].draw(owner,L"DanXiaoHei.Rail",{r.left,r.top},r.right-r.left,r.bottom-r.top,
                [&](Gdiplus::Graphics& g) {
                    g.TranslateTransform(-float(r.left),-float(r.top));
                    drawRails(g,table,i);
                },false);
    }
    bool drawEight(HWND owner,const pool::Table& table,Artist& artist,bool visible=true) {
        const auto& ball=table.balls.eight;
        int edge=2*int(std::ceil(table.radius*1.25+2));
        POINT pos=origin(ball.pos,edge);
        if (visible && lastSpin==ball.spin && lastScale==ball.scale() && lastSquash==ball.squash())
            return target.move(pos);
        lastSquash=ball.squash();
        lastSpin=ball.spin;
        lastScale=ball.scale();
        if (!shell) {
            shell=std::make_unique<Gdiplus::Bitmap>(edge,edge,PixelFormat32bppPARGB);
            Gdiplus::Graphics cached(shell.get());
            cached.Clear(Gdiplus::Color(0,0,0,0));
            cached.TranslateTransform(edge*.5f,edge*.5f);
            artist.eightShell(cached,float(table.radius));
        }
        return target.draw(owner,L"DanXiaoHei.Eight",pos,edge,edge,[&](Gdiplus::Graphics& g) {
            if (lastScale<.01) return;
            ballTransform(g,ball,pos);
            g.ScaleTransform(float(lastScale),float(lastScale));
            g.DrawImage(shell.get(),-edge/2,-edge/2,edge,edge);
            drawNumber(g,float(table.radius),float(lastSpin));
        },visible);
    }
    bool drawCueStick(HWND owner,const pool::Table& table) {
        CueShape shape(table);
        int edge=2*int(std::ceil(table.cueLength()*.5+6));
        POINT pos=origin(shape.center,edge);
        if (lastAngle==shape.angle && lastLength==shape.length) {
            double alpha=table.stage==pool::Stage::Rolling ? 1-table.fade() : 1.;
            return cue.move(pos,BYTE(std::round(255*alpha)));
        }
        lastAngle=shape.angle;
        lastLength=shape.length;
        return cue.draw(owner,L"DanXiaoHei.Cue",pos,edge,edge,[&](Gdiplus::Graphics& g) {
            g.TranslateTransform(edge*.5f,edge*.5f);
            drawCue(g,shape);
        });
    }
};
