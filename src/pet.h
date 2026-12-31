#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>

enum class Action {
    Idle, Walk, Joy, Eat, Sleep, Carry, Toss, Land, Run, Roll, Dance, Wave, Sit, Curious, Jump, Slide, Pool
};

struct Pose {
    Action action = Action::Idle;
    double time = 0, age = 0;
    double gazeX = 0, gazeY = 0;
    int facing = 1;
    double lean = 0;
    double spin = 0;
    double charge = -1, ballScale = 1;

    double gaitDuration() const { return action == Action::Run ? 1.65 : 3.15; }
    double gaitStrength() const {
        if (action!=Action::Walk && action!=Action::Run) return 0;
        double t = std::clamp(std::min(age,gaitDuration()-age)/.21,0.,1.);
        return t*t*(3-2*t);
    }

    double rollPhase() const {
        double t = std::clamp((age-.25)/1.1,0.,1.);
        return t*t*(3-2*t);
    }
    double jumpHeight() const {
        if (action != Action::Jump) return 0;
        double t = std::clamp((age-.22)/.82,0.,1.);
        return 4*t*(1-t);
    }
};

struct Area {
    int left, top, right, bottom;

    int limitY(int y, int size) const {
        return std::clamp(y, top, std::max(top, bottom - size));
    }
};

class Pet {
    std::uint32_t seed;
    double rest = 3.5;
    int next = 0;
    double vx = 0, vy = 0, flightY = 0;

    double random() {
        seed = seed * 1664525u + 1013904223u;
        return (seed >> 8) / 16777216.0;
    }

    void advanceThrow(double dt,const Area& area,int size) {
        const double floor = std::max(area.top,area.bottom-size);
        const double wall = std::max(area.left,area.right-size);
        // Small steps keep collisions stable even if a frame arrives late.
        while (dt>0 && (pose.action==Action::Toss || pose.action==Action::Slide)) {
            const double h = std::min(dt,1./120);
            dt -= h;
            if (pose.action==Action::Toss) {
                const double gravity = size*9.;
                const double drag = .82;
                const double decay = std::exp(-drag*h);
                x += vx*(1-decay)/drag;
                vx *= decay;
                flightY += (vy+gravity*h*.5)*h;
                vy += gravity*h;
                if (flightY<area.top) {
                    flightY = area.top;
                    vy = std::abs(vy)*.42;
                }
                if (flightY>=floor && vy>=0) {
                    flightY = floor;
                    start(Action::Slide);
                }
                y = int(std::round(flightY));
            } else {
                y = int(floor);
                // Friction is constant, so integrate only until the stop time.
                const double friction = size*24.;
                double elapsed = std::min(h,std::abs(vx)/friction);
                double nextV = vx-std::copysign(friction*elapsed,vx);
                x += (vx+nextV)*elapsed*.5;
                vx = nextV;
            }
            if (x<area.left || x>wall) {
                x = std::clamp(x,double(area.left),wall);
                vx *= -.57;
            }
            pose.lean = std::clamp(vx/(size*9.),-1.,1.);
            if (pose.action==Action::Slide && std::abs(vx)<size*.12)
                start(Action::Land);
        }
    }

public:
    Pose pose;
    double x = 0;
    int y = 0;
    bool roam = true;

    explicit Pet(std::uint32_t initialSeed) : seed(initialSeed) {}

    void start(Action action) {
        pose.action = action;
        pose.age = 0;
        pose.lean = 0;
        pose.spin = 0;
        pose.charge = -1;
        pose.ballScale = 1;
        if (action == Action::Idle) rest = 4 + random() * 6;
    }

    void perform(Action action, const Area& area, int size) {
        double left = x-area.left, right = area.right-size-x;
        double needed = size * (action == Action::Roll ? 2.1 : 1.5);
        pose.facing = std::min(left,right)<needed ? (left>right?-1:1) : (random()<.5?-1:1);
        start(action);
    }

    void toggleRoam() {
        roam = !roam;
        if (!roam && (pose.action == Action::Walk || pose.action == Action::Run ||
                      pose.action == Action::Roll)) start(Action::Idle);
    }

    void release(double speedX, double speedY, int size) {
        const double speed = std::hypot(speedX,speedY);
        const double units = speed/size;
        if (units <= 1.7) {
            start(Action::Land);
            return;
        }
        // Ease out of the placement zone. Limit total speed, keeping the angle.
        double ramp = std::clamp((units-1.7)/1.6,0.,1.);
        double launch = 12.*std::tanh(units*(.82+.055*std::min(units,9.))/12.);
        double gain = launch*ramp*(2-ramp)/units;
        vx = speedX*gain;
        vy = speedY*gain;
        flightY = y;
        start(Action::Toss);
        pose.lean = std::clamp(vx/(size*9.),-1.,1.);
    }

    void constrain(const Area& a, int size) {
        x = std::clamp(x, double(a.left), double(std::max(a.left, a.right - size)));
        y = a.limitY(y, size);
    }

    static constexpr int motionFps=240;
    int targetFps() const {
        switch (pose.action) {
        case Action::Sleep: return 10;
        case Action::Idle: return 24;
        case Action::Sit: return pose.age>.5 && pose.age<4.5 ? 24 : 60;
        case Action::Carry:
        case Action::Toss:
        case Action::Slide:
        case Action::Jump:
        case Action::Roll: return motionFps;
        default: return 60;
        }
    }

    void advancePose(double dt,double dx,double dy) {
        pose.time += dt;
        pose.age += dt;
        const double ease = 1 - std::exp(-14 * dt);
        pose.gazeX += (std::clamp(dx, -1.0, 1.0) - pose.gazeX) * ease;
        pose.gazeY += (std::clamp(dy, -1.0, 1.0) - pose.gazeY) * ease;
    }

    void tick(double dt, const Area& a, int size, double dx, double dy) {
        // Ignore elapsed suspension time after system sleep or a modal menu.
        dt = std::clamp(dt, 0.0, 0.2);
        advancePose(dt,dx,dy);
        switch (pose.action) {
        case Action::Idle:
            if (roam && pose.age >= rest) {
                constexpr Action moves[] = {Action::Walk,Action::Dance,Action::Curious,Action::Run,
                                             Action::Wave,Action::Roll,Action::Sit,Action::Jump};
                perform(moves[next],a,size);
                next = (next+1) % 8;
            }
            break;
        case Action::Walk:
        case Action::Run: {
            bool sprint = pose.action == Action::Run;
            x += pose.facing * size * (sprint ? .87 : .36) * dt * pose.gaitStrength();
            if (pose.age >= pose.gaitDuration() || (pose.facing<0 && x<=a.left) ||
                (pose.facing>0 && x+size>=a.right)) {
                constrain(a, size);
                start(Action::Idle);
            }
            break;
        }
        case Action::Roll: {
            Pose previous = pose;
            previous.age -= dt;
            // One turn traverses one circumference of the tucked shell.
            x += pose.facing*size*2.02*(pose.rollPhase()-previous.rollPhase());
            constrain(a,size);
            if (pose.age>=1.6) start(Action::Idle);
            break;
        }
        case Action::Jump:
            if (pose.age>=1.04) start(Action::Land);
            break;
        case Action::Dance:
            if (pose.age>=4.) start(Action::Idle);
            break;
        case Action::Sit:
            if (pose.age>=5.) start(Action::Idle);
            break;
        case Action::Wave:
        case Action::Curious:
            if (pose.age>=2.6) start(Action::Idle);
            break;
        case Action::Joy:
            if (pose.age >= 1.5) start(Action::Idle);
            break;
        case Action::Eat:
            if (pose.age >= 2.4) start(Action::Joy);
            break;
        case Action::Land:
            if (pose.age >= .38) start(Action::Idle);
            break;
        case Action::Toss:
        case Action::Slide:
            advanceThrow(dt,a,size);
            break;
        case Action::Sleep:
        case Action::Pool:
        case Action::Carry:
            break;
        }
    }
};
