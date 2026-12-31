// Start at the last rendered posture when a gesture is interrupted.
// Keep the stride phase fixed while the feet plant, and take the short
// way around when the previous scene was a full turn.
void Model::settle(Rig& r,float w) const {
    const auto& p=beforeMeal;
    r.belt=mix(r.belt,p.belt,w);r.chin=mix(r.chin,p.chin,w);
    r.yaw+=std::remainder(p.yaw-r.yaw,360.f)*w;
    for(auto field:{&Rig::twist,&Rig::skirt,&Rig::tilt,&Rig::nod,&Rig::look,
                    &Rig::breath,&Rig::amount,&Rig::caseScale,&Rig::leanBack,&Rig::heelKick})
        r.*field=blend(r.*field,p.*field,w);
    r.seat=blend(r.seat,p.seat,w);
    // The bend angle drives both depth and height, including a reversal.
    // Correct the blended joints by the same offset to keep both soles down.
    float linear=blend(r.lowering,p.lowering,w);
    r.lowering=sitting::drop(r.seat)*modelScale;
    float dy=r.lowering-linear;
    r.belt.y+=dy;r.chin.y+=dy;
    for(auto field:{&RestTrack::fold,&RestTrack::table})
        r.nap.*field=blend(r.nap.*field,p.nap.*field,w);
    r.gait=p.gait;
    r.gait.weight*=w;
    for(int i=0;i<2;++i) {
        r.leg[i].knee=mix(r.leg[i].knee,p.leg[i].knee,w);
        r.leg[i].ankle=mix(r.leg[i].ankle,p.leg[i].ankle,w);
        r.leg[i].knee.y+=dy;r.leg[i].ankle.y+=dy;
        r.leg[i].foot=blend(r.leg[i].foot,p.leg[i].foot,w);
    }
}

// Project the food onto a small plane in the same depth buffer as the
// gloves. Fingers can curl in front of its lower edge on every outfit.
void Model::foodSprite(P camera,float span,float degrees,const feeding::Sprite& icon) {
    const float width=span*ratio*scale;
    if(width<1)return;
    const float cx=(484+ratio*(camera.x-95))*scale+shift.x;
    const float cy=(453+ratio*(camera.y-208))*scale+shift.y;
    const int radius=int(.71f*width)+1;
    const Rotation angle(-degrees);
    const float k=icon.n/width;
    for(int y=std::max(0,int(cy)-radius);y<std::min(side,int(cy)+radius+1);++y)
        for(int x=std::max(0,int(cx)-radius);x<std::min(side,int(cx)+radius+1);++x) {
            int i=y*side+x;
            if(depth[i]>camera.z)continue;
            auto q=angle.roll({x+.5f-cx,y+.5f-cy,0});
            unsigned c=icon.at(int(std::floor(q.x*k+16)),int(std::floor(q.y*k+16)));
            if(!c)continue;
            rgba[i]=c;depth[i]=camera.z;pixel->samples[i]=PixelArt::Grip;
        }
}

int Model::contact(float x,float y) const {
    V here{x*canvas-85,y*canvas};
    if(giftRadius>0 && (here-giftCenter).length()<=giftRadius)return 3;
    for(const V tip:grip)if((here-tip).length()<=40)return 2;
    V delta=here-faceCenter;
    if(std::abs(delta.x)>138 || delta.y>88 || delta.y<-165)return -1;
    return delta.y>6 && std::abs(delta.x)<92?1:0;
}

P Model::mealPose(const Rig& r,const Frame& f,const feeding::Motion& m) {
    using namespace feeding;
    // Coordinates on each face mesh before nod, pitch and head roll.
    if(classic())mouth=classicPose(r)({0,-13.7f,45.9f});
    else if(kitty())mouth=kittyPose(r)({0,-15.6f,36});
    else if(nymph())mouth=nymphPose(r)({0,-12,40.2f});
    else if(!wilis() && !chuqing() && !tulip())mouth=idolPose(r)({201,236.8f,73.3f});
    const auto& s=f.serving;
    const bool offer=f.scene==Scene::Present,accept=f.scene==Scene::Accept;
    const bool gift=offer||accept||f.scene==Scene::Retract;
    const bool tea=s.food==Food::MilkTea,drinking=s.food==Food::Milk || tea,cake=s.food==Food::Cake;
    const bool pizza=s.food==Food::Pizza;
    const float t=float(f.pose.age);
    const int count=bites(s.food,s.people);
    const P table=local({canvas*palmX-85,canvas*palmY+r.lowering},76)+
                  P{17*m.exchange,-6*std::abs(m.exchange),0};
    const P lip=rotate(mouth);
    P center=table;
    center.x+=(1-m.hold)*m.followX*21;
    center.y+=(1-m.hold)*m.followY*13;
    holdTray=false;handSpread=0;
    if(!gift && f.scene!=Scene::Eat)return center;
    const bool platter=cake||pizza;
    const float base=portion*canvas/ratio;
    const float size=gift?m.size:ease((t-catchTime)/.48f);
    const float fade=gift?m.size:1-m.finish;
    const float radius=blend(base,cake?112.f:pizza?108.f:base,size);
    const bool share=!gift && s.people>1;
    const bool receiving=!gift && t<catchTime;
    Appearance art{s.food,s.recipe,s.people};
    if(receiving) {
        if(s.index!=0 && share)return center;
        if(!s.external) {
            auto p=feeding::flight(s,t);
            foodSprite(local({p.x*canvas-85,p.y*canvas},128),p.width*canvas/ratio,0,sprite(art));
        }
        return center;
    }
    if(gift) {
        art.highlight=s.highlight;
        art.piece=drinking?Piece::Water:cake && offer && t<.71f?Piece::Open:Piece::Whole;
        center=table+P{0,10.f-7*m.serve,3*m.serve};
        if(offer && t>=1.5f) {
            giftCenter={399+(center.x-95)*ratio,453+(center.y-208)*ratio};
            giftRadius=radius*ratio*.49f;
        }
    }
    const float resume=s.resumeAge<0?1:1-s.previousWeight(t);
    if(platter) {
        // The near hand lifts a fork or a piece. The other hand always
        // supports the plate and remains below the chin at full extension.
        holdTray=true;handSpread=size;
        const float split=share?ease((t-cutAt)/(servedAt-cutAt)):0;
        const float rest=gift?1.f:ease((t-.65f)/.5f);
        const float sideShift=(gift?0.f:-8.f)*rest;
        trayCenter=gift?center:table+P{sideShift,11*rest+r.breath*.44f*rest,-6*rest};
        const float width=radius*blend(1,.87f,split);
        trayHand=trayCenter+P{-width*.25f,width*.28f,1};
        toolHand=trayCenter+P{width*.25f,width*.28f,1};
        const bool lastForkful=cake && !gift && m.cycle==count-1;
        art.used=lastForkful && m.lift>0?count:m.taken;
        art.total=gift?8:count;
        const float span=width*fade*resume;
        if((!share && !pizza) || (!s.index && t<cutAt)) {
            foodSprite(trayCenter,span,0,sprite(art));
        } else {
            // The plate stays in the supporting hand. Split the original
            // topping map instead of swapping the whole pie for a new icon.
            if(!share){
                // With a whole pizza, take four bites per slice. Reserve
                // the front sector for the hand, including on the plate.
                const int per=count/pizzaSlices;
                // Keep an empty hand on the way down after the fourth bite.
                // Advance the next slice only once the hand is at the plate.
                const int done=m.cycle/per;
                Appearance plate{s.food,0,pizzaSlices,done+1,pizzaSlices,Piece::Platter};
                foodSprite(trayCenter,span,0,sprite(plate));
                art.people=pizzaSlices;
                art.total=per;
                art.used=m.taken-done*per;
            }else{
                const float plate=s.index?ease((t-catchTime)/.34f):1.f;
                foodSprite(trayCenter,span*plate,0,sprite({s.food,s.recipe,1,1,1}));
            }
            art.piece=Piece::Portion;
            // Hand out sectors from the recipient's side first, so opposing
            // passes never cross back through the middle of the plate.
            int right=1,left=s.people-1;
            if(!s.index && t<servedAt)for(int i=1;i<s.people;++i){
                art.sector=(s.leftGuests&(1u<<i))?left--:right++;
                auto p=feeding::pass(s,i,t);
                if(p.width<=0)continue;
                const float theta=6.2831853f*art.sector/s.people;
                const float gap=8*ease((t-cutAt)/.22f);
                P offset{p.x+gap*std::sin(theta),p.y+(cake?-gap:gap)*std::cos(theta),1};
                foodSprite(trayCenter+offset,span*p.width,0,sprite(art));
            }
            art.sector=0;
            const auto incoming=s.index && t<servedAt?feeding::pass(s,s.index,t):feeding::Flight{0,0,1};
            const float unit=span/32;
            P origin=trayCenter+P{incoming.x,incoming.y+(cake?3:-5)*unit*split,2};
            float pieceWidth=span*incoming.width;
            if(pizza){
                // A slice travels from plate to lips and back. The gripping
                // hand stays on the crust as the bite edge moves inwards.
                const float lift=m.lift;
                pieceWidth*=1-.30f*lift;
                const float edge=8.5f*float(m.cycle%art.total)/art.total;
                P contactPoint=lip+P{1,1+(3-edge)*pieceWidth/32,12};
                contactPoint.z=std::max(contactPoint.z,origin.z+3);
                const float arch=4*lift*(1-lift);
                origin=origin+(contactPoint-origin)*lift+P{15*arch,-6*arch,0};
                const P crust=origin+P{pieceWidth*.10f+4,pieceWidth*.25f,1};
                toolHand=toolHand+(crust-toolHand)*m.grip;
                if(!share && !art.used && m.loaded && lift>0 && lift<.75f){
                    const Rotation undo(-r.yaw);
                    part(PixelArt::Grip);
                    thread(pivot+undo.yaw(trayCenter-pivot),pivot+undo.yaw(origin-pivot),
                           1.25f*(1-lift/.75f),0xffe999);
                }
            }
            if(pieceWidth>0 && art.used<art.total)foodSprite(origin,pieceWidth,0,sprite(art));
        }
        const float lift=m.lift;
        if(lift>0 && cake) {
            const float arch=4*lift*(1-lift);
            // Pick up the reserved mouthful at its exact position on the plate.
            const P start=lastForkful?trayCenter+P{span/32,(1+3*split)*span/32,10}:
                          trayCenter+P{14,-8,10};
            const P end=gift?trayCenter+(accept?P{24,-26,24}:P{0,-29,6}):lip+P{2,7,10};
            P tip=start+(end-start)*lift+P{17*arch,-11*arch,0};
            P handle=tip+P{29,11,1};
            toolHand=toolHand+(handle-toolHand)*ease(lift*1.72f);
            const Rotation camera(-r.yaw);
            auto localPoint=[&](P p){return pivot+camera.yaw(p-pivot);};
            float show=ease(lift*2.7f)*resume;
            part(PixelArt::Grip);
            P root=localPoint(handle),point=localPoint(tip);
            P back=root+(root-point)*.33f;
            capsule(back,point,1.8f*show,1.3f*show,0xccdef0);
            for(float h:{-2.f,0.f,2.f})
                thread(localPoint(tip+P{3,h,0}),localPoint(tip+P{-5,h-2,0}),.74f*show,0xe6f3ff);
            bool fullFork=gift?(offer?t<.72f:t<.65f):m.taken==m.bites && m.bites<count && m.loaded;
            if(fullFork) {
                Piece piece=offer||lastForkful?Piece::Fruit:Piece::Bite;
                const auto& bite=sprite({s.food,s.recipe,1,0,1,piece});
                const float biteSize=lastForkful?blend(span*8/17,38.f*resume,lift):
                                     34.f*show*(accept?1+lift*.4f:1);
                foodSprite(tip,biteSize,-9*lift,bite);
            }
        }
    } else if(gift) {
        foodSprite(center,base*m.size*resume,0,sprite(art));
    } else {
        const bool cone=s.food==Food::IceCream,leg=s.food==Food::Chicken;
        const bool berry=s.food==Food::Strawberry;
        const float divide=share?ease((t-cutAt)/(servedAt-cutAt)):0;
        const float scaleDown=1-divide*std::min(.23f,.09f+.025f*s.people);
        const float width=base*blend(1,cone?1.44f:leg?1.22f:tea?1.28f:1.f,size)*scaleDown;
        const float unit=width/32;
        const float berryTurn=berry?ease((t-(share?servedAt-.15f:catchTime))/.82f):0;
        const float angle=m.tilt+berryTurn*166;
        const Rotation tilt(angle);
        // Express the mouth contact and the two grips in the icon's own
        // coordinates. The cone, bone or glass pivots with both wrists.
        const float edge=leg?-11+13*m.progress:cone?-15+21*m.progress:
                         berry?12-18*m.progress:tea?-15:drinking?-12.f:-12+17*m.progress;
        const P contact=tilt.roll(P{leg?edge:0.f,edge,0}*unit);
        const float arc=4*m.lift*(1-m.lift);
        P rest=table+P{0,(cone?6.f:2.f)*size,0};
        P mouthful=lip-contact+P{0,drinking?-.5f:1.3f+6*(1-m.bite)+2*m.chew,21};
        center=rest+(mouthful-rest)*m.lift+P{(leg?10.f:-4.f)*arc,-3*arc,0};
        if(!drinking && !leg)center=center+contact*((1-m.size)*m.lift);
        holdTray=true;handSpread=size;
        const float gripWidth=cone?5.8f:leg?6.2f:10.f;
        const float coneGrip=4+3*m.progress;
        const P support=tilt.roll(P{-gripWidth,cone?coneGrip+2.5f:leg?5.f:tea?6.f:3.5f,0}*unit);
        const P gripPoint=tilt.roll(P{leg?11.f:gripWidth,leg?10.f:cone?coneGrip:tea?5.f:2.5f,0}*unit);
        trayHand=center+(berry?P{-14,6,0}:support);
        toolHand=center+(berry?P{14,7,0}:gripPoint);
        if(leg)trayHand=trayHand+P{-6,21,-5}*m.lift;
        feeding::Flight incoming{0,0,1};
        if(share && t<servedAt){
            if(s.index)incoming=feeding::pass(s,s.index,t);
            else if(t>=cutAt)for(int i=1;i<s.people;++i){
                const auto p=feeding::pass(s,i,t);
                if(p.width>0)foodSprite(rest+P{p.x,p.y,-1},width*p.width*resume*.86f,
                                        drinking?0:p.x*.24f,sprite(art));
            }
        }
        art.used=leg||drinking?m.taken:std::min(count-1,m.taken);
        art.total=count;
        const float visible=leg || drinking?fade:m.size;
        if(incoming.width>0 && visible>0)
            foodSprite(center+P{incoming.x,incoming.y,0},width*visible*incoming.width*resume,
                       drinking?0:angle-incoming.x*.24f,sprite(art));
    }
    if(!drinking && m.chew>.08f) {
        part(PixelArt::Face);
        oval(mouth+P{0,.9f,1},{4.2f,1.55f*m.chew,.82f},0x943e4a);
    }
    return center;
}

// Solve the hinge in camera space. The food and both hands share a target
// while the pole keeps the elbow outside the ribs and below the wrist.
void Model::reachFood(const Rig& r,const feeding::Motion& m,P center,float d,
                      P shoulder,P& elbow,P& wrist,P& fingers) {
    const P root=rotate(shoulder);
    const float spread=10*(1-m.hold)+3*m.lift;
    P cuff=center+P{d*(29+spread),19-3*m.lift,-6};
    P tip=center+P{d*(11+spread),7,4};
    if(holdTray){
        const float settle=handSpread;
        P base=d<0?trayHand:toolHand;
        base=base+P{d*10,-13,2}*m.extend[d>0];
        P wristGoal=base+P{d*16,7,-8};
        P fingerGoal=base+P{-d*4,-2,3};
        cuff=cuff+(wristGoal-cuff)*settle;
        tip=tip+(fingerGoal-tip)*settle;
    }
    const P axis=(cuff-root).normal();
    const P pole{d*.63f,1,-.13f};
    const float line=std::clamp((cuff-root).length(),10.f,116.9f);
    constexpr float upper=61,lower=56;
    const float along=(line*line+upper*upper-lower*lower)/(2*line);
    const P bend=(pole-axis*axis.dot(pole)).normal()*std::sqrt(upper*upper-along*along);
    const P hinge=root+axis*along+bend;
    const Rotation undo(-r.yaw);
    auto swing=[&](P bone,P goal,float arc) {
        const float t=m.reach;
        P v=bone.normal()*(1-t)+undo.yaw(goal.normal())*t;
        v.z+=arc*t*(1-t);
        return v.normal()*blend(bone.length(),goal.length(),t);
    };
    P palm=swing(fingers-wrist,tip-cuff,.95f);
    P arm=swing(wrist-elbow,cuff-hinge,.65f);
    elbow=shoulder+swing(elbow-shoulder,hinge-root,0);
    wrist=elbow+arm;
    fingers=wrist+palm;
}
