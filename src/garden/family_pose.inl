namespace family {
struct Mark {float at; P p;};
inline P path(const Motion& m,std::initializer_list<Mark> keys){
    return {channel(m.t,keys,[](Mark k){return k.p.x;}),
            channel(m.t,keys,[](Mark k){return k.p.y;}),
            channel(m.t,keys,[](Mark k){return k.p.z;})};
}
}

// Same camera, two sets of costume textures. Resolve the two depth
// buffers before reducing to the desktop grid, so either hand can pass
// behind the hat and reappear in front without a window-order swap.
bool Model::embrace(Model& father,PixelArt& child,PixelArt& parent,unsigned* dst,int width,float age,bool fromRight,family::View camera){
    const family::Motion motion(age,fromRight,camera);
    const int raster=std::min(width,672);
    child.begin(raster);parent.begin(raster);
    int n=child.resolution();
    if(n!=parent.resolution())return false;
    Frame frame{};
    frame.pose.age=frame.pose.time=age;
    auto layer=[&](Model& model,PixelArt& style){
        Gdiplus::Bitmap canvasImage(n,n,4*n,PixelFormat32bppPARGB,reinterpret_cast<BYTE*>(style.source.data()));
        Gdiplus::Graphics ctx(&canvasImage);
        model.familyPose=&motion;
        model.draw(ctx,solve(frame),frame,float(n),style.source.data(),{},&style);
        model.familyPose=nullptr;
        style.finish();
    };
    layer(father,parent);layer(*this,child);
    // Keep the asymmetric costumes on the actual side seen in the run.
    // Only the father's authored profile and its depth field are reflected.
    if(fromRight){
        family::reflect(parent.result.data(),n);
        family::reflect(father.depth.data(),n);
    }
    for(int i=0;i<n*n;++i){
        unsigned back=parent.result[i];
        if(!back)continue;
        unsigned& front=child.result[i];
        if(!front || depth[i]*camera.emma+motion.emmaZ < father.depth[i]*camera.leo){
            front=back;
        }else if((front>>24)<255){
            // Preserve the translucent edges of tulle and wings.
            unsigned a=255-(front>>24);
            front=0xff000000u|((front&0xffffff)+((((back&0xff00ff)*a)>>8)&0xff00ff)+
                            ((((back&0xff00)*a)>>8)&0xff00));
        }
    }
    child.blit(dst,width);
    return true;
}

// Use the individual rigs until both actors reach the shared camera.
void Model::approach(PixelArt& style,unsigned* dst,const family::Step& step){
    int width=step.box.size;
    style.begin(std::min(width,672));
    int n=style.resolution();
    Gdiplus::Bitmap canvasImage(n,n,n*4,PixelFormat32bppPARGB,reinterpret_cast<BYTE*>(style.source.data()));
    Gdiplus::Graphics ctx(&canvasImage);
    Frame f{};
    f.pose.age=f.pose.time=blend(step.time,step.motion,step.pose);
    if(step.jog>0){
        auto& p=f.playPose;
        p.chase=p.jog=true;
        p.stride=step.stride;
        p.weight=step.jog;
        p.walk=step.turn<0?-1.f:1.f;
    }
    const family::Motion motion(step.motion,step.mirror,step.view);
    meeting=&step;
    familyPose=step.pose>0?&motion:nullptr;
    draw(ctx,solve(f),f,float(n),style.source.data(),{},&style);
    familyPose=nullptr;meeting=nullptr;
    style.finish();
    style.blit(dst,width);
    if(step.mirror && style.skin==Costume::Leo)family::reflect(dst,width);
}

void Model::familyView(bool father){
    const auto& h=*familyPose;
    float u=side/family::field;
    scale=u*(father?h.view.leo:h.view.emma)/ratio;
    float x=family::padX+(father?h.leoX:h.emmaX);
    if(h.reverse && !father)x=family::field-x;
    shift=V{x,family::padY+h.view.offsetY+(father?h.leoY:h.emmaY)}*u
         -V{484,453}*scale;
    if(meeting){
        auto& s=*meeting;
        float a=float(s.native)/s.box.size,b=float(s.stage)/s.box.size;
        V center{side*.5f,side*.5f};
        shift=mix(center*(1-a),center*(1-b)+shift*b,s.pose);
        scale=blend(side*a/canvas,scale*b,s.pose);
    }
}

void Model::familyBody(Rig& r){
    const auto& h=*familyPose;
    // She looks up, steps in, then turns her cheek toward the camera
    // before settling against the collar. Release the head before the hand.
    r.amount=1;r.gait={};r.belt={399,453};r.caseScale=0;
    r.yaw=h.track({{801,76},{826,65},{846,74},{857,88},{873,72},{891,68},
                   {942,68},{955,83},{965,87},{980,73}});
    r.twist=0;
    r.skirt=h.track({{836,0},{846,-4},{855,-1},{868,1},{942,1},{960,5},{980,0}});
    r.breath=1.8f*std::sin(.105f*(h.t-875));
    // Hold her head above her hips through the beckon. The first step
    // comes from the knee, the reach from the arms, then the chest follows.
    r.leanBack=h.track({{801,-.24f},{830,-.09f},{839,-.06f},{845,-.23f},{851,-.51f},{855,-.73f},{859,-.88f},
                        {875,-1.91f},{896,-2.15f},{934,-2.12f},{946,-1.32f},{957,-.87f},
                        {965,-1.31f},{980,-.53f}});
    r.tilt=h.track({{802,-4},{825,-1},{851,2},{862,6},{876,15},{896,11},{943,12},{954,2},{969,-3}});
    r.nod=h.track({{802,-.56f},{832,-.43f},{840,-.73f},{846,-.68f},{852,-.52f},{858,-.32f},{864,.27f},{876,.54f},
                   {891,.52f},{907,.50f},{932,.52f},{946,.19f},{958,-.47f},{969,-.54f},{985,-.14f}});
    r.look=h.track({{801,5},{828,12},{854,2},{861,-14},{874,-31},{894,-33},{940,-31},
                    {950,-8},{961,4},{985,8}});
    // Tuck the chin once the cheek reaches the collar. The brim then
    // covers the brow while the glove remains above the sleeve.
    r.nod+=.24f*(1-h.close)+.52f*h.close+.08f*h.settle;
    r.look-=16*h.close;
    r.leanBack+=.31f*h.close;
    r.tilt-=23*h.close;
    r.chin={399-18*h.close,291+r.breath+6*r.nod+5*h.close+2*h.settle};
    if(h.reverse){
        r.yaw=-r.yaw;r.look=-r.look;r.tilt=-r.tilt;r.skirt=-r.skirt;
        r.chin.x=798-r.chin.x;
    }
    playSmile=.8f*h.hold(835,853,944,980);
    tulipBasketWeight=tulipFlowerWeight=0;
    tulipBend=0;
    flight={};
}

void Model::familyLeg(int sideIndex,P& hip,P& knee,P& ankle,float& pitch){
    const auto& m=*familyPose;
    int i=m.reverse?1-sideIndex:sideIndex;
    float direction=m.reverse?-1.f:1.f;
    // The rear boot steps through first. The other follows on its toe
    // and stays there up to the push back at frame 946.
    float x=i?m.track({{801,153},{845,153},{849,225},{853,254},{963,254},{970,158},{985,151}}):
              m.track({{801,77},{838,77},{843,115},{846,143},{851,143},{855,166},{862,220},{944,220},
                       {950,181},{958,141},{965,130},{978,81},{985,80}});
    float lift=i?m.track({{846,0},{850,13},{854,0},{961,0},{967,19},{974,0}}):
                 m.track({{838,0},{842,13},{846,0},{855,0},{860,10},{865,0},
                          {945,0},{950,12},{958,0},{966,0},{971,13},{978,0}});
    pitch=i?m.track({{845,0},{848,-14},{852,4},{855,-3},{861,-7},{944,-7},{957,-3},{963,0},{967,-8},{978,0}}):
            m.track({{836,0},{841,-23},{846,-4},{851,-4},{855,-26},{869,-23},{945,-23},{952,-32},{958,-16},{976,0}});
    const float d=sideIndex?1.f:-1.f;
    float sine=std::sin(pitch*radians);
    float bottom=67.6f*std::cos(pitch*radians)-(pitch<=0?34.f:-8.f)*sine;
    P relative{direction*(x-m.emmaX)/m.view.emma,((i?512.f:534.f)-lift-m.emmaY)/m.view.emma-bottom,0};
    hip=pivot+P{d*15,23,-3};
    float lateral=d*19;
    ankle=pivot+P{lateral,relative.y,(relative.x-turn.c*lateral)/turn.s};
    // Bend the knees toward the front and take up slack as the hips dip.
    P joint=ankle+P{0,40*std::cos(pitch*radians),40*sine};
    P axis=(joint-hip).normal();
    float half=(joint-hip).length()*.5f;
    float bend=std::sqrt(std::max(24.f,103*103-half*half));
    // Yield onto the first boot before lifting the second. The knee
    // passes the ankle even while the toe stays on the floor.
    float step=m.hold(837,844,848,855);
    knee=hip+(joint-hip)*.49f+P{0,-axis.z,axis.y}*std::min(32.f,bend+(i?15:20)*step);
    // In the profile, the near knee sits just below the apron patch
    // and travels forward as she settles. Keep the boots on their marks.
    float weight=m.hold(848,863,946,962);
    float atX=(i?270.f:258.f)+(m.emmaX-267)*.63f;
    P bent=pivot+P{d*16,((i?398.f:403.f)-m.emmaY)/m.view.emma,
                    (direction*(atX-m.emmaX)/m.view.emma-turn.c*d*16)/turn.s};
    knee=knee+(bent-knee)*weight;
}

void Model::familyArm(int sideIndex,P& shoulder,P& elbow,P& wrist,P& fingers){
    const auto& m=*familyPose;
    int i=m.reverse?1-sideIndex:sideIndex;
    float direction=m.reverse?-1.f:1.f;
    // The near glove stays on the leather strap after her feet start
    // moving back. The far hand turns up just before she steps in.
    P origin{m.emmaX,m.emmaY,m.emmaZ};
    auto bone=[&](P camera){
        P delta=camera-origin;
        delta.x*=direction;
        return pivot+Rotation(-std::atan2(turn.s,turn.c)/radians).yaw(delta*(1/m.view.emma));
    };
    float d=i?1.f:-1.f;
    float lean=m.track({{802,5},{834,4},{840,3},{846,7},{852,12},{860,16},{878,31},
                         {895,36},{935,35},{953,18},{963,23},{984,9}});
    shoulder=pivot+P{direction*d*28,-79,lean};
    P start=origin+turn.yaw(shoulder-pivot)*m.view.emma;
    if(m.reverse)start.x=2*origin.x-start.x;
    P hand=i?family::path(m,{
        {801,{141,306,-25}},{816,{162,277,-27}},{832,{154,265,-36}},{840,{179,258,-46}},
        {844,{204,252,-50}},{848,{243,228,-54}},{852,{284,211,-52}},{855,{320,215,-54}},{863,{338,218,-36}},{875,{355,201,-34}},
        {937,{357,204,-34}},{951,{315,246,-37}},{961,{252,241,-45}},{968,{204,258,-41}},
        {977,{167,319,-20}},{987,{162,328,-17}}})
        :family::path(m,{
        {801,{132,311,33}},{810,{120,264,45}},{818,{112,236,39}},{835,{115,236,43}},
        {840,{129,240,48}},{845,{178,237,61}},{848,{205,237,75}},{852,{266,232,84}},
        {856,{330,230,70}},{862,{344,236,80}},{871,{342,236,104}},
        {886,{334,233,116}},{909,{334,234,115}},{939,{333,234,114}},
        {949,{330,236,111}},{954,{324,219,95}},{958,{299,185,75}},
        {964,{247,180,62}},{970,{215,204,47}},{977,{198,248,38}},{985,{164,317,31}}});
    P tip=i?family::path(m,{{802,{12,23,2}},{817,{28,-2,2}},{829,{24,-6,-4}},{840,{7,19,-4}},
                   {844,{24,2,-3}},{848,{25,-14,0}},{852,{14,-24,-2}},{858,{19,-21,-6}},{874,{22,-7,-18}},{945,{22,-7,-17}},
                   {958,{21,-4,-5}},{965,{19,10,3}},{983,{3,26,2}}}):
               family::path(m,{{801,{6,28,0}},{817,{23,-14,-10}},{837,{25,-11,-12}},
                    {845,{28,-13,-4}},{849,{30,-7,0}},{854,{27,-14,-3}},{859,{20,-24,-4}},{875,{23,-21,-5}},
                    {906,{28,-24,-1}},{939,{28,-23,-2}},{953,{28,-20,1}},{959,{29,-21,-4}},
                    {966,{19,-19,3}},{976,{27,-6,3}},{986,{10,26,1}}});
    // The shorter neck and higher bodice of Tulip put the resting
    // fingertips below her chin. The shared shoulder target stays fixed.
    if(tulip())hand.y+=(i?6.f:14.f)*m.hold(803,815,840,851);
    if(!i){
        hand.z+=m.hold(852,866,947,964)*37;
        hand.x-=5*m.close;
        hand.y-=5*m.close;
    }
    P fore=hand-start;
    P axis=fore.normal();
    P pole={-10,32,-d*29};
    float radius=std::sqrt(std::max(16.f,49*49-fore.dot(fore)*.25f));
    P joint=start+fore*.49f+(pole-axis*axis.dot(pole)).normal()*radius;
    if(!i){
        P tucked=origin+P{-24,-21,52};
        joint=joint+(tucked-joint)*m.hold(803,815,841,850);
        P onSleeve=hand+P{-32,31,-6};
        joint=joint+(onSleeve-joint)*m.hold(856,873,940,954);
    }
    elbow=bone(joint);wrist=bone(hand);fingers=bone(hand+tip);
}
