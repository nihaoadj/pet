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
    r.seat=blend(r.seat,p.seat,w);r.lowering=blend(r.lowering,p.lowering,w);
    r.gait=p.gait;
    r.gait.weight*=w;
    for(int i=0;i<2;++i) {
        r.leg[i].knee=mix(r.leg[i].knee,p.leg[i].knee,w);
        r.leg[i].ankle=mix(r.leg[i].ankle,p.leg[i].ankle,w);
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
    else if(!wilis())mouth=idolPose(r)({201,236.8f,73.3f});
    const auto& s=f.serving;
    const bool offer=f.scene==Scene::Present,accept=f.scene==Scene::Accept;
    const bool gift=offer||accept;
    const bool drinking=s.food==Food::Milk,cake=s.food==Food::Cake;
    const bool pizza=s.food==Food::Pizza,chicken=s.food==Food::Chicken;
    const float t=float(f.pose.age);
    const int count=bites(s.food,s.people);
    const P table=local({canvas*palmX-85,canvas*palmY+r.lowering},76);
    const P lip=rotate(mouth);
    const float contact=drinking?15.f:5.f+7*m.size;
    P raised=lip+P{drinking?7*m.bite:0,blend(39,contact,m.bite)+2*m.chew,22};
    P center=table+(raised-table)*m.lift;
    center.x+=(1-m.hold)*m.followX*21;
    center.y+=(1-m.hold)*m.followY*13;
    holdTray=false;handSpread=0;
    if(!gift && f.scene!=Scene::Eat)return center;
    const bool platter=cake||pizza||chicken;
    const float base=portion*canvas/ratio;
    const float size=gift?m.size:ease((t-catchTime)/.48f);
    const float fade=gift?m.size:1-m.finish;
    const float portionScale=s.people>1?.86f:1.f;
    const float radius=blend(base,cake?112.f:pizza?108.f:chicken?72.f:base,size);
    const bool share=s.people>1 && (cake||pizza);
    const bool receiving=!gift && t<catchTime;
    Appearance art{s.food,s.recipe,s.people};
    if(receiving) {
        if(s.index!=0 && share)art.piece=Piece::Portion;
        if(!s.external) {
            auto p=flight(s,t);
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
        const float split=share?(s.index?1.f:ease((t-1.03f)/.46f)):0;
        const float rest=gift?1.f:ease((t-.65f)/.5f);
        const float sideShift=(gift?0.f:-8.f)*rest;
        trayCenter=gift?center:table+P{sideShift,11*rest+r.breath*.44f*rest,-6*rest};
        const float width=radius*blend(1,.87f,split);
        trayHand=trayCenter+P{-width*.25f,width*.28f,1};
        toolHand=trayCenter+P{width*.25f,width*.28f,1};
        if(split>.5f)art.piece=Piece::Portion;
        art.used=m.taken;art.total=gift?8:count;
        // The host cuts a single platter, then the remaining wedge settles
        // on the plate. No copy of the whole cake appears on other hands.
        foodSprite(trayCenter,width*fade*resume,0,sprite(art));
        const float lift=m.lift;
        if(lift>0) {
            const float arch=4*lift*(1-lift);
            const P start=trayCenter+P{14,-8,10};
            const P end=gift?trayCenter+(accept?P{24,-26,24}:P{0,-29,6}):lip+P{2,7,10};
            P tip=start+(end-start)*lift+P{17*arch,-11*arch,0};
            P handle=tip+P{cake?29.f:10.f,11,1};
            toolHand=toolHand+(handle-toolHand)*ease(lift*1.72f);
            const Rotation camera(-r.yaw);
            auto localPoint=[&](P p){return pivot+camera.yaw(p-pivot);};
            float show=ease(lift*2.7f)*resume;
            if(cake) {
                part(PixelArt::Grip);
                P root=localPoint(handle),point=localPoint(tip);
                P back=root+(root-point)*.33f;
                capsule(back,point,1.8f*show,1.3f*show,0xccdef0);
                for(float h:{-2.f,0.f,2.f})
                    thread(localPoint(tip+P{3,h,0}),localPoint(tip+P{-5,h-2,0}),.74f*show,0xe6f3ff);
            } else if(pizza && m.taken==m.bites && lift<.78f) {
                part(PixelArt::Grip);
                thread(localPoint(start),localPoint(tip),1.2f*(1-lift),0xffe999);
            }
            bool fullFork=gift?(offer?t<.72f:t<.65f):m.taken==m.bites && m.bites<count && m.loaded;
            if(fullFork) {
                Piece piece=cake&&(offer||m.bites==count-1)?Piece::Fruit:Piece::Bite;
                const auto& bite=sprite({s.food,s.recipe,pizza?4:1,0,1,piece});
                foodSprite(tip,(cake?34.f:pizza?68.f:51.f)*show*(accept?1+lift*.4f:1),-9*lift,bite);
            }
        }
    } else {
        if(!gift){
            art.used=m.taken;
            art.total=count;
            if(s.food==Food::Candy && t>.83f)art.piece=Piece::Open;
        }
        foodSprite(center,base*m.size*portionScale*resume,m.tilt,sprite(art));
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
