#pragma once
#include "pet.h"
#include <array>

namespace pool {
struct Vec {
    double x=0, y=0;
    Vec operator+(Vec b) const { return {x+b.x,y+b.y}; }
    Vec operator-(Vec b) const { return {x-b.x,y-b.y}; }
    Vec operator*(double k) const { return {x*k,y*k}; }
    double dot(Vec v) const { return x*v.x+y*v.y; }
    double length() const { return std::sqrt(dot(*this)); }
};

inline double clearance(Vec p,Vec dir,Area area) {
    auto axis=[](double x,double d,int low,int high) {
        if (std::abs(d)<1.e-9) return 1.e30;
        return ((d>0 ? high : low)-x)/d;
    };
    return std::max(0.,std::min(axis(p.x,dir.x,area.left,area.right),
                               axis(p.y,dir.y,area.top,area.bottom)));
}

struct Ball {
    Vec pos{}, v{}, hole{};
    double spin=0, sink=0;
    bool pocketed=false;
    Vec impactAxis{};
    double impulse=0, age=0;
    void hit(Vec axis,double speed,double span) {
        impactAxis=axis;
        impulse=std::clamp(speed/(2.6*span),0.,1.);
        age=0;
    }
    // Local deformation only. Contact geometry stays circular.
    double squash() const {
        if (impulse==0 || age>=.096 || pocketed) return 0;
        double t=age/.096;
        return impulse*.092*(1-t)*(1-t)*std::cos(7.5*t);
    }
    double scale() const { return (1-sink)*(1-.4*sink); }
    bool moving() const { return pocketed ? sink<1 : v.dot(v)>0; }
};

struct Pair { Ball pet, eight; };

enum class Stage { Off, Aiming, Stroke, Rolling, Ready, Won };

struct Table {
    Stage stage=Stage::Off;
    Area area{};
    Pair balls{};
    std::array<Vec,6> holes{};
    Vec direction{1,0}, grip{}, start{};
    double radius=0, span=0, power=0, time=0, drag=0, sinceImpact=0;
    static constexpr double followTime=.115;
    bool active() const { return stage!=Stage::Off; }
    bool showingCue() const { return stage==Stage::Aiming || stage==Stage::Stroke; }
    double rail() const { return radius*.29; }
    double mouth() const { return radius*1.22; }
    double pocketDepth() const { return mouth()*1.18; }
    // The capture zone is measured from the ball center. The visible
    // opening and the final sink position sit farther back in the cushion.
    Vec pocketEdge(int i) const {
        return {i%3==0 ? double(area.left) : i%3==1 ? (area.left+area.right)*.5 : double(area.right),
                double(i<3 ? area.top : area.bottom)};
    }
    double cueLength() const { return std::min(4.16*radius,250.); }

    void rack(Area bounds,int size,Vec pos) {
        area=bounds;
        span=std::max(1,std::min(area.right-area.left,area.bottom-area.top));
        radius=std::min(size*72./224,span*.045);
        drag=.35*std::sqrt(span);
        const double m=.72*radius;
        const double mid=pocketEdge(1).x;
        for (int i=0;i<6;++i) {
            holes[i]=pocketEdge(i)+Vec{i%3==0 ? m : i%3==1 ? 0. : -m,i<3 ? m : -m};
        }
        double edge=radius*2.1;
        pos.x=std::clamp(pos.x,area.left+edge,area.right-edge);
        pos.y=std::clamp(pos.y,area.top+edge,area.bottom-edge);
        // The opening shot lines up with the opposite corner.
        Vec goal=holes[(pos.x>mid?0:2)+(pos.y>(area.top+area.bottom)*.5?0:3)];
        balls={Ball{pos},Ball{pos+(goal-pos)*.53}};
        direction=(goal-pos)*(1/(goal-pos).length());
        grip=pos;
        stage=Stage::Ready;
        power=time=0;
    }

    // Leave more pointer travel for touch shots. The final third of the
    // draw both lengthens the stroke and accelerates the tip more sharply.
    double pull() const { return power*(.75+.25*power)*span*.115; }
    double strokeTime() const { return .149-.048*power; }
    double gap() const {
        if (!showingCue()) return 0;
        double t=stage==Stage::Stroke ? std::min(1.,time/strokeTime()) : 0;
        // Displacement 2t^3-t^4 has zero acceleration at both ends.
        return pull()*(1-t*t*t*(2-t));
    }
    double launchSpeed() const { return 1.20*2*pull()/strokeTime(); }
    double follow() const {
        // A brief, slower follow-through keeps the tip visible at impact.
        const double t=std::clamp(sinceImpact/.042,0.,1.);
        return pull()*.12*(1-(1-t)*(1-t)*(1-t));
    }
    double fade() const {
        double t=std::clamp((sinceImpact-.028)/(followTime-.028),0.,1.);
        return t*t*(3-2*t);
    }

    void aim(Vec offset,bool opening=false) {
        stage=Stage::Aiming;
        double distance=offset.length();
        if (distance>5) {
            direction=offset*(-1/distance);
            // Only on the break, absorb up to two pixels of lateral hand
            // jitter around the straight shot. Fade out before cut shots.
            if (opening) {
                Vec line=balls.eight.pos-balls.pet.pos;
                line=line*(1/line.length());
                double miss=(direction-line).length();
                double tolerance=std::min(.016,2./distance);
                double blend=std::clamp(2-miss/tolerance,0.,1.);
                Vec adjusted=direction+(line-direction)*(blend*blend*(3-2*blend));
                direction=adjusted*(1/adjusted.length());
            }
        }
        double room=clearance(grip,direction*(-1),area);
        double range=std::min(std::clamp(span*.20,90.,320.),std::max(20.,room-10));
        power=std::clamp((distance-5)/range,0.,1.);
    }
    void release(bool cancel) {
        stage=cancel || power<.045 ? Stage::Ready : Stage::Stroke;
        start=balls.pet.pos;
        sinceImpact=time=0;
        if (stage==Stage::Ready) power=0;
    }

    void rails(Ball& b) const {
        if (b.pocketed) return;
        for (int i=0;i<6;++i) {
            Vec delta=holes[i]-b.pos;
            if (delta.dot(delta)<mouth()*mouth() && delta.dot(b.v)>0) {
                b.pocketed=true;
                b.hole=pocketEdge(i);
                b.v={};
                return;
            }
        }
        auto reflect=[&](double& x,double& v,double& tangent,double lo,double hi,Vec axis) {
            if (x>=lo && x<=hi) return;
            if ((x<lo && v<0) || (x>hi && v>0)) {
                b.hit(axis,std::abs(v)*.72,span);
                const double wall=x<lo?lo:hi;
                x=wall+(wall-x)*.82;
                v*=-.82;
                tangent*=.985;
            }
            x=std::clamp(x,lo,hi);
        };
        double pad=rail()+radius;
        reflect(b.pos.x,b.v.x,b.v.y,area.left+pad,area.right-pad,{1,0});
        reflect(b.pos.y,b.v.y,b.v.x,area.top+pad,area.bottom-pad,{0,1});
    }

    void advance(Ball& b,double dt) const {
        b.age+=dt;
        if (b.pocketed) {
            // Contract the radius and center offset together so the ball
            // stays inside the work area even at a corner pocket.
            const double before=b.scale();
            b.sink=std::min(1.,b.sink+dt/.19);
            if (before>0) b.pos=b.hole+(b.pos-b.hole)*(b.scale()/before);
            return;
        }
        double speed=b.v.length();
        if (speed==0) return;
        // Integrate v(t)=(sqrt(v0)-drag*t)^2 up to rest, including partial
        // steps. Rolling resistance fades continuously as speed reaches zero.
        double root=std::sqrt(speed);
        double end=std::max(0.,root-drag*dt);
        double travel=(root*speed-end*end*end)/(3*drag);
        Vec dir=b.v*(1/speed);
        b.pos=b.pos+dir*travel;
        b.spin+=std::copysign(travel/radius,std::abs(dir.x)>.08?dir.x:dir.y);
        b.v=dir*(end*end);
        rails(b);
    }

    void step(Pair& pair,double dt) const {
        Ball& a=pair.pet;
        Ball& b=pair.eight;
        // Locate first contact within this step. At high speed, using the
        // normal after penetration can send a thin cut in the wrong direction.
        Vec offset=b.pos-a.pos, relative=a.v-b.v;
        double approach=offset.dot(relative);
        double separation=offset.dot(offset)-4*radius*radius;
        double remaining=0;
        if (!a.pocketed && !b.pocketed && approach>0 && separation<=2*approach*dt) {
            double disc=approach*approach-relative.dot(relative)*separation;
            if (disc>=0) {
                double contact=std::max(0.,separation/(approach+std::sqrt(disc)));
                remaining=std::max(0.,dt-contact);
                dt-=remaining;
            }
        }
        advance(a,dt);
        advance(b,dt);
        collide(a,b,remaining>0);
        if (remaining>0) {
            advance(a,remaining);
            advance(b,remaining);
        }
    }

    void collide(Ball& a,Ball& b,bool contact) const {
        if (a.pocketed || b.pocketed) return;
        Vec delta=b.pos-a.pos;
        double d=delta.length();
        // The contact estimate assumes constant velocity for up to 1/480 s.
        // Allow only the subpixel difference due to rolling resistance.
        if (d>2*radius+(contact ? .02 : 0.) || d<1.e-9) return;
        Vec normal=delta*(1/d);
        Vec correction=normal*std::max(0.,radius-d*.5);
        a.pos=a.pos-correction;
        b.pos=b.pos+correction;
        // Equal masses. Preserve tangential velocity on a glancing contact.
        double closing=(a.v-b.v).dot(normal);
        if (closing>0) {
            a.hit(normal,closing,span);
            b.hit(normal,closing*.6,span);
            Vec impulse=normal*(.975*closing);
            a.v=a.v-impulse;
            b.v=b.v+impulse;
        }
        rails(a);
        rails(b);
    }

    void tick(double dt) {
        if (stage==Stage::Stroke) {
            time+=dt;
            if (time<strokeTime()) return;
            dt=time-strokeTime();
            time=0;
            stage=Stage::Rolling;
            balls.pet.v=direction*launchSpeed();
            balls.pet.hit(direction,launchSpeed(),span);
            integrated=balls;
        }
        if (stage!=Stage::Rolling) return;
        sinceImpact+=dt;
        // Fixed physics steps and a fractional render sample keep contacts
        // deterministic across display rates without quantizing the motion.
        constexpr double h=1./480;
        time+=dt;
        while (time>=h) {
            step(integrated,h);
            time-=h;
        }
        balls=integrated;
        if (time>0) step(balls,time);
        if (balls.pet.moving() || balls.eight.moving()) return;
        if (balls.pet.pocketed) {
            if ((start-balls.eight.pos).length()<2.1*radius)
                start={area.left+(area.right-area.left)*(balls.eight.pos.x>(area.left+area.right)*.5?.25:.75),
                       (area.top+area.bottom)*.5};
            balls.pet=Ball{start};
        }
        balls.pet.impulse=balls.eight.impulse=0;
        stage=balls.eight.pocketed ? Stage::Won : Stage::Ready;
        time=power=0;
    }

private:
    Pair integrated{};
};
} // namespace pool
