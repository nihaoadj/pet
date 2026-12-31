#pragma once

#include <algorithm>
#include <array>
#include <cmath>

struct Velocity {
    double x = 0, y = 0;
};

// Screen coordinates in pixels, monotonic timestamps in seconds.
class DragMotion {
    struct Sample { double x, y, time; };
    // At most one stored point per 2 ms. Keep the last two 40 ms windows.
    std::array<Sample, 48> history{};
    int count = 0, head = 0;
    Sample latest{};

    Sample at(double time) const {
        Sample newer = latest;
        for (int i=0; i<count; ++i) {
            const auto& older = history[(head-i+48)%48];
            if (older.time <= time) {
                if (newer.time <= older.time) return newer;
                double f = (time-older.time)/(newer.time-older.time);
                return {older.x+(newer.x-older.x)*f,older.y+(newer.y-older.y)*f,time};
            }
            newer = older;
        }
        return newer;
    }

public:
    void begin(double x,double y,double now) {
        count = 1;
        head = 0;
        history[head] = latest = {x,y,now};
    }

    void sample(double x,double y,double now) {
        latest = {x,y,now};
        if (now-history[head].time < .002) return;
        head = (head+1)%48;
        history[head] = latest;
        count = std::min(count+1,48);
    }

    Velocity velocity() const {
        auto prev = at(latest.time-.040);
        auto early = at(latest.time-.080);
        double dt = latest.time-prev.time;
        if (dt < .008) return {};
        Velocity v{(latest.x-prev.x)/dt,(latest.y-prev.y)/dt};
        double olderDt = prev.time-early.time;
        double speed = std::hypot(v.x,v.y);
        if (olderDt < .020 || speed < 1) return v;
        // Project acceleration onto the current heading. A reversal must
        // launch in the final direction, never in the previous direction.
        double along = ((prev.x-early.x)*v.x+(prev.y-early.y)*v.y)/(olderDt*speed);
        double accel = (speed-std::max(0.,along))*2/(dt+olderDt);
        double factor = std::clamp(1+.016*accel/speed,.45,1.35);
        return {v.x*factor,v.y*factor};
    }
};
