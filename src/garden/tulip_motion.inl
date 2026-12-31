// The long clip is 30 fps. The curtain clears at frame 30. Keep its clock
// through the kneel (157), turn (277), blink (370) and offering (413).
namespace tulips {
inline float rise(float t,float a,float b){return smooth((t-a)/(b-a));}
inline float span(float t,float a,float b,float c,float d){return rise(t,a,b)*(1-rise(t,c,d));}
inline P mix(P a,P b,float k){return a+(b-a)*k;}

constexpr float atFrame(int frame){return (frame-30)/30.f;}
// One fixed location in the flower bed for the grip and the cut stem.
constexpr P stem{-69,231,100};
struct Beat {
    float t,x,drop,yaw,bend,lean,look,tilt,pitch;
};
// Unwrap the rotation. The second turn brings the gardener back into
// view during the original empty shot. Angles are degrees in body space.
constexpr Beat beats[]{
    {0,-142,-2,78,7,6,-32,-7,3},
    {.27f,-93,-10,63,6,3,-34,2,1},
    {.68f,-37,4,26,1,-1,-27,1,3},
    {1.13f,-6,1,-5,0,-3,-12,-5,7},
    {1.52f,0,0,-11,2,-1,-21,-7,4},
    {1.94f,2,1,-13,1,1,-15,0,6},
    // Source frames 104–214. The leading shoulder descends before the
    // pelvis settles. On the return the hips rise under a bowed head.
    {atFrame(104),10,2,9,3,3,6,7,10},
    {atFrame(108),10,11,13,6,6,3,9,11},
    {atFrame(112),13,39,14,10,10,1,13,13},
    {atFrame(116),16,76,12,14,14,-2,15,16},
    {atFrame(120),21,118,8,19,15,-3,17,21},
    {atFrame(124),17,157,4,24,11,-7,16,28},
    {atFrame(128),17,179,0,29,8,-9,14,35},
    {atFrame(132),17,184,-4,31,5,-9,12,38},
    {atFrame(136),16,186,-8,32,1,-9,11,40},
    {atFrame(140),15,189,-11,36,0,-8,10,42},
    {atFrame(145),15,192,-11,42,-2,-8,10,43},
    {atFrame(150),14,194,-9,48,0,-8,12,46},
    {atFrame(154),14,194,-4,50,3,-8,13,48},
    {atFrame(157),15,193,2,49,7,-9,13,51},
    {atFrame(162),15,191,7,45,10,-9,12,48},
    {atFrame(167),14,189,11,42,13,-11,9,50},
    {atFrame(172),14,190,13,43,14,-12,12,52},
    {atFrame(178),14,192,16,49,15,-11,15,55},
    {atFrame(183),15,191,20,55,18,-9,17,54},
    {atFrame(187),15,183,26,60,21,-7,19,51},
    {atFrame(191),15,168,32,61,23,-6,21,48},
    {atFrame(194),16,155,38,63,25,-6,23,46},
    {atFrame(196),18,139,42,61,26,-7,24,43},
    {atFrame(199),23,106,45,54,26,-8,23,36},
    {atFrame(202),31,64,46,44,23,-10,22,29},
    {atFrame(205),42,22,44,28,20,-14,20,20},
    {atFrame(208),49,4,40,17,17,-16,17,11},
    {atFrame(211),45,-2,33,9,13,-15,13,4},
    {atFrame(216),31,1,21,6,8,-10,7,3},
    {atFrame(221),19,3,7,2,2,-8,8,6},
    {6.71f,6,1,-20,-2,-6,-14,-3,4},
    {7.03f,0,0,-31,-7,-8,-14,-4,-5},
    {7.45f,-2,-2,-32,-7,-7,-11,-1,-11},
    {7.73f,-5,3,-24,1,0,-14,3,-2},
    {7.94f,-9,9,9,6,1,5,9,7},
    {8.21f,15,-4,123,0,0,19,4,-3},
    {8.52f,57,-14,259,-3,5,19,6,-4},
    {8.85f,78,2,370,4,2,24,1,4},
    {9.20f,77,-7,499,0,-4,15,-8,0},
    {9.58f,57,-2,634,2,-5,12,-6,1},
    {9.96f,38,2,701,7,7,11,-2,0},
    {10.36f,11,2,719,11,6,3,2,1},
    {10.84f,6,1,718,12,-7,4,-21,1},
    {11.24f,3,1,719,11,-10,4,-25,2},
    {11.54f,1,0,718,10,-9,2,-24,5},
    {11.94f,1,0,716,9,-6,2,-14,9},
    {12.21f,-1,2,715,10,-4,0,-4,12},
    {12.52f,-1,1,711,9,2,-3,9,5},
    {12.88f,1,-2,702,6,9,10,27,0},
    {13.27f,0,-1,702,5,8,12,24,0},
    {13.58f,0,0,706,4,5,9,15,4},
    {14.13f,0,0,716,3,0,4,-4,8},
    {14.65f,0,0,720,0,0,0,0,0},
    {15,0,0,720,0,0,0,0,0}
};
inline float track(float t,float Beat::*m){
    constexpr int count=int(std::size(beats));
    int j=0;
    while(j+2<count && t>beats[j+1].t)++j;
    const auto& a=beats[j];const auto& b=beats[j+1];
    const auto& l=beats[std::max(0,j-1)];const auto& h=beats[std::min(count-1,j+2)];
    float dt=b.t-a.t,q=std::clamp((t-a.t)/dt,0.f,1.f);
    float v0=(b.*m-l.*m)*dt/(b.t-l.t),v1=(h.*m-a.*m)*dt/(h.t-a.t);
    return blend(a.*m,b.*m,smooth(q))+q*(1-q)*((1-q)*v0-q*v1);
}
struct Target {float t;P left,right;};
// Relative to the belt. L denotes screen left at rest, the picking hand.
constexpr Target targets[]{
    {0,{-66,35,-14},{62,52,14}}, {.42f,{-64,30,-2},{76,36,8}},
    {.91f,{-17,18,52},{63,45,5}}, {1.43f,{-72,1,40},{61,54,6}},
    {1.83f,{-80,-6,44},{59,57,7}}, {2.32f,{-102,20,16},{66,54,14}},
    {atFrame(108),{-85,42,30},{68,42,25}},
    {atFrame(113),{-66,1,63},{72,38,29}},
    {atFrame(117),{-49,-38,76},{76,30,30}},
    {atFrame(122),{-29,-54,84},{81,28,30}},
    {atFrame(128),{-27,-57,88},{80,27,41}},
    {atFrame(132),{-30,-52,95},{64,25,66}},
    {atFrame(136),{-41,-34,97},{55,21,81}},
    {atFrame(140),{-76,8,78},{50,18,92}},
    {atFrame(144),{-86,34,70},{45,19,98}},
    {atFrame(149),{-69,52,79},{43,20,105}},
    {atFrame(153),{-58,56,111},{38,20,109}},
    {atFrame(157),{-50,53,127},{32,20,113}},
    {atFrame(161),{-48,45,115},{26,21,114}},
    {atFrame(166),{-38,39,110},{21,23,112}},
    {atFrame(172),{-38,37,111},{17,23,113}},
    {atFrame(178),{-37,38,115},{17,25,111}},
    {atFrame(184),{-40,47,126},{23,28,103}},
    {atFrame(189),{-35,56,129},{32,33,90}},
    {atFrame(194),{-25,69,130},{48,45,78}},
    {atFrame(198),{-23,64,126},{65,47,69}},
    {atFrame(202),{-9,27,107},{71,48,59}},
    {atFrame(206),{14,6,103},{80,45,40}},
    {atFrame(211),{15,-11,94},{82,43,21}},
    {atFrame(216),{-8,-30,76},{80,48,8}},
    {6.58f,{-30,-62,54},{56,59,-6}}, {6.93f,{-47,-65,60},{54,58,-9}},
    {7.53f,{-50,-69,57},{58,57,-6}}, {7.83f,{-68,-49,53},{65,46,0}},
    {8.18f,{-100,8,51},{75,48,11}}, {8.56f,{-112,-14,24},{65,31,46}},
    {9.18f,{-111,-24,-4},{87,35,24}}, {9.85f,{-63,45,-35},{53,60,-1}},
    {10.42f,{-27,41,-58},{31,47,-55}}, {11.73f,{-27,35,-58},{25,42,-56}},
    {12.07f,{-42,35,-34},{45,34,-34}}, {12.34f,{-65,34,18},{62,32,17}},
    {12.62f,{-32,-7,90},{-14,-1,86}}, {12.91f,{-18,-49,119},{-14,-37,120}},
    {13.46f,{-19,-49,119},{-15,-37,120}}, {13.95f,{-13,13,71},{-4,18,75}},
    {14.54f,{-8,55,55},{8,55,55}}, {15,{-8,55,55},{8,55,55}}
};
inline P reach(float t,int i) {
    constexpr int n=int(std::size(targets));
    int j=0;
    while(j<n-2 && t>targets[j+1].t)++j;
    auto get=[&](int idx){return i?targets[idx].right:targets[idx].left;};
    float q=std::clamp((t-targets[j].t)/(targets[j+1].t-targets[j].t),0.f,1.f);
    P a=get(j),b=get(j+1);
    P start=(b-get(std::max(j-1,0)))*.34f,finish=(get(std::min(n-1,j+2))-a)*.34f;
    return mix(a,b,smooth(q))+(start*(1-q)-finish*q)*(q*(1-q));
}
}

void Model::tulipPose(const Frame& f,Rig& r) {
    using namespace tulips;
    const bool entry=f.scene==Scene::TulipEntry && f.pose.age<duration(f.scene);
    tulipAge=entry?float(f.pose.age):-1;
    const float t=tulipAge;
    if(entry)r=solve({f.pose,Scene::Idle});
    float rest=1-r.amount;
    // Square up the asymmetric classic stance. Keep shared gaze, stride,
    // breathing and seated offsets in the same coordinates as other skins.
    r.yaw+=13*rest;r.tilt+=2*rest;r.twist-=3*rest;r.skirt-=1.9f*rest;
    r.belt.x-=7*rest;
    r.chin.x+=1.8f*rest;
    tulipSpin=span(t,7.67f,8.43f,9.31f,10.32f);
    tulipTogether=entry?rise(t,13.75f,14.53f):smooth(rest);
    tulipBasketWeight=entry?1-span(t,9.72f,10.35f,13.69f,14.46f):r.caseScale;
    tulipFlowerWeight=span(t,atFrame(147),atFrame(152),13.69f,14.25f);
    tulipBlink=span(t,11.24f,11.34f,11.36f,11.48f);
    if(!entry)return;
    const float w=1-rise(t,14.05f,14.85f);
    float drop=track(t,&Beat::drop);
    flight.slide=track(t,&Beat::x);
    r.yaw=blend(720+r.yaw,track(t,&Beat::yaw),w);
    r.look=track(t,&Beat::look);
    r.tilt=blend(r.tilt,track(t,&Beat::tilt),w);
    // Pitch is measured from the crown and the visible eye line. During
    // the reach her gaze stays on the flower as her torso turns beneath it.
    float down=span(t,atFrame(115),atFrame(130),atFrame(147),atFrame(164));
    float focus=span(t,atFrame(119),atFrame(145),atFrame(195),atFrame(210));
    r.nod=blend(r.nod,(track(t,&Beat::pitch)+10*down+7*focus)/25,w);
    r.twist=blend(r.twist,track(t,&Beat::lean),w);
    r.skirt+=-.23f*track(t-.14f,&Beat::lean)-5*tulipSpin*std::sin(7*t);
    r.belt.y+=ratio*drop;
    tulipBend=track(t,&Beat::bend);
    float tilt=tulipBend*tau/360;
    V head=r.belt+V{-6,-97*std::cos(tilt)}.turn(r.twist)*ratio+V{0,r.breath};
    r.chin=garden::mix(r.chin,head,w);
    // Retreat just enough to fit the flowers and the travelling step,
    // then come closer for the head tilt without clipping her heels.
    // The camera closes in as she straightens. Scale around the sole
    // plane, then ease back out for the travelling turn.
    float approach=span(t,atFrame(202),atFrame(211),atFrame(236),atFrame(263));
    flight.zoom=.952f+.074f*approach+.186f*rise(t,9.47f,10.71f)-.138f*rise(t,13.55f,14.93f);
}

void Model::tulipPlant(const Rig& r,int i,P& hip,P& knee,P& ankle) {
    using namespace tulips;
    const float d=i?1.f:-1.f,t=tulipAge,rest=1-r.amount;
    P toe=i?P{106,386,-28}:P{87,411,10};
    P bend=i?P{108,319,4}:P{84,324,10};
    if(t>=0) {
        const float take=rise(t,.05f,1.19f),cross=span(t,6.69f,7.41f,7.75f,8.07f);
        float lift=span(t,i?.53f:0,i?.79f:.25f,i?.83f:.3f,i?1.17f:.66f);
        float hop=tulipSpin*(i?.5f+.5f*std::sin(t*8):.5f-.5f*std::sin(t*8));
        P planted{95+d*blend(29+6*take,15,cross),410-29*lift-32*hop,d*(19+6*cross)};
        planted.x+=d*(1-take)*18;
        planted.z-=24*lift;
        float show=1-rise(t,9.27f,10.61f);
        toe=mix(toe,planted,show);
        P q=(toe-hip)*.52f+hip;
        q.z+=15+21*lift+8*hop;
        q.x-=d*4;
        bend=mix(bend,q,show);

        // The foot on screen right stays planted. The other heel draws in
        // behind the skirt and the knee leads as the gardener stands up.
        // Solve depth from the two link lengths, keeping the projected toes
        // fixed even while the shoulders turn to the basket.
        float plant=span(t,atFrame(96),atFrame(111),atFrame(210),atFrame(230));
        if(plant>0){
            float drop=hip.y-231;
            float fold=smooth((drop-6)/173);
            float tuck=rise(t,atFrame(111),atFrame(125));
            float trail=span(t,atFrame(100),atFrame(110),atFrame(116),atFrame(124))
                       +span(t,atFrame(193),atFrame(202),atFrame(206),atFrame(215));
            float footX=i?41.f:blend(-56.f,-18.f,tuck);
            const Rotation yaw(r.yaw),unturn(-r.yaw);
            P base=yaw.yaw(hip-pivot);
            float step=footX-flight.slide-base.x;
            float offset=step*.38f+d*5*fold+(i?0:trail*22);
            float lateral=step-offset;
            float height=blend(89.f-.43f*std::max(0.f,drop),i?-11.f:20.f,fold);
            if(!i)height=blend(height,87.f,trail*.86f);
            // Reserve enough vertical reach for both segments at toe-off.
            float low=410-hip.y-std::sqrt(std::max(0.f,95*95-lateral*lateral));
            float high=std::sqrt(std::max(0.f,93*93-offset*offset));
            height=std::min(high,std::max(low,height));
            float ahead=std::sqrt(std::max(0.f,93.f*93-height*height-offset*offset));
            P flex=hip+unturn.yaw({offset,height,ahead});
            float level=410-hip.y-height;
            float back=std::sqrt(std::max(0.f,95.f*95-lateral*lateral-level*level));
            P foot=flex+unturn.yaw({lateral,level,-back});
            bend=mix(bend,flex,plant);
            toe=mix(toe,foot,plant);
        }
    }
    ankle=mix(ankle,toe,rest);
    knee=mix(knee,bend,rest);
}

void Model::tulipArm(const Rig& r,int i,P& shoulder,P& elbow,P& wrist,P& fingers) {
    using namespace tulips;
    float d=i?1.f:-1.f,rest=1-r.amount,t=tulipAge;
    P belt=local(r.belt);
    P at=armhole[i].center;
    // Swing past the hem on either side, especially on the loaded side.
    float stride=r.gait.weight;
    P step{d*stride*14,0,0};
    if(!i)step.x-=stride*6;
    elbow=elbow+step*.5f;wrist=wrist+step;fingers=fingers+step;
    P palm{d*8.f,55+r.breath*.43f,55};
    if(t>=0)palm=mix(reach(t,i),palm,rise(t,14.32f,14.81f));
    P target=belt+palm;
    if(!i && t>=0){
        // Meet the rooted stem in world coordinates. Keep the wrist on
        // it while the knees and shoulders finish the weight transfer.
        P rooted=pivot+Rotation(-r.yaw).yaw(stem-P{flight.slide,0,0});
        target=mix(target,rooted,span(t,atFrame(145),atFrame(150),atFrame(153),atFrame(159)));
    }
    // Clear the front of the skirt as the shoulder passes over the lap.
    float follow=span(t,atFrame(180),atFrame(190),atFrame(197),atFrame(204));
    float forward=i?span(t,atFrame(124),atFrame(137),atFrame(183),atFrame(194)):follow;
    if(forward>0){
        float palmDepth=Rotation(r.yaw).yaw(target-belt).z;
        target=target+Rotation(-r.yaw).yaw({0,0,forward*std::max(0.f,(i?123.f:132.f)-palmDepth)});
    }
    P knuckles{-d*5,17,6};
    if(t>=0) {
        float show=span(t,12.26f,12.9f,13.42f,14.27f);
        P dir=i?P{6,17,2}:P{-13,10,5};
        if(!i){
            dir=mix(dir,{7,-12,12},span(t,atFrame(108),atFrame(117),atFrame(133),atFrame(142)));
            dir=mix(dir,{4,16,9},span(t,atFrame(135),atFrame(147),atFrame(193),atFrame(201)));
            dir=mix(dir,{3,-15,8},span(t,atFrame(197),atFrame(212),7.68f,8.3f));
        }
        dir=mix(dir,{i?-10.f:10.f,-8,11},show);
        knuckles=mix(dir,knuckles,tulipTogether);
    }
    P cuff=target-knuckles;
    P reach=cuff-at;
    P dir=reach.normal();
    float carry=span(t,atFrame(152),atFrame(163),atFrame(179),atFrame(189));
    P pole{d*.56f,.83f,-.52f};
    if(!i)pole=mix(pole,{-1.18f,.67f,.22f},carry);
    else pole=mix(pole,{1.f,.09f,.15f},span(t,atFrame(124),atFrame(138),atFrame(182),atFrame(196)));
    P out=(pole-dir*dir.dot(pole)).normal();
    float height=std::sqrt(std::max(0.f,52*52-reach.dot(reach)*.25f));
    P joint=at+reach*.5f+out*height;
    if(!i){
        joint=joint+Rotation(-r.yaw).yaw({-16*carry-10*follow,-3*carry,10*carry+30*follow});
    }
    P idle=belt+P{d*28,-3,16};
    joint=mix(joint,idle,tulipTogether);
    shoulder=at;
    elbow=mix(elbow,joint,rest);
    wrist=mix(wrist,cuff,rest);
    fingers=mix(fingers,cuff+knuckles*(1/.745f),rest);
}

bool Model::tulipHold(int i,P wrist,P grasp) {
    using namespace tulips;
    const float d=i?1.f:-1.f,t=tulipAge;
    const float offer=span(t,12.48f,12.89f,13.48f,14.07f);
    float flower=tulipFlowerWeight*(i?offer:1);
    float basket=tulipBasketWeight*(t>=0?(i?1:tulipTogether):(i?tulipTogether:1.f));
    if(i)basket*=1-freePalm;
    if(std::max(basket,flower)<.08f)return false;
    // A bare hand wraps around the stem or the bar. A small chain hangs
    // between the cuff and a ring on the middle finger.
    part(PixelArt::Skin);
    unsigned tone=0xffdfcd;
    P axis=Rotation(d*88*flower).roll({1,0,0});
    P down={-axis.y,axis.x,0};
    P outward{0,0,1};
    P base=grasp-down*4.2f+outward*4;
    P dir=(base-wrist).normal(),wide=(axis-dir*axis.dot(dir)).normal(),thick=wide.cross(dir);
    surface<14>(6,tone,[&](int j,float x,float z){
        constexpr float widths[]{3.8f,4.2f,5.4f,6.7f,6.7f,5};
        float h=j*.2f;
        return Mapped{mix(wrist,base,h)+wide*(widths[j]*x)+thick*(z*3.45f),0,0,1.08f};
    });
    for(int j=0;j<4;++j){
        float offset=(j-1.5f)*3.12f;
        P a=base+wide*offset;
        P b=grasp+axis*offset+down*(2.35f-.48f*std::abs(offset))+outward*4.1f;
        P c=grasp+axis*offset+down*(4.3f-.31f*std::abs(offset))+outward*.6f;
        P end=c-outward*3-down*2.52f;
        capsule(a,b,1.89f,1.72f,tone);oval(b,{1.71f,1.73f,1.71f},tone);
        capsule(b,c,1.69f,1.54f,tone);capsule(c,end,1.53f,1.17f,tone);
        if(j==1){
            P q=mix(a,b,.5f);
            capsule(q,q+(b-a).normal()*1.59f,1.98f,1.97f,0xb68d46);
            P ring=q+outward*1.92f;
            thread(wrist+outward*4.85f,ring,.3f,0xae8342);
            oval(ring,{.81f,.7f,.59f},0xfff5be);
        }
    }
    P thumb=base+wide*(-d*7.9f)+outward*1.1f;
    capsule(wrist+(base-wrist)*.38f,thumb,2.63f,2.21f,tone);
    capsule(thumb,thumb+down*5.2f-outward*3.5f,2.17f,1.47f,tone);
    return true;
}

void Model::tulipProps(const Rig& r) {
    using namespace tulips;
    float t=tulipAge;
    if(tulipBasketWeight>.02f){
        P held=tulipPalms[t>=0?1:0];
        P center=mix(held,(tulipPalms[0]+tulipPalms[1])*.5f,tulipTogether*(1-freePalm));
        float spin=tulipSpin*std::sin(7*t);
        float tilt=3.f*std::sin(2.4f*stageTime)-14*r.gait.weight*r.gait.swing;
        tilt-=16*span(t,atFrame(104),atFrame(116),atFrame(120),atFrame(130));
        tilt+=7*span(t,atFrame(130),atFrame(144),atFrame(182),atFrame(197));
        tilt-=19*span(t,atFrame(202),atFrame(212),atFrame(219),atFrame(237));
        Handle handle{center,Rotation(tilt-19*spin),Rotation(9*r.reach+7*spin),Rotation(-27*r.gait.weight)};
        tulipBasket(handle,tulipBasketWeight);
    }
    if(t>=0 && t<14.26f) {
        float offer=span(t,12.37f,12.95f,13.44f,14.24f);
        float sniff=span(t,5.84f,6.83f,7.52f,8.12f);
        // The unpicked stalk stays in the soil while the arm approaches.
        P fixed=pivot+Rotation(-r.yaw).yaw(stem-P{flight.slide,0,0});
        float held=rise(t,atFrame(150),atFrame(153));
        P p=mix(fixed,tulipPalms[0],held);
        P v=mix({0,-34,0},{20,-24,4},sniff);
        // Tip the flower along the sweep, lift it as the wrist turns up.
        float sweep=span(t,atFrame(153),atFrame(164),atFrame(193),atFrame(209));
        v=mix(v,Rotation(-r.yaw).yaw({22,-10,15}),sweep);
        v=mix(v,{-8,-36,6},offer);
        if(t<5.47f) {
            P foot=fixed+P{0,36,0};
            P bottom=p-P{0,-15,0};
            float k=1-rise(t,atFrame(153),atFrame(158));
            if(k>.01f)capsule(mix(bottom,foot,k),bottom,k*1.43f,1.1f,0x6d9c3b);
        }
        float pluck=span(t,atFrame(116),atFrame(144),atFrame(196),atFrame(212));
        tulipFlower(p,p+v,(1+.28f*offer+.19f*pluck)*(1-rise(t,13.69f,14.25f)));
    }
    if(t>=0){
        auto saved=turn;auto placement=flight;
        turn=Rotation(0);flight={};
        tulipMeadow(t);
        turn=saved;flight=placement;
    }
}
