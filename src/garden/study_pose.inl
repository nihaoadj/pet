// Desk coordinates in canvas units, shared by both arm targets and props.
struct DeskPose {
    study::Mode mode=study::Book;
    V hand[2]{},offset{},tip{},pageEdge{};
    float angle=0,zoom=1,fold=1,phase=0,age=0,turn=0,look=0,tilt=0,bow=.66f;
    float hinge=0,grasp=0;
    study::Picture picture=study::Picture::Flower;
    sketch::Cursor brush{};
    V palette()const{return hand[1]+V{-15,-24}*zoom;}
    V paintingElbow(int i) const {
        if(i)return {118,51};
        // Fold the elbow towards the waist on the lower, near corner.
        // Leave room for both the palm and a foreshortened forearm.
        float tuck=smooth((hand[0].x+173)/68)*smooth((hand[0].y+24)/65);
        return {-66+.32f*(hand[0].x+90)+22*tuck,47+.41f*hand[0].y};
    }
    V paintingWrist(int i) const {
        // Keep the wrist on the forearm axis as the brush crosses the page.
        V axis=paintingElbow(i)-hand[i];
        return hand[i]+axis*(30/std::max(1.f,axis.length()));
    }
    // Front elevation with the keyboard on the lap. +z goes
    // away from the user of the laptop. The hinge never moves off its deck.
    static V deck(float x,float z){return {x,12+z*.225f};}
    V lid(float x,float height)const{
        const float a=1.94f*hinge;
        return deck(x,72-height*std::cos(a))+V{0,-height*.92f*std::sin(a)};
    }
    // The nib moves over the glass, the grip pivots slightly as the wrist lifts.
    V stylusGrip()const{return tip+V{-34,-14-5*phase};}
    V at(V v)const{return offset+(v*zoom).turn(angle);}
};
inline DeskPose studyGeometry(study::Pose p,float amount,float breath){
    using namespace study;
    DeskPose q;
    q.mode=p.mode;q.age=p.time;
    const float t=q.age,show=p.open,live=show*amount;
    auto wave=[](float f){return std::sin(3.14159265f*std::clamp(f,0.f,1.f));};
    q.zoom=smooth(live*1.5f);q.fold=smooth(live);
    q.angle=breath*.52f+6*(1-show);
    q.offset={0,breath-26};
    q.look=std::sin(t*1.28f)*3;q.tilt=std::sin(t*.72f)*1.9f;
    V left{-77,6},right{77,6};
    switch(p.mode){
    case Book:{
        float progress=p.page;
        q.turn=smooth((progress-.19f)/.57f);
        const float x=std::cos(3.14159265f*q.turn),lift=wave(q.turn);
        q.pageEdge={-72*x,-32-41*lift};
        float touch=smooth(progress/.19f)*(1-smooth((progress-.76f)/.24f));
        left.x*=.37f+.63f*q.fold;right.x=-left.x;
        left=mix(left,q.pageEdge+V{-3,3},touch);
        q.look+=touch*x*7;q.tilt+=touch*3;
        break;}
    case Drawing:{
        // Floor anchor stays fixed during breathing. One sample drives
        // both the brush tip and the last visible mark.
        q.angle=0;q.offset={-218,-60};
        q.picture=p.picture;
        q.phase=p.sheetAge;
        q.brush=sketch::sample(sketch::sheet(q.picture),q.phase);
        q.tip=q.brush.tip;
        q.turn=smooth((q.phase-turnAt)/(sheetDuration-turnAt));
        left=q.tip+V{47,23};right={265,90};
        q.bow=.14f+.20f*std::sin(t*.8f);q.tilt=-4+2*std::sin(.92f*t);
        q.look=-9+q.tip.y*.08f;break;}
    case Notes:case Tablet:{
        right={67,9};
        const float cycle=std::fmod(t,3.35f)/3.35f;
        const float u=smooth(cycle/.79f)-smooth((cycle-.8f)/.2f);
        const float hop=wave((cycle-.79f)/.21f);
        q.offset.y+=p.mode==Notes?44:12;
        q.angle-=p.mode==Notes?4:3;
        if(p.mode==Tablet){
            // Landscape tablet. Her left hand supports the bezel while
            // her right hand scrolls and then lifts the stylus away.
            right={82,10};q.tip={-70+3*std::sin(t*2)-4*hop,35-29*u};
            q.offset.y-=7;q.angle+=2*std::sin(t*1.21f);
            q.phase=u;
        }else{
            float line=std::fmod(t/3.35f,4.f);
            float y=line<3?std::floor(line)+smooth((cycle-.8f)/.2f):3*(1-smooth((cycle-.8f)/.2f));
            q.tip={39-81*u,13-9*y+1.8f*std::sin(32*t)-10*hop};
            q.phase=std::floor(line)+u;
        }
        left=p.mode==Tablet?q.stylusGrip():q.tip+V{-14,-18};q.look+=q.tip.x*.13f;
        break;}
    case Computer:{
        // Set down the closed computer first. During the actual opening
        // the deck is motionless, with one hand supporting each half.
        q.fold=smooth(live/.27f);q.zoom=q.fold;
        q.hinge=smooth((live-.34f)/.44f);
        q.grasp=smooth((live-.23f)/.11f)*(1-smooth((live-.78f)/.17f));
        q.offset={0,30+breath*.14f};q.angle=0;q.bow=.66f;
        q.look=1.8f*std::sin(t*.71f);
        float pad=smooth((std::fmod(t,7.f)-4.4f)/.6f)*(1-smooth((std::fmod(t,7.f)-6.4f)/.6f));
        left=mix(q.deck(-62+13*std::sin(4*t),-4+9*std::sin(3*t))+V{0,4*std::sin(20*t)},
                 q.deck(-7+7*std::sin(4*t),-43+9*std::cos(3*t)),pad);
        left=mix(q.deck(-89,-7),left,smooth((live-.77f)/.2f));
        V typing=q.deck(59+13*std::sin(3.4f*t),-3+8*std::sin(5*t))+V{0,4*std::sin(17*t)};
        right=mix(mix(q.deck(88,-6),typing,smooth((live-.78f)/.17f)),q.lid(71,131),q.grasp);
        q.tilt*=.5f;break;}
    case Cards:{
        const float a=std::fmod(t,4.6f);
        const float flip=smooth((a-3.04f)/.94f);
        const float lift=wave(flip);
        q.phase=(int(t/4.6f)%2)?1-flip:flip;
        q.offset.y-=19+lift*19;q.angle+=4*lift;
        // One index card, pinched at both ends of its horizontal axis.
        left={-49,0};right={49,0};
        q.tilt+=3*lift;q.bow-=.43f*wave((a-1.1f)/1.7f);break;}
    case Phone:case Console:
        q.offset.y-=4;
        left={p.mode==Phone?-26.f:-53.f,10+3*std::sin(9*t)};
        right={-left.x,6+4*std::sin(11*t)};
        q.look+=16*std::sin(t*3)*wave(t/1.8f);q.tilt+=6;q.bow=.91f;
        break;
    case Doze:case Daydream:{
        const bool sleepy=p.mode==Doze;
        float nod=.5f-.5f*std::cos(2.4f*t);
        left={-59,64};right=sleepy?V{43,62}:V{31,-102};
        q.bow=sleepy?1.05f+.53f*nod:-.22f;
        q.tilt=sleepy?-8-5*nod:12;q.look=sleepy?2.f:16.f;break;}
    case Cookie:
        q.phase=wave(std::fmod(t,4.f)/2.45f);
        q.offset={23-18*q.phase,6-126*q.phase};
        right={16,9};left={-50,60};break;
    default:break;
    }
    if(p.mode==Computer)q.offset.y+=45*(1-q.fold);
    else if(p.mode!=Drawing)q.offset.y+=72*(1-live);
    for(int i=0;i<2;++i){
        V rest{i?54.f:-54.f,66};
        if(p.mode==Drawing){
            q.hand[i]=mix(rest,q.offset+(i?right:left),smooth((live-.12f)/.88f));
        }else q.hand[i]=mix(rest,q.at(i?right:left),p.mode==Computer?q.fold:smooth(show*1.5f));
    }
    q.tilt=q.tilt*show-5*p.startle;
    q.look*=show;q.bow=blend(.32f,q.bow,show)-.7f*p.startle;
    return q;
}
