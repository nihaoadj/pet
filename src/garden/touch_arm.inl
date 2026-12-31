// Apply after each costume has placed its resting sleeves. Keep the prop
// transform attached to the same grip that the fingers will wrap around.
static void reactArm(const touch::Sample& h,int i,float yaw,P shoulder,P& elbow,P& wrist,P& fingers){
    using namespace touch;
    if(!i){
        if(h[Bag]==0 && h[Outward]==0)return;
        P lift{-9*h[Bag]-17*h[Outward],-30*h[Bag]-7*h[Outward],16*h[Bag]};
        elbow=elbow+lift*.37f+P{-6*h[Bag],0,0};
        wrist=wrist+lift;fingers=fingers+lift;
        return;
    }
    const float up=h[Raise],reach=h[Reach],bib=h[Bib],out=h[Outward],hold=h[Clasp];
    if(up+reach+bib+out+hold<=0)return;
    const Rotation face(-yaw);
    const P upper=elbow-shoulder,lower=wrist-elbow,hand=fingers-wrist;
    const float a=std::clamp(upper.length(),49.f,66.f),b=std::clamp(lower.length(),43.f,60.f);
    const float c=std::clamp(hand.length(),25.f,34.f);
    // Sweep an arc in front of the body. Linear interpolation of opposite
    // vectors would collapse the forearm halfway through the lift.
    auto arc=[&](P start,P goal,float w,P guide,float length){
        P axis=start.normal()*(1-w)+face.yaw(goal.normal()*w+guide*(4*w*(1-w)));
        return axis.normal()*blend(start.length(),length,w);
    };
    if(up>0){
        const float contact=h[Push];
        P arm=arc(upper,{.69f,.62f-.21f*contact,.34f+.36f*contact},up,{.1f,0,.1f},a);
        P fore=arc(lower,{.30f+.12f*contact,-.89f,.37f+.41f*contact},up,{.45f,0,.61f},b);
        P tips=arc(hand,Rotation(h[WaveAngle]).roll({.02f,-1,.09f}),up,{.83f,0,.25f},c);
        elbow=shoulder+arm;wrist=elbow+fore;fingers=wrist+tips;
    }
    if(reach+out+bib>0){
        const float w=std::min(1.f,reach+out+bib);
        P arm=arc(elbow-shoulder,{.47f*reach+.80f*out+.45f*bib,.91f*reach+.48f*out+.86f*bib,.22f*w},w,{.12f,0,.05f},a);
        P fore=arc(wrist-elbow,{.46f*reach+.85f*out-.86f*bib,-.38f*reach+.23f*out-.31f*bib,.8f*reach+.23f*out+.51f*bib},w,{0,0,.29f},b);
        P tips=arc(fingers-wrist,{.41f*reach+.98f*out-.87f*bib,-.82f*reach+.31f*out-.38f*bib,.47f*reach+.16f*w},w,{0,0,.3f},c);
        elbow=shoulder+arm;wrist=elbow+fore;fingers=wrist+tips;
    }
    if(hold>0){
        // Solve to the grasp, not the cuff. A separately aimed palm can
        // point back through the forearm when the cursor passes the elbow.
        constexpr float pad=.745f;
        const P grip=wrist+hand*pad;
        const P point=P{95,208,0}+face.yaw({h[AimX]/(hold*modelScale),h[AimY]/(hold*modelScale),38});
        P offset=grip+(point-grip)*hold-shoulder;
        // Bring a close target out in front of the chest. This also keeps
        // the elbow on the same side when releasing from above the shoulder.
        const P view=Rotation(yaw).yaw(offset);
        const float folded=smooth((127-std::hypot(view.x,view.y))/82);
        const float engage=smooth(hold*2);
        offset=offset+face.yaw({0,0,folded*engage*std::max(0.f,91-view.z)});
        const P axis=offset.normal();
        const float u=blend(upper.length(),a,hold);
        const float v=blend((grip-elbow).length(),b+c*pad,hold);
        // Round off the last part of the reach instead of snapping the
        // elbow straight on the first frame outside the arm's workspace.
        const float distance=offset.length(),span=u+v-hold;
        const float margin=std::max(0.f,12-std::abs(span-distance));
        const float len=std::clamp(std::min(span,distance)-margin*margin/48*engage,
                                   std::sqrt(u*u+v*v-1.28f*u*v),span);
        const float along=(len*len+u*u-v*v)/(2*len);
        const P pole=face.yaw({.76f-.54f*folded,1,-.81f});
        const P outside=(pole-axis*axis.dot(pole)).normal();
        const P joint=shoulder+axis*along+outside*std::sqrt(std::max(0.f,u*u-along*along));
        // Blend directions rather than endpoints so releasing a raised
        // arm cannot shorten the forearm. Preserve each resting grip angle.
        const P rest=(grip-elbow).normal();
        elbow=shoulder+(upper+(joint-elbow)*engage).normal()*u;
        const P line=(shoulder+axis*len-elbow).normal();
        auto bone=[&](P start,float length){
            const P dir=line+(start.normal()-rest)*(1-engage);
            return dir.normal()*blend(start.length(),length,hold);
        };
        wrist=elbow+bone(lower,b);
        fingers=wrist+bone(hand,c);
    }
}
