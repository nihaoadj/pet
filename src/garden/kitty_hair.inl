// Register the hair and headwear in the same 320 px portrait as the cheek
// surface. Each lock has its own depth, root, curl and yarn stitch spacing.
void Model::kittyHair(const Rig& r) {
    using namespace confection;
    const auto at=kittyPose(r);
    const float follow=entryAge>=0?welcome::hairLag(entryAge):-.118f*r.look;
    const P origin=at({});
    part(PixelArt::Hair);
    constexpr Profile cap[]{{-105,0,0,0},{-101,0,21,24,-3},{-92,0,32,35,-3},
               {-80,0,38,39,-5},{-68,0,41,42,-6},{-54,0,41,39,-9},
               {-43,0,39,33,-13},{-31,0,35,30,-13},{-21,0,29,25,-14},
               {-14,0,21,17,-15},{-11,0,9,10,-16},{-10,0,0,0,-15}};
    surface<40>(int(std::size(cap)),kittyFabric,[&](int j,float x,float z) {
        const auto& row=cap[j];
        P p{x*row.rx,row.y,row.z+z*row.rz};
        float v=103+(p.y+105)*1.39f;
        if(z>0)p.z-=16*z*smooth((p.y+78)/20);
        float ear=smooth((p.y+59)/14)*smooth((p.z+20)/14);
        p.x*=1-.19f*ear;
        p.z-=4*ear;
        return sample(at(p),166-64*x-5*z,plaits+v,.58f+.09f*std::abs(z));
    });
    // A parallel-transport frame keeps the twisted fibre pattern attached
    // to the curved lock, including at the temples and the nape. Light is
    // calculated in camera coordinates so the sheen moves during turns.
    auto strand=[&](P a,P b,P c,P d,P guide,float width,float revolutions,
                    float phase,float light,int lane=0){
        constexpr int steps=16;
        P line[steps+1],across[steps+1],normal[steps+1];
        float length[steps+1]{},sideKey[steps+1],topKey[steps+1],widths[steps+1];
        P key{-.34f,-.35f,.873f};
        for(int j=0;j<=steps;++j){
            float t=float(j)/steps;
            if(!lane) {
                line[j]=cubic(a,b,c,d,t);
                widths[j]=width*(.86f+.17f*std::sin(3.14f*t))*(1-smooth((t-.86f)/.174f));
            } else {
                // Sample the same sections as the scalp. Varying the
                // angle down the head draws the parting into a soft V.
                float u=.82f+t*9.75f;
                int row=int(u);
                auto field=[&](float Profile::*member){
                    return blend(cap[row].*member,cap[row+1].*member,u-row);
                };
                float angle=(std::abs(lane)-.5f)*.191f;
                angle+=.19f*std::sin(2*angle)*std::sin(3.14f*(t-.54f));
                float sideX=std::copysign(std::sin(angle),float(lane));
                float rx=field(&Profile::rx);
                line[j]={sideX*rx,field(&Profile::y),field(&Profile::z)-std::cos(angle)*field(&Profile::rz)};
                widths[j]=rx*(.108f+.016f*std::sin(t*3.14f))*(1-smooth((t-.87f)/.14f));
            }
            if(j)length[j]=length[j-1]+(line[j]-line[j-1]).length();
        }
        for(int j=0;j<=steps;++j) {
            P axis=(line[std::min(j+1,steps)]-line[std::max(j-1,0)]).normal();
            across[j]=axis.cross(guide).normal();
            guide=normal[j]=across[j].cross(axis);
            sideKey[j]=turn.yaw(at(across[j])-origin).dot(key);
            topKey[j]=turn.yaw(at(guide)-origin).dot(key);
        }
        float scaleY=16*revolutions/length[steps];
        surface<12>(steps+1,kittyFabric,[&](int j,float x,float z) {
            float t=float(j)/steps;
            float u=std::clamp(.20f+.765f*(sideKey[j]*x+topKey[j]*z),0.f,1.f);
            float v=11+length[j]*scaleY+5.2f*x+phase;
            float contact=smooth((t-.01f)/.16f)*(1-.28f*smooth((t-.83f)/.17f));
            P p=line[j]+(across[j]*x+normal[j]*(z*(lane?.89f:1.15f)))*widths[j];
            if(lane){
                // Tuck the outer cords under the lacing and around the
                // back of the ear, including the full cord radius.
                p.x*=1-.255f*smooth((p.z+22)/14);
                p.z-=3.6f*smooth((p.z+30)/15);
            }
            return sample(at(p),1+u*45,v,light*(.39f+.61f*contact)*(1-.37f*x*x*x*x));
        },12,true);
    };
    // Bundles leave the centre part in opposite directions, turning down
    // towards the two small ribbons instead of ending on a round cap.
    for(int s:{-1,1})for(int j=1;j<=8;++j) {
        float angle=(j-.5f)*.191f;
        strand({},{},{},{},{s*std::sin(angle),0,-std::cos(angle)},0,9.1f-.12f*j,
               float(5*j%12),.67f,s*j);
    }
    struct Fringe {P a,b,c,d;float radius;};
    // The part is left of the midline. Longer locks sweep across the
    // right brow and the two clips, with the short lock ending over the nose.
    constexpr Fringe locks[]{
        {{132,69,28},{101,78,35},{67,122,19},{65,193,10},7.2f},
        {{145,66,31},{107,80,36},{78,132,29},{68,183,15},8.5f},
        {{149,67,35},{112,93,41},{118,132,39},{77,176,27},10.3f},
        {{152,63,33},{122,89,42},{132,133,42},{95,167,34},10.4f},
        {{158,64,32},{178,79,36},{247,98,18},{252,177,17},8.6f},
        {{167,63,30},{190,83,35},{240,112,24},{251,178,21},8.9f},
        {{175,66,33},{196,120,38},{222,114,30},{247,171,23},10.4f},
        {{177,66,36},{171,112,44},{230,139,32},{246,177,25},10.3f},
        {{150,68,34},{121,91,47},{127,142,50},{173,180,40},10.3f},
        {{150,65,36},{131,99,49},{152,149,48},{202,171,40},10.7f},
        {{158,65,35},{147,101,49},{168,145,46},{217,166,35},10.4f},
        {{168,66,35},{164,102,46},{191,146,42},{234,170,29},10.2f}
    };
    auto coord=[](P q){return P{(q.x-160)*.408f,(q.y-306)*.408f,q.z};};
    // Recess the base beneath the lifted fringe. The visible gaps
    // between individual cords remain in shadow.
    surface<40>(11,kittyFabric,[&](int j,float x,float z){
        float t=j*.1f;
        float v=65+t*(63+50*smooth((x+.43f)*1.2f)+50*smooth((-x-.25f)*1.8f));
        float w=54+44*std::sin(t*1.99f),u=160+x*w;
        return sample(at(coord({u,v,4+32*z})),u,v,.44f+.12f*z);
    },10);
    // The loose end rests under the part. When she dips her head over
    // her hand it swings free of the forehead, still clear of the bridge.
    float drop=smooth((r.nod-.035f)/.33f);
    strand({-8,-90,35},{-17,-70,43},{-1,-57,43.6f+2.2f*drop},
           {6+.32f*follow-3*drop,-50.6f+11.9f*drop,37.5f+3.6f*drop},
           {0,0,1},4.35f,7.9f,3.2f,.97f);
    for(int i=0;i<int(std::size(locks));++i){
        auto l=locks[i];
        float lift=3.6f+(i==8 || i==3?2.1f:0);
        float drift=follow*(i==8?.61f:.23f);
        strand(coord(l.a),coord(l.b)+P{0,-3,lift},
               coord(l.c)+P{drift*.36f,-1,lift+1.6f},
               coord(l.d)+P{drift,1.1f,2.1f},
               {0,0,1},l.radius*.418f,7.3f+.37f*(i%3),float(i*5%11),1.015f);
    }
    // Enamel clips rise just above the two sloping locks.
    for(int i=0;i<2;++i) {
        P a=coord({201.f+13*i,168.f+6*i,48.7f-i*2.3f}),b=a+P{5,-9,.3f};
        capsule(at(a),at(b),2.4f,2.05f,0x953857);
        capsule(at(a+P{-.15f,-.35f,1}),at(b+P{-.15f,0,.9f}),1.91f,1.6f,0xc25c87);
        thread(at(a+P{.2f,-2,2.7f}),at(b+P{-.2f,1,2.5f}),.44f,0xe890ad);
    }
    for(float s:{-1.f,1.f}){
        // Wrap the temple hair over the upper edge of the button. The
        // shorter strand ends just in front of the exposed ear lobe.
        strand({s*29,-81,30},{s*35,-55,32},{s*38,-58,-1},
               {s*34,-34.7f,2},{s,.1f,.2f},4.8f,7.6f,3,.86f);
        strand({s*28,-79,31},{s*37,-52,44},{s*34,-59,18},
               {s*34,-39,7},{s,.2f,.19f},4.9f,7.4f,0,.92f);
        strand({s*25,-77,32},{s*28,-53,42},{s*29,-58,21},
               {s*31,-46,15},{s,.15f,.27f},5.1f,6.2f,1,.88f);
        // Curve around the ear, then forward across the cheek. Tips and
        // nape bows trail the head by a fraction of a second.
        auto curl=[&](float t) {
            return cubic({s*32,-59,32},{s*32,-40,14},{s*39,-5,9},{s*18+follow,-10.1f,33},t);
        };
        P ring[18],rib[18];
        for(int j=0;j<18;++j) {
            float t=j/17.f;
            ring[j]=curl(t);
            rib[j]=(curl(t+.01f)-curl(t-.01f)).cross({0,0,1}).normal();
        }
        surface<10>(18,kittyFabric,[&](int j,float x,float z) {
            float t=j/17.f,rad=(5.4f-.63f*t)*(1-smooth((t-.88f)/.13f));
            P p=ring[j]+(rib[j]*x+P{0,0,z*(1.f+.22f*std::sin(t*3.14f))})*rad;
            return sample(at(p),11+6.5f*x,label+7+t*88,.86f+.22f*z+.1f*std::cos(t*49-2.8f*x));
        },10,true);
        float swing=1.1f*std::sin(2.42f*stageTime+s)+r.gait.weight*(3+2*r.gait.trail);
        for(int j=0;j<4;++j){
            constexpr P ends[]{{50,-27,-37},{51,-16,-36},{45,-10,-27},{35,-7,-19}};
            auto tip=ends[j];
            tip.x=tip.x*s-follow*.56f;
            tip.y+=swing+s*follow*.63f;
            P knot{32*s,-30,-25+3.f*j};
            auto tuft=[&](float t){
                return cubic(knot,knot+P{3*s,11,-3},tip+P{-4*s,10.f-j*2.1f,-5},tip,t);
            };
            P axis[11],normal[11],binormal[11];
            for(int i=0;i<11;++i){
                float t=i*.1f;
                axis[i]=tuft(t);
                P dir=(tuft(t+.01f)-tuft(t-.01f)).normal();
                normal[i]=dir.cross({s,0,1}).normal();
                binormal[i]=dir.cross(normal[i]);
            }
            surface<10>(11,kittyFabric,[&](int l,float x,float z) {
                float t=l*.1f;
                float rad=(4.6f-.55f*t)*(1-smooth((t-.84f)/.17f));
                P mid=axis[l]+(normal[l]*x+binormal[l]*z)*rad;
                return sample(at(mid),11+6.5f*x,label+7+t*88,.87f+.15f*z+.075f*std::cos(24*t));
            },10,true);
        }
        P knot{39*s,-32,-26};
        ribbon(at(knot),at({.36f,-.45f,-.84f*s})-at({}),at({.23f,.94f,-.24f})-at({}),11.6f,0xd17393,0xffb4cc);
    }
    part(PixelArt::Hat);
    // Both edges of the band lean forward over the part. The front
    // flounce is a strip with real folds across its width, not a line.
    auto band=[&](float a,float v,float extra){
        float x=std::sin(a),h=std::cos(a);
        float z=-19+v*34+h*(8+12*v)-x*x*(5+6*v);
        float radius=1.f-.000137f*(z+2)*(z+2);
        return at({x*(45.f*radius+extra),-55-h*(54.f*radius+extra)+6*(v-.55f)*x*x,z});
    };
    constexpr float arc=1.615f;
    for(int j=0;j<48;++j) {
        float a=(j-24)*(arc/24),b=a+arc/24;
        for(int k=0;k<5;++k){
            float u=k*.2f,v=u+.2f;
            P p=band(a,u,0),q=band(a,v,0),m=band(b,u,0),n=band(b,v,0);
            float glow=.81f+.18f*std::cos(a)+.13f*std::sin(3.14f*u);
            facet(p,q,m,0xdb72a2,glow);facet(m,q,n,0xdb72a2,glow);
        }
    }
    for(float v:{0.f,1.f}){
        float s=v?1.f:-1.f;
        auto lacePoint=[&](float a,int j) {
            float t=j*.25f;
            float wave=std::cos(a*17.4f+.17f*t);
            P p=band(a,v,0);
            float h=std::cos(a),x=std::sin(a);
            float rise=v?t*(9.2f+3.4f*wave)-2.f : t*(3.6f+1.5f*wave)-1.1f;
            float offset=t*(7.3f+3.5f*std::sin(a*17.4f))+std::sin(t*3.14159f)*2;
            rise+=t*3.f*std::abs(x);
            if(v)offset+=6.5f*smooth((h+.1f)/.7f);
            float fold=1.94f*t*std::sin(a*17.4f);
            return project({p+at({x*rise+h*fold,h*(-rise+.18f*offset)+x*fold,s*offset})-at({}),
                          0,0,.835f+.062f*wave-.128f*std::sin(a*17.4f)+.055f*t});
        };
        Vertex last[5];
        for(int i=0;i<=128;++i) {
            float a=(i-64)*arc/64;
            Vertex cur[5];
            for(int j=0;j<=4;++j)cur[j]=lacePoint(a,j);
            if(i)for(int j=0;j<4;++j){
                auto color=j==3?0xfffafe:0xede4ed;
                triangle(last[j],cur[j],last[j+1],color,true);
                triangle(cur[j],cur[j+1],last[j+1],color,true);
            }
            std::copy(cur,cur+5,last);
        }
    }
    for(float s:{-1.f,1.f}) {
        for(int i=0;i<3;++i){
            for(float v:{0.f,1.f}) {
                auto cross=[&](float t){
                    float a=.56f+.34f*(i+t);
                    return band(a*s,blend(v,1-v,t),1.3f+v*.69f);
                };
                for(int j=0;j<5;++j)
                    thread(cross(j*.2f),cross((j+1)*.2f),1.57f,0x782d52);
            }
        }
        // The ears measure 94 by 100 texels with a broad, rounded outer
        // corner and a shorter inner edge hidden below the satin band.
        lathe<24>({{-118,41,0,0},{-117.6f,40,6,3},{-115,36.6f,11,5.4f},
                   {-111,33.6f,15.1f,8},{-105,30.8f,18.8f,10.1f},
                   {-99,29.5f,20.2f,12},{-91,30,19,13.4f},
                   {-83,33,14.9f,11},{-75,36,8.5f,8},{-72,36,0,0}},
                   0xfffbff,[&](P p,float x,float) {
            float base=smooth((p.y+109)/31);
            float lum=.897f-.17f*base+.038f*x+.017f*std::cos(x*23)*base;
            return Mapped{at({s*p.x,p.y-2,2+s*p.z}),0,0,lum};
        });
    }
    // Bias the knot toward the ear. The inner lobe climbs above the
    // forehead while the outer lobe wraps down behind the white trim.
    auto loop=[&](P p) {
        return at({34+.829f*p.x-.547f*p.y+.13f*p.z,-96+.54f*p.x+.84f*p.y,
                   24-.13f*p.x+.08f*p.y+p.z});
    };
    for(float s:{-1.f,1.f}){
        surface<20>(10,0xe77caa,[&](int j,float x,float z) {
            constexpr float widths[]{0,3,7,12,17,20,22,23,23.7f,24};
            constexpr float heights[]{3,5,7,9,11,11,10.4f,8,4,0};
            float u=widths[j],h=heights[j],pinch=std::cos(4*x)*(1-u*.038f);
            return Mapped{loop({s*u,h*x,6+z*(h*.63f-1.4f*pinch)}),0,0,
                      .87f+.18f*z-.12f*x-.10f*pinch+.13f*std::sin(5*x)};
        },20,true);
    }
    surface<16>(7,0xde6fa3,[&](int j,float x,float z) {
        constexpr float rad[]{0,4.6f,5.2f,5.2f,5.3f,4.9f,0};
        return Mapped{loop({x*rad[j],2.15f*j-6.45f,7+z*rad[j]}),0,0,1.04f+.12f*z-.1f*x};
    });
    P a=loop({4,5,1}),b=loop({9,4,1}),d=at({55,-55,13});
    facet(a,b,d,0x9e3b6a);thread(b,d,.84f,0xff9ab3);
}
