#include "drawing.h"

using namespace Gdiplus;
namespace {
constexpr float pi = 3.14159265f;

float unit(float v) { return std::clamp(v, 0.f, 1.f); }
float square(float x) { return x * x; }
float pulse(float v) { return std::sin(pi * unit(v)); }
float smooth(float v) { v = unit(v); return v * v * (3 - 2 * v); }

struct Scope {
    Graphics& g;
    GraphicsState state;
    explicit Scope(Graphics& ctx) : g(ctx), state(ctx.Save()) {}
    ~Scope() { g.Restore(state); }
};

enum Material { Charcoal, Peach, Porcelain, Glass, Biscuit };

// Orthographic sphere normals. Cache diffuse, reflected light and highlights
// in premultiplied textures so the animation loop only poses the parts.
void shade(Bitmap& map, Material material) {
    const int n = map.GetWidth();
    Rect region(0, 0, n, n);
    BitmapData data{};
    if (map.LockBits(&region, ImageLockModeWrite, PixelFormat32bppPARGB, &data) != Ok) return;
    for (int j = 0; j < n; ++j) {
        auto* row = reinterpret_cast<ARGB*>(static_cast<BYTE*>(data.Scan0) + j * data.Stride);
        for (int i = 0; i < n; ++i) {
            float x = (2*i+1-n) / float(n-4), y = (2*j+1-n) / float(n-4);
            float r2 = x*x+y*y;
            float a = unit((1-r2)*n*.25f+.5f);
            if (a <= 0) { row[i] = 0; continue; }
            float z = std::sqrt(std::max(0.f, 1-r2));
            float light = unit(.33f + .67f*(-.46f*x-.72f*y+.52f*z));
            float rim = square(1-z);
            float gloss = std::pow(unit(-.41f*x-.58f*y+.702f*z), 18.f);
            float edge = std::pow(unit(.81f*x-.34f*y+.475f*z), 16.f);
            float bounce = std::pow(unit(.91f*y+.415f*z), 20.f);
            float r,g,b;
            if (material == Charcoal || material == Glass) {
                float v = 8 + light*24 + gloss*37 + edge*29 + rim*49 + bounce*13;
                if (material == Glass) v = 5 + light*13 + gloss*60 + edge*18 + 35*bounce;
                r = v; g = v + 1 + edge*4; b = v + 4 + edge*11 + bounce*6;
            } else if (material == Peach) {
                r = 230+light*29; g = 169+light*65; b = 131+light*77;
            } else if (material == Biscuit) {
                r = 184+light*80; g = 87+light*112; b = 38+light*72;
            } else {
                r = 159+light*103+rim*35;
                g = 163+light*98+rim*35;
                b = 175+light*84+rim*35;
            }
            auto channel = [a](float v) { return unsigned(std::min(v,255.f)*a+.5f); };
            row[i] = channel(255)<<24 | channel(r)<<16 | channel(g)<<8 | channel(b);
        }
    }
    map.UnlockBits(&data);
}

void part(Graphics& g, Bitmap& tex, float x, float y, float w, float h, float angle = 0) {
    Scope push(g);
    g.TranslateTransform(x,y);
    if (angle) g.RotateTransform(angle);
    g.DrawImage(&tex, -w*.5f, -h*.5f, w, h);
}

void dot(Graphics& g, Color color, float x, float y, float w, float h) {
    SolidBrush brush(color);
    g.FillEllipse(&brush, x-w*.5f, y-h*.5f, w,h);
}

void curve(Graphics& g, Color color, float width, PointF a, PointF b, PointF c, PointF d) {
    Pen pen(color, width);
    pen.SetLineCap(LineCapRound, LineCapRound, DashCapRound);
    g.DrawBezier(&pen, a,b,c,d);
}

void heart(Graphics& g, float x, float y, float scale, float angle) {
    Scope push(g);
    g.TranslateTransform(x,y);
    g.RotateTransform(angle);
    g.ScaleTransform(scale,scale);
    GraphicsPath path;
    path.AddBezier(0,-5, -8,-15, -19,-2, 0,10);
    path.AddBezier(0,10, 19,-2, 8,-15, 0,-5);
    Pen border(Color(255,255,249,243), 3.f);
    SolidBrush red(Color(255,250,79,108));
    g.DrawPath(&border, &path);
    g.FillPath(&red, &path);
    dot(g, Color(250,255,205,201), -5,-4, 3,3);
}

void snore(Graphics& g, float x, float y, float s) {
    Scope push(g);
    g.TranslateTransform(x,y);
    g.RotateTransform(-12.f);
    g.ScaleTransform(s,s);
    PointF pts[] = {{-5,-6},{5,-6},{-5,6},{5,6}};
    for (int i = 0; i < 2; ++i) {
        Pen pen(i ? Color(255,66,91,148) : Color(255,255,255,255), i ? 3.f : 6.f);
        pen.SetLineJoin(LineJoinRound);
        pen.SetLineCap(LineCapRound, LineCapRound, DashCapRound);
        g.DrawLines(&pen, pts, 4);
    }
}

void expression(Graphics& g, Bitmap& eye, const Pose& p, float joy, float chew) {
    GraphicsPath mask;
    mask.AddBezier(0,-9, -11,-9, -14,-19, -28,-19);
    mask.AddBezier(-28,-19, -49,-19, -47,17, -29,17);
    mask.AddBezier(-29,17, -16,17, -12,7, 0,7);
    mask.AddBezier(0,7, 12,7, 16,17, 29,17);
    mask.AddBezier(29,17, 47,17, 49,-19, 28,-19);
    mask.AddBezier(28,-19, 14,-19, 11,-9, 0,-9);
    LinearGradientBrush ink(Point(0,-21),Point(0,21),Color(255,48,47,47),Color(255,17,15,18));
    g.FillPath(&ink,&mask);

    const bool sleep = p.action == Action::Sleep, carry = (p.action == Action::Carry || p.action == Action::Toss);
    const float blink = pulse(float(std::fmod(p.time+.4, 4.1) / .24));
    for (float side : {-1.f,1.f}) {
        float x = side*24;
        dot(g, Color(BYTE(100+joy*110),255,131,123), side*33,21,14,6);
        if (sleep || joy > .2f || blink > .85f || chew > .87f) {
            float arc = sleep || blink > .85f ? 5.f : -9.f;
            curve(g, Color(255,255,255,255), 3.4f, {x-8,1},{x-5,arc},{x+5,arc},{x+8,1});
        } else {
            Scope push(g);
            g.TranslateTransform(x,0);
            float w = carry ? 23.f : 20.f;
            g.ScaleTransform(1, 1-blink*.92f);
            dot(g,Color(255,246,245,241),0,0,w,w);
            float dx = float(p.gazeX)*2.5f, dy = float(p.gazeY)*2.2f;
            part(g,eye,dx,dy,16,16);
            dot(g,Color(255,255,255,255),dx-3,dy-3,5.2f,5.2f);
            dot(g,Color(235,255,255,255),dx+3,dy+2,2.4f,2.4f);
        }
    }
    if (carry || p.action==Action::Curious || chew > .1f) {
        dot(g,Color(255,92,35,28),0,19,9,8+6*chew);
    } else if (sleep || (p.action == Action::Idle && std::fmod(p.age,9.) > 2.8)) {
        curve(g,Color(255,92,39,33),3,{-7,17},{-4,22},{4,22},{7,17});
    } else {
        GraphicsPath smile;
        smile.AddBezier(-10,14, -3,16, 3,16, 10,14);
        smile.AddBezier(10,14, 6,34, -6,34, -10,14);
        SolidBrush mouth(Color(255,103,28,25)), tongue(Color(255,247,92,83));
        g.FillPath(&mouth,&smile);
        Scope push(g);
        g.SetClip(&smile);
        g.FillEllipse(&tongue,-7,21,14,10);
    }
}
} // namespace

Artist::Artist() :
    shell(320,320,PixelFormat32bppPARGB), face(256,256,PixelFormat32bppPARGB),
    shoe(128,128,PixelFormat32bppPARGB), eye(64,64,PixelFormat32bppPARGB),
    cookie(96,96,PixelFormat32bppPARGB) {
    shade(shell,Charcoal); shade(face,Peach); shade(shoe,Porcelain);
    shade(eye,Glass); shade(cookie,Biscuit);
}

void drawPower(Graphics& g,double charge) {
    g.SetSmoothingMode(SmoothingModeAntiAlias);
    Pen edge(Color(155,17,32,44),6.f);
    Pen rim(charge>.85 ? Color(255,255,203,85) : Color(255,88,248,203),4.f);
    rim.SetLineCap(LineCapRound,LineCapRound,DashCapRound);
    g.DrawEllipse(&edge,-78,-78,156,156);
    if (charge>0) g.DrawArc(&rim,-78,-78,156,156,-90.f,REAL(360*charge));
}

void Artist::draw(Graphics& g, const Pose& p) {
    Scope root(g);
    g.SetSmoothingMode(SmoothingModeAntiAlias);
    g.SetInterpolationMode(InterpolationModeBilinear);
    g.SetPixelOffsetMode(PixelOffsetModeHalf);
    const float t = float(std::fmod(p.time, 3600.)), a = float(p.age);
    const Action state = p.action;
    if (state==Action::Pool) {
        if (p.ballScale<.01) return;
        g.TranslateTransform(112,112);
        g.ScaleTransform(float(p.ballScale),float(p.ballScale));
        dot(g,Color(68,4,12,24),0,5,152,150);
        part(g,shell,0,0,146,146);
        if (p.charge>=0) drawPower(g,p.charge);
        g.RotateTransform(float(p.spin*180/pi));
        g.TranslateTransform(float(p.gazeX)*3,-3+float(p.gazeY)*3);
        part(g,face,0,0,109,94);
        expression(g,eye,p,0,0);
        return;
    }
    const bool sleep = state == Action::Sleep, run = state == Action::Run;
    const float gait = float(p.gaitStrength());
    const bool carry = state == Action::Carry || state == Action::Toss;
    const bool eat = state == Action::Eat;
    auto envelope = [a](float duration, float fade) {
        return smooth(a/fade)*smooth((duration-a)/fade);
    };
    const float joy = state == Action::Joy ? envelope(1.5f,.2f) : 0;
    const float jump = float(p.jumpHeight());
    const float crouch = state == Action::Jump ? pulse(a/.22f) : 0;
    const float sit = sleep ? smooth(a/.65f) : state==Action::Sit ? envelope(5,.5f) : 0;
    const float wave = state==Action::Wave ? envelope(2.6f,.32f) : 0;
    const float look = state==Action::Curious ? envelope(2.6f,.45f) : 0;
    const float dance = state==Action::Dance ? envelope(4,.25f) : 0;
    const float tuck = state==Action::Roll ? envelope(1.6f,.25f) : 0;
    const float beat = dance*std::sin(3*pi*a);
    const float phase = a*(run?15.f:9.f);
    const float stride = gait*std::sin(phase)*p.facing;
    const float kick = gait*std::cos(phase);
    const float breathe = std::sin(t*(sleep ? 1.6f : 2.5f));
    const float skid = state==Action::Slide ? float(std::abs(p.lean)) : 0;
    const float squash = state==Action::Land ? pulse(a/.38f) : crouch+joy*pulse((a-.59f)/.21f)+.55f*skid;
    const float nibble = eat ? envelope(2.4f,.25f) : 0;
    const float chew = nibble*(.5f-.5f*std::cos(a*13));
    const float hop = joy*(9*pulse((a-.07f)/.62f)+6*pulse((a-.7f)/.42f));
    const float lift = hop + (run?9.f:5.f)*std::abs(kick) + 7*std::abs(beat) + 4*jump;
    const float tilt = -7*wave - 7*joy + 5*stride + 12*beat + (run?11.f:3.f)*p.facing*gait
                     + float(p.lean)*16 + (carry?5*std::sin(5*a):0) + (sleep?11.f*sit:0) + look*(17+3*std::sin(5*a))
                     + (state==Action::Roll ? float(p.rollPhase())*360*p.facing : 0);
    const float cx = 112+5*beat;
    const float cy = 114-lift+12*sit+18*tuck+1.5f*breathe+9*squash+(sleep?8*sit:0)+2*chew;

    if (!carry && jump<.05f) {
        float w = 128 - lift*1.3f;
        for (int i=1; i<=9; ++i)
            dot(g,Color(8,20,15,27),112,202,w*i/9,2.3f*i);
    }
    // A planted shoe travels backward while the other foot clears the floor.
    // Standing feet sit behind the shell. Seated feet turn soles forward.
    auto foot = [&](float side) {
        const float step = (2/pi)*std::asin(std::clamp(side*stride,-1.f,1.f));
        const float swing = std::max(0.f,side*kick);
        const float danceKick = std::max(0.f,beat*side);
        const float spread = 25+11*sit+10*joy+16*jump+16*danceKick;
        const float x = 112+side*spread+(run?20.4f:14.1f)*step;
        const float y = 188-7*sit-(run?25.f:14.f)*swing-22*danceKick
                        -hop-6*joy-9*jump+(carry?5.f:0);
        const float angle = side*(5+18*sit+19*joy+22*jump+30*danceKick)-step*(run?31.f:15.f);
        part(g,shoe,x,y,49-6*sit,38+20*sit+5*joy,angle);
    };
    if (sit<.5f) {
        if (tuck<.999f) {
            Scope feet(g);
            g.TranslateTransform(112,149);
            g.ScaleTransform(1-tuck,1-tuck);
            g.TranslateTransform(-112,-149);
            for (float side : {-1.f,1.f}) foot(side);
        }
    }
    {
        Scope body(g);
        g.TranslateTransform(cx,cy);
        g.RotateTransform(tilt);
        g.ScaleTransform(1+.065f*squash,1-.12f*squash-.012f*breathe-(sleep?.13f*sit:0));

        float bob = 3*std::sin(t*3)+4*stride+5*beat;
        float ball = -83+2*breathe+29*tuck;
        curve(g,Color(255,30,28,34),5,{0,-66},{0,ball+9},{bob,ball+6},{bob,ball});
        part(g,shell,bob,ball,27,27);
        dot(g,Color(120,255,255,255),bob-6,ball-6,4,3);

        for (float side : {-1.f,1.f}) {
            float up = (side>0 ? wave : 0);
            float angle = 20 + (run?43.f:27.f)*stride*side + (run?30.f*gait:0)
                         + up*(113+14*std::sin(9*t)) + joy*(115+10*std::sin(13*t))
                         + (carry?91.f:0) + 54*skid + 111*jump + 65*dance+62*side*beat
                         + (side>0?93.f:0)*look;
            angle = std::clamp(angle,-8.f,151.f);
            float rad = angle*pi/180;
            float x = side*(57+11*std::sin(rad))*(1-tuck);
            float y = (5 + 27*std::cos(rad))*(1-tuck);
            if (!eat) part(g,shell,x,y,34,72,-side*angle);
        }
        part(g,shell,0,0,146,146);
        curve(g,Color(66,255,255,255),2.7f,{-58,-34},{-52,-46},{-40,-55},{-31,-58});
        {
            Scope features(g);
            float fx = (run?20.f:15.f)*p.facing*gait + float(p.gazeX)*3*(1-gait) + 6*beat;
            float fy = -9-3*sit+(sleep?9*sit:0)+5*chew+float(p.gazeY)*2;
            g.TranslateTransform(fx,fy);
            g.ScaleTransform(1-(run?.18f:.09f)*gait,1);
            dot(g,Color(145,8,7,10),0,1,110,95);
            part(g,face,0,0,108,92);
            expression(g,eye,p,joy+.5f*std::abs(beat)+jump,chew);
        }
        if (eat) {
            float y = 46-nibble*25+chew*5;
            float s = (1-.65f*a/2.4f)*nibble;
            if (s>.01f) {
                Scope snack(g);
                g.TranslateTransform(0,y);
                g.ScaleTransform(s,s);
                part(g,cookie,0,0,47,47);
                for (PointF chip : {PointF(-9,-9),PointF(7,-12),PointF(-3,2),PointF(12,5),PointF(-8,12)})
                    dot(g,Color(255,103,49,27),chip.X,chip.Y,5,5);
            }
            for (float side : {-1.f,1.f})
                part(g,shell,side*(65-25*nibble),y+8,34,70,side*70);
        }
    }
    if (sit>=.5f) for (float side : {-1.f,1.f}) foot(side);
    if (look>.05f) {
        Scope mark(g);
        g.TranslateTransform(49,38+3*std::sin(5*a));
        g.RotateTransform(-16);
        g.ScaleTransform(look,look);
        for (int i=0; i<2; ++i) {
            Color color = i ? Color(255,247,145,31) : Color(255,255,255,255);
            float width = i ? 5.f : 9.f;
            curve(g,color,width,{-8,-6},{-6,-19},{15,-13},{6,-2});
            curve(g,color,width,{6,-2},{3,1},{0,1},{0,5});
            dot(g,color,0,13,width+1,width+1);
        }
    }
    if (dance>.05f) {
        for (float side : {-1.f,1.f}) {
            Scope spark(g);
            g.TranslateTransform(112+side*77,38+side*beat*12);
            g.ScaleTransform(dance,dance);
            g.RotateTransform(side*12);
            Pen rim(Color(255,255,255,255),3);
            PointF points[] = {{0,-14},{3,-3},{11,0},{3,3},{0,14},{-3,3},{-11,0},{-3,-3}};
            SolidBrush gold(Color(255,255,185,47));
            g.DrawPolygon(&rim,points,8);
            g.FillPolygon(&gold,points,8);
        }
    }
    if (joy > .01f) {
        heart(g,177+4*std::sin(a*4),62-27*a,1.15f*joy,14);
        heart(g,47,56-14*a,.75f*joy,-18);
    }
    if (sleep) {
        for (int i=0; i<2; ++i) {
            float f = std::fmod(a*.45f+i*.5f,1.f);
            snore(g,164+25*f,91-52*f,(.7f+f)*pulse(f));
        }
    }
}


CueShape::CueShape(const pool::Table& b) {
    const double normal=b.cueLength();
    const bool follow=b.stage==pool::Stage::Rolling;
    const auto anchor=follow?b.start:b.balls.pet.pos;
    const double room=std::max(0.,pool::clearance(anchor,b.direction*(-1),b.area)-b.radius-3);
    const double scale=std::min({1.,room*.36/std::max(1.,b.pull()),normal*.46/(b.span*.115)});
    length=std::clamp(room-b.pull()*scale,.23*normal,normal);
    thickness=std::clamp(normal/307.,.4,.82);
    const double offset=follow ? -b.follow()*scale+normal*.08*b.fade() : b.gap()*scale;
    center=anchor-b.direction*(b.radius+offset+length*.5);
    angle=std::atan2(b.direction.y,b.direction.x)*180/pi;
}

void drawCue(Graphics& g,const CueShape& cue) {
    Scope root(g);
    g.SetSmoothingMode(SmoothingModeAntiAlias);
    g.SetPixelOffsetMode(PixelOffsetModeHalf);
    g.RotateTransform(float(cue.angle));
    g.TranslateTransform(float(cue.length*.5),0);
    g.ScaleTransform(float(cue.length/307),float(cue.thickness));
    const Color ink(250,15,28,39), gold(255,255,201,94);
    PointF shape[]={{-306,-9},{-3,-4},{-3,4},{-306,9}};
    Pen edge(ink,3.f);
    g.DrawPolygon(&edge,shape,4);
    LinearGradientBrush wood(Point(0,-9),Point(0,9),Color(255,144,72,30),Color(255,135,68,39));
    Color colors[]={Color(255,133,69,26),Color(255,255,232,177),Color(255,232,160,78),Color(255,106,49,19)};
    REAL stops[]={0,.34f,.66f,1};
    wood.SetInterpolationColors(colors,stops,4);
    g.FillPolygon(&wood,shape,4);
    SolidBrush black(ink), ivory(Color(255,253,243,210)), brass(gold), blue(Color(255,44,169,213));
    g.FillRectangle(&black,-307,-9,119,18);
    for (int x=-292;x<-212;x+=6) {
        Pen wrap(Color(255,31,120,113),3.f);
        g.DrawLine(&wrap,x,-8,x-5,8);
    }
    for (int x : {-304,-298,-209,-193}) g.FillRectangle(&brass,x,-9,3,18);
    g.FillRectangle(&black,-23,-5,3,10);
    g.FillRectangle(&ivory,-20,-4,15,8);
    g.FillRectangle(&blue,-5,-4,5,8);
    Pen shine(Color(143,255,255,255),1.4f);
    g.DrawLine(&shine,-301,-4,-26,-2);
}

void Artist::eight(Graphics& g,float radius,float angle) {
    eightShell(g,radius);
    drawNumber(g,radius,angle);
}

void Artist::eightShell(Graphics& g,float radius) {
    if (radius<.5f) return;
    Scope root(g);
    g.SetSmoothingMode(SmoothingModeAntiAlias);
    g.SetPixelOffsetMode(PixelOffsetModeHalf);
    g.ScaleTransform(radius/50,radius/50);
    dot(g,Color(90,5,11,25),0,4,104,101);
    dot(g,Color(255,5,10,17),0,0,102,102);
    part(g,shell,0,0,101,101);
    Pen gloss(Color(129,197,221,244),1.7f);
    g.DrawArc(&gloss,-48,-48,96,96,200.f,88.f);
    curve(g,Color(165,255,255,255),3,{-36,-23},{-33,-29},{-27,-34},{-20,-37});
    dot(g,Color(255,248,247,232),0,0,51,51);
}

void drawNumber(Graphics& g,float radius,float angle) {
    if (radius<.5f) return;
    Scope root(g);
    g.SetSmoothingMode(SmoothingModeAntiAlias);
    g.SetPixelOffsetMode(PixelOffsetModeHalf);
    g.ScaleTransform(radius/50,radius/50);
    g.RotateTransform(angle*180/pi);
    Pen digit(Color(255,14,20,28),5.f);
    g.DrawEllipse(&digit,-7,-14,14,13);
    g.DrawEllipse(&digit,-8,-1,16,15);
}

void drawRails(Graphics& g,const pool::Table& table,int strip) {
    Scope root(g);
    g.SetSmoothingMode(SmoothingModeAntiAlias);
    float w=float(table.area.right-table.area.left), h=float(table.area.bottom-table.area.top);
    float rail=float(table.rail());
    g.TranslateTransform(float(table.area.left),float(table.area.top));
    SolidBrush felt(Color(255,14,116,98)), walnut(Color(255,30,29,32));
    Pen inset(Color(255,6,66,62),2);
    Pen light(Color(255,85,201,162),1.5f);
    for (int i=0;i<4;++i) {
        if ((strip==2 && i!=3) || (strip==3 && i!=1) ||
            (strip==0 && i==2) || (strip==1 && i==0)) continue;
        Scope side(g);
        g.TranslateTransform(i==1||i==2?w:0.f,i>=2?h:0.f);
        g.RotateTransform(i*90.f);
        float len=(i%2)?h:w;
        g.FillRectangle(&walnut,0.f,0.f,len,rail+1);
        g.FillRectangle(&felt,0.f,rail*.33f,len,rail*.67f);
        g.DrawLine(&light,0.f,rail*.4f,len,rail*.4f);
        g.DrawLine(&inset,0.f,rail,len,rail);
        int sections=(i%2)?4:8;
        SolidBrush brass(Color(255,255,224,158));
        for (int j=1;j<sections;++j) {
            float x=len*j/sections,y=rail*.65f;
            PointF gem[]={{x-4,y},{x,y-2},{x+4,y},{x,y+2}};
            g.FillPolygon(&brass,gem,4);
        }
    }
    if (strip>=2) return;
    for (int i=0;i<6;++i) {
        if (strip>=0 && i/3!=strip) continue;
        auto hole=table.pocketEdge(i);
        float x=float(hole.x-table.area.left), y=float(hole.y-table.area.top);
        // Clip the wells at the outer edge, with a shallow oval for each
        // side pocket. A narrow cushion lip replaces the raised gold ring.
        bool middle=i%3==1;
        float rx=float(middle ? table.mouth() : table.pocketDepth());
        float ry=middle ? rx*.62f : rx;
        float lip=std::clamp(rail*.30f,1.25f,3.f);
        dot(g,Color(255,16,44,43),x,y,2*rx,2*ry);
        dot(g,Color(255,66,112,99),x,y,2*rx-lip,2*ry-lip);
        dot(g,Color(255,16,26,29),x,y,2*rx-2*lip,2*ry-2*lip);
        dot(g,Color(255,6,13,17),x,y,2*rx-4*lip,2*ry-4*lip);
    }
}
