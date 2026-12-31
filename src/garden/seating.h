#pragma once
#include "model.h"

namespace garden::sitting {
// Local coordinates are relative to the belt, Y down and Z toward the viewer.
// The settled hip centre is one thigh radius above the wood.
inline void bend(P& hip,P& knee,P& ankle,float lowering,float advance) {
    const float load=lowering/fullDrop;
    hip.y+=12*load;
    knee.y-=lowering;
    ankle.y-=lowering;
    knee.z+=advance-5*load;
    // Let the shin fold back instead of dragging the foot with the knee.
    ankle.z+=advance*.68f;
}

// Only the front panel needs a collision check. The closest point on the
// thigh segment becomes the knee cap at the end of the bend. Keep the
// lateral coordinate fixed so adjacent folds don't part over the knee.
inline void support(P& p,const LegPose& leg,float weight) {
    if(std::abs(p.x-leg.knee.x)>29 && std::abs(p.x-leg.hip.x)>29)return;
    const P axis=leg.knee-leg.hip;
    const float t=std::clamp((p-leg.hip).dot(axis)/std::max(1.f,axis.dot(axis)),0.f,1.f);
    const P d=p-(leg.hip+axis*t);
    const float radius=17.f-2*t;
    const float available=radius*radius-d.x*d.x;
    const float radial=d.y*d.y+d.z*d.z;
    if(radial>=available || (d.y>=0 && d.z<=0))return;
    const float push=weight*(std::sqrt(available/std::max(.01f,radial))-1);
    p.y+=d.y*push;
    p.z+=d.z*push;
}

// Fold the assembled clothing, including its seams, appliques and jewels.
// Use the original height so adjacent panels agree along shared edges.
inline void drape(Mapped& v,float belt,float lowering,float advance,const LegPose (&legs)[2]) {
    const float h=v.p.y-belt;
    if(h<=0)return;
    if(h>=180) {
        v.p.y-=lowering;
        v.p.z+=advance;
        return;
    }
    const float load=lowering/fullDrop;
    const float thigh=std::clamp((h-22)/length,0.f,1.f);
    const float hip=smooth(h/38)*smooth((138-h)/80);
    const float lap=smooth((h-12)/62)*smooth((180-h)/78);
    const float front=std::clamp(v.p.z/26,-1.f,1.f);
    const float lateral=std::clamp((v.p.x-95)/37,-1.f,1.f);
    const float edge=lateral*lateral;
    // Roll the front over the thighs. Keep the back against the stool
    // and leave room for the sides to hang below the crown of the knee.
    const float crown=hip*std::max(0.f,front);
    v.p.x+=load*hip*lateral*5;
    v.p.y+=load*(hip*(10-8*front)-5*crown+lap*(14+3*edge))-lowering*thigh;
    // Lift the knee panel with the stool, then blend back into the free hem.
    v.p.y-=load*lift*thigh*smooth((180-h)/66);
    v.p.z+=advance*(smooth(thigh)+hip*(.20f*front-.08f)+.18f*crown);
    if(front>.2f && h>20 && h<146){
        const float contact=smooth((front-.2f)*2)*smooth(load*4)*smooth((h-20)/18)*smooth((146-h)/22);
        for(const auto& leg:legs)support(v.p,leg,contact);
    }
    v.light*=1+load*(hip*(.11f*front-.24f*edge-.06f)+
                     lap*(.08f-.18f*smooth((h-84)/28)));
}
}
