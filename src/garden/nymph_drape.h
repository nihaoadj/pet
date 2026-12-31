#pragma once
#include "nymph_motion.h"

namespace garden::summer {
// The skirt has three hems but a common waist. On the swing the front
// travels along the thighs, curls over the knees, then hangs freely.
// Sample by distance along that path so each trim stays on its own tier.
struct SwingDrape {
    float clock,kneeY,kneeZ,extension,delay;

    explicit SwingDrape(const NymphMotion& pose,float time)
        : clock(time),kneeY(0),kneeZ(0),extension(0),delay(0) {
        if(pose.seat<=0)return;
        const Rotation thigh=swingThigh(pose.kick);
        kneeY=23+96*thigh.c;
        kneeZ=96*thigh.s-3;
        extension=std::clamp(pose.kick/1.08f,0.f,1.f);
        // A quarter-second of phase lag at the tips. Keep the same time
        // curve on replay and at different display refresh rates.
        delay=pose.trailing;
    }

    P point(int layer,float a,float t,float offset=0) const {
        const float x=std::sin(a),z=std::cos(a);
        const float front=smooth((z+.54f)/1.31f);
        const float phase=12*a+.9f*layer+.42f*t;
        const float fold=std::cos(phase);
        const float flutter=std::sin(clock*2.9f+4*a-3.6f*t);
        const float scallop=std::cos(8*a+.73f*layer)+.45f*std::sin(5*a-1.7f);
        // The opening is a little right of centre. Unequal leaves
        // overlap the shins on the return stroke and spread on the rise.
        float split=smooth((std::abs(x-.17f)+.85f*(1-front)-.13f)/.53f);
        float length=layer==0?.63f+.16f*front+.095f*scallop:
                     layer==1?1.36f+.114f*scallop-.081f*x:
                     1.36f+split*(.72f+.12f*scallop-.08f*x+.065f*flutter);
        float s=length*t,u=std::min(s,1.f);
        float fall=std::max(0.f,s-1.24f)*100;
        float curve=std::clamp((s-1)*4.166667f,0.f,1.f);
        float free=smooth((s-.64f)/1.56f);
        float puff=std::sin(u*1.5707963f);
        float pleat=fold*(3.6f+2.5f*free);
        float above=(2-layer)*5.2f+offset+pleat;
        // Rise gently over the tops of the thighs. The wings of the
        // skirt turn down by the hip instead of following the whole lap.
        float halfWidth=23.4f+puff*(23+3.f*(2-layer)+pleat+offset+3*std::sin(3*a));
        float y=blend(-8,blend(44.f,kneeY-18,front),u);
        float depth=blend(20.36f*z,blend(25+47*z,kneeZ+13*(z-1),front),u);
        y-=puff*(above*(.32f+.68f*front)+5*std::sin(3.14159265f*u));
        depth+=puff*(1-front)*above*z;
        // Integrate a circular bend of fixed arc length. At the crest
        // the outside leaves still fall below the streamlined front.
        float lift=extension+delay*(.38f+.62f*free);
        float angle=1.46f-lift*(.74f+.66f*front)+.09f*x+.12f*flutter;
        float bend=std::clamp(angle,.10f,1.68f);
        float arc=bend*curve;
        float radius=24/bend+above;
        y+=radius*(1-std::cos(arc))+fall*std::sin(bend);
        depth+=radius*std::sin(arc)+fall*std::cos(bend);
        // Wind pushes each long tip sideways with a different phase.
        float drift=free*(7*std::sin(clock*2.17f-2*t+3*a)+5*flutter);
        halfWidth+=free*(7+6*lift+6*std::sin(5*a-clock*1.8f));
        y+=free*(5*flutter+4*std::sin(7*a-3*clock));
        depth+=free*(6*std::cos(2.3f*clock+5*a)+4*flutter);
        // Separate the two hanging panels from the train behind the seat.
        depth+=free*lift*(1-front)*(35+11*std::cos(3*a));
        y-=free*lift*(1-front)*(23+7*flutter);
        return {95+x*halfWidth+drift,208+y,depth};
    }
};
} // namespace garden::summer
