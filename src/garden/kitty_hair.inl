// Register the hair and headwear in the same 320 px portrait as the cheek
// surface. Each lock has its own depth, root, curl and yarn stitch spacing.
void Model::kittyHair(const Rig& r) {
    using namespace confection;
    const auto at=kittyPose(r);
    const float follow=entryAge>=0?welcome::hairLag(entryAge):-.118f*r.look;
    const P origin=at({});
    part(PixelArt::Hair);
    // Raise the underside of the plaits with the scalp. Leave open air
    // behind the forelocks where they turn in below the cheekbones.
    auto nape=[](P p){
        p.y-=10.6f*smooth((p.y+42)/28)*smooth((-p.z+3)/14);
        return p;
    };
    constexpr Profile cap[]{{-105,0,0,0},{-101,0,21,24,-3},{-92,0,32,35,-3},
               {-80,0,38,39,-5},{-68,0,41,42,-6},{-54,0,41,39,-9},
               {-43,0,39,33,-13},{-31,0,35,30,-13},{-21,0,29,25,-14},
               {-14,0,21,17,-15},{-11,0,9,10,-16},{-10,0,0,0,-15}};
    surface<40>(int(std::size(cap)),kittyFabric,[&](int j,float x,float z) {
        const auto& row=cap[j];
        P p{x*row.rx,row.y,row.z+z*row.rz};
        if(z>0)p.z-=16*z*smooth((p.y+78)/20);
        float ear=smooth((p.y+59)/14)*smooth((p.z+20)/14);
        p.x*=1-.19f*ear;
        p.z-=4*ear;
        return sample(at(nape(p)),160-92*x-3*z,plaits+78+(p.y+105)*1.73f,.46f);
    });
    // A parallel-transport frame keeps the twisted fibre pattern attached
    // to the curved lock, including at the temples and the nape. Light is
    // calculated in camera coordinates so the sheen moves during turns.
    // The crown turns fastest, so its outer lanes are closer together.
    constexpr float ranks[]{0,.07f,.126f,.169f,.21f,.256f,.32f,.405f,.49f,.58f,.668f,.756f,.846f,.925f,1};
    auto strand=[&](P a,P b,P c,P d,P guide,float width,float revolutions,
                    float phase,float light,int lane=0){
        const int steps=pixel->displaySize<=252?(lane?9:11):16;
        P line[17],across[17],normal[17];
        float length[17]{},sideKey[17],topKey[17],widths[17];
        P key{-.34f,-.35f,.873f};
        for(int j=0;j<=steps;++j){
            float t=float(j)/steps;
            if(!lane) {
                line[j]=cubic(a,b,c,d,t);
                widths[j]=width*(.86f+.17f*std::sin(3.14f*t))*(1-smooth((t-.86f)/.174f));
            } else {
                // The centre part runs down the back. Each pair fans out
                // above the part, then sweeps down to the same tied tuft.
                float rank=ranks[std::abs(lane)-1];
                float sweep=1.10f-1.69f*smooth(rank/.33f);
                float angle=t*(1.43f-.55f*rank)*(1.f+sweep*(1-t));
                float root=-100.f+84.f*rank;
                float start=root-8.f+31.f*smooth(rank/.29f)-16.f*smooth((rank-.66f)/.34f);
                float elbow=-76.f+63.f*smooth((rank+.05f)/.87f);
                float end=-36.f+12.f*rank;
                float h=1-t;
                float y=h*h*(root*h+3*start*t)+t*t*(3*elbow*h+end*t);
                y=std::clamp(y,-103.f,-11.f);
                int row=0;
                while(cap[row+1].y<y)++row;
                float f=(y-cap[row].y)/(cap[row+1].y-cap[row].y);
                auto field=[&](float Profile::*member){
                    return blend(cap[row].*member,cap[row+1].*member,f);
                };
                float side=std::copysign(1.f,float(lane));
                float rx=field(&Profile::rx);
                line[j]={side*(rx*std::sin(angle)-1.29f),y,field(&Profile::z)-std::cos(angle)*field(&Profile::rz)};
                widths[j]=(4.72f+1.17f*std::sin(3.14f*t))*(1-.34f*smooth((t-.66f)/.34f));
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
            float v=9+length[j]*scaleY+1.18f*x+2.1f*x*x+phase;
            float contact=smooth((t-.01f)/.16f)*(1-.28f*smooth((t-.83f)/.17f));
            P p=line[j]+(across[j]*x+normal[j]*(z*(lane?.89f:1.15f)))*widths[j];
            if(lane){
                contact=.6f+.4f*smooth(t/.19f)-.30f*smooth((t-.82f)/.18f);
                p.x*=1-.17f*smooth((p.z+22)/17);
                p.z-=3.2f*smooth((p.z+31)/15);
                p=nape(p);
            }
            return sample(at(p),1+u*45,v,light*(.39f+.61f*contact)*(1-.41f*x*x*x*x));
        },12,true);
    };
    // Bundles leave the centre part in opposite directions, turning down
    // towards the two small ribbons instead of ending on a round cap.
    for(int s:{-1,1})for(int j=1;j<=int(std::size(ranks));++j)
        strand({},{},{},{},{0,0,-1},0,8.6f-.31f*j,
               float(7*j%13),.89f,s*j);
    struct Fringe {P a,b,c,d;float radius;};
    // Track the part in the 6.38 s close-up. The outer cords tuck behind
    // the ears. Five longer sweeps carry the clips on the right.
    constexpr Fringe locks[]{
        {{122,70,17},{87,83,29},{58,132,20},{63,196,6},8.5f},
        {{131,65,24},{95,86,33},{84,145,29},{65,184,16},9.6f},
        {{137,64,30},{111,84,39},{101,144,34},{72,184,22},10.6f},
        {{144,61,31},{127,84,43},{120,144,39},{76,178,29},10.4f},
        {{151,60,31},{150,95,45},{134,143,39},{91,174,32},10.2f},
        {{196,69,17},{233,93,35},{251,141,19},{248,184,10},9.3f},
        {{188,66,24},{217,100,39},{227,137,27},{246,174,18},9.6f},
        {{182,63,29},{198,113,42},{220,145,32},{244,176,24},10.4f},
        {{172,61,31},{178,110,44},{208,153,40},{239,178,29},10.2f},
        {{162,61,33},{157,114,47},{195,157,43},{222,181,34},10.2f},
        {{155,62,35},{137,113,45},{175,163,44},{203,179,39},10.3f},
        {{149,63,34},{133,108,41},{153,159,42},{182,181,37},9.2f}
    };
    auto coord=[](P q){return P{(q.x-160)*.408f,(q.y-306)*.408f,q.z};};
    // Recess the base beneath the lifted fringe. The visible gaps
    // between individual cords remain in shadow.
    surface<40>(11,kittyFabric,[&](int j,float x,float z){
        float t=j*.1f;
        float v=67+t*(63+50*smooth((x+.43f)*1.2f)+50*smooth((-x-.25f)*1.8f));
        float w=54+44*std::sin(t*1.99f),u=160+x*w;
        return sample(at(coord({u,v,4+(26+6*t)*z})),u,v,.44f+.12f*z);
    },10);
    // One loose end follows a nod. The ribbon-bound bundle stays
    // against the temple as the free tip clears the eyebrow.
    float drop=smooth((r.nod-.035f)/.33f);
    for(int i=0;i<int(std::size(locks));++i){
        auto l=locks[i];
        bool loose=i+1==int(std::size(locks));
        float drift=follow*(loose?.56f:.15f);
        P tip=coord(l.d)+P{drift,0,.8f};
        if(loose)tip=tip+P{-3*drop,10.2f*drop,4.6f*drop};
        strand(coord(l.a)+P{0,1.8f,-6.6f},coord(l.b)+P{0,0,1.35f},
               coord(l.c)+P{drift*.32f,-1,4.7f},tip,
               {0,0,1},l.radius*.418f,5.94f+.23f*(i%3),float(i*3%13),.964f);
    }
    strand({12,-61,45},{23,-50,44},{33,-53,34},{38,-45,27},
           {0,0,1},3.45f,3.38f,2,.98f);
    for(int i=0;i<2;++i) {
        P a={19.8f+i*5.25f,-51.7f+i*1.9f,45.1f-2.7f*i};
        P b=a+P{5.8f,-7.9f,-.8f};
        P mid=(a+b)*.5f+P{.3f,0,1.28f};
        capsule(at(a),at(mid),2.28f,2.54f,0x923657);
        capsule(at(mid),at(b),2.54f,2.26f,0x923657);
        capsule(at(a+P{0,0,.8f}),at(mid+P{0,0,.89f}),1.93f,2.16f,0xc65e88);
        capsule(at(mid+P{0,0,.89f}),at(b+P{0,0,.78f}),2.16f,1.89f,0xd97598);
    }
    for(float s:{-1.f,1.f}){
        // Wrap the temple hair over the upper edge of the button. The
        // shorter strand ends just in front of the exposed ear lobe.
        strand({s*29,-81,30},{s*32,-55,32},{s*36,-58,-1},
               {s*34,-34.7f,2},{s,.1f,.2f},4.1f,5.2f,3,.84f);
        strand({s*28,-79,31},{s*37,-52,44},{s*34,-59,18},
               {s*34,-39,7},{s,.2f,.19f},4.9f,7.4f,0,.92f);
        strand({s*25,-77,32},{s*28,-53,42},{s*29,-58,21},
               {s*31,-46,15},{s,.15f,.27f},5.1f,6.2f,1,.88f);
        // In the 10 s front view the short outer lock ends above the
        // turned-up tip. The longer one clears the jaw below the pins.
        // Limit inertia so a sharp look cannot push its tip into the chin.
        float lag=std::clamp(follow*.48f,-1.6f,1.6f);
        // At desktop scale two outline pixels would close the gap.
        // Give just the bend extra clearance before rasterisation.
        float clearance=1.4f+4.9f*smooth((336.f-pixel->displaySize)/168.f);
        strand({s*35,-44,16},{s*41,-30,11},{s*39,-10,15},
               {s*29+.54f*lag,-10,21},{s*.22f,0,1},3.34f,5.22f,6,.95f);
        auto curl=[&](float t) {
            // Match the tangents across the bend in all three dimensions.
            P bend{s*(34.1f+.57f*clearance),-24,15.2f},tangent{-s*1.15f,9,2.3f};
            if(t<.6f)return cubic({s*28.5f,-54.7f,31},{s*33,-45,16},
                                   bend-tangent,bend,t/.6f);
            return cubic(bend,bend+tangent*(2.f/3),{s*(27+clearance),-3.1f,23.7f},
                         {s*(16.2f+.24f*clearance)+lag,-7.9f,32.3f},(t-.6f)*2.5f);
        };
        P ring[21],rib[21],outward[21];
        float arc[21]{};
        P guide{0,0,1};
        for(int j=0;j<=20;++j) {
            float t=j*.05f;
            ring[j]=curl(t);
            P axis=(curl(t+.005f)-curl(t-.005f)).normal();
            rib[j]=axis.cross(guide).normal();
            guide=outward[j]=rib[j].cross(axis);
            if(j)arc[j]=arc[j-1]+(ring[j]-ring[j-1]).length();
        }
        surface<12>(21,kittyFabric,[&](int j,float x,float z) {
            float t=j*.05f;
            float rad=(3.72f+.35f*std::sin(3.14f*t))*(1-.37f*smooth((t-.82f)/.17f))*(1-smooth((t-.95f)/.05f));
            P n=rib[j]*x+outward[j]*z;
            float lit=turn.yaw(at(n)-origin).dot({-.24f,-.42f,.88f});
            float v=8+arc[j]*2.15f-3.45f*x*s+2.35f*x*x;
            return sample(at(ring[j]+n*rad),2+44*std::clamp(.11f+.9f*lit,0.f,1.f),v,
                          (.76f+.27f*smooth((t-.16f)/.49f))*(1-.27f*x*x*x*x));
        },12,true);
        float swing=1.1f*std::sin(2.42f*stageTime+s)+r.gait.weight*(3+2*r.gait.trail);
        for(int j=0;j<4;++j){
            constexpr P ends[]{{56,-29,-35},{56,-21,-34},{50,-14,-29},{42,-11,-23}};
            auto tip=ends[j];
            tip.x=tip.x*s-follow*.56f;
            tip.y+=swing+s*follow*.63f;
            P knot{35*s,-30,-25+3.f*j};
            auto tuft=[&](float t){
                return cubic(knot,knot+P{5*s,10,-3},tip+P{-6*s,11.f-j*2.3f,-5},tip,t);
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
                float rad=(3.8f+.41f*t)*(1-smooth((t-.913f)/.087f));
                P mid=axis[l]+(normal[l]*x+binormal[l]*z)*rad;
                float lit=turn.yaw(at(normal[l]*x+binormal[l]*z)-origin).dot({-.32f,-.37f,.86f});
                return sample(at(mid),7+37*std::max(0.f,lit),8+t*47+3.1f*x+2.1f*x*x,.91f-.1f*x);
            },10,true);
        }
        strand({1*s,-25,-21},{13*s,-17,-27},{26*s,-22,-31},{36*s,-31,-28},
               {0,0,-1},4.1f,5.4f,3,.82f);
        // Gather the lowest plaits under the band behind the upper ear.
        for(int i=0;i<3;i++)
            strand({s*34,-56,-4.f-6*i},{s*41,-43,-10.f-6*i},{s*36,-35,-17.f-5*i},
                   {s*36,-27,-22.f-3*i},{s,0,-.3f},3.28f,4.6f,float(i*4),.79f);
        P knot{39.f*s,-25.f,-26};
        ribbon(at(knot),at({.56f,-.13f,.82f*s})-at({}),at({.15f,.97f,-.12f})-at({}),11.8f,0xd17393,0xffb4cc);
    }
    part(PixelArt::Hat);
    // Both edges of the band lean forward over the part. The front
    // flounce is a strip with real folds across its width, not a line.
    auto band=[&](float a,float v,float extra){
        float x=std::sin(a),h=std::cos(a);
        float z=-19+v*34+h*(8+12*v)-x*x*(5+6*v)+4.8f*v*x*x;
        float radius=1.f-.000137f*(z+2)*(z+2);
        return at({x*(45.f*radius+extra),-55-h*(54.f*radius+extra)+(7*v+2)*x*x,z});
    };
    constexpr float arc=1.695f;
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
        auto lacePoint=[&](float a,int j) {
            float t=j*.25f;
            float wave=std::cos(a*17.4f+.17f*t);
            P p=band(a,v,0);
            float h=std::cos(a),x=std::sin(a);
            float ripple=std::sin(a*17.4f);
            if(v) {
                // The visible edge turns back on itself at each pleat.
                float rise=.64f+(t-.58f)*5.4f+(1.8f+1.6f*t)*wave;
                float fold=2.05f*ripple;
                P edge{x*(44.9f+rise)+h*fold,-52-h*(52.1f+rise)+x*fold+6*x*x,
                       9+19*h+9*t+3.1f*wave-2.45f*ripple};
                P point=p+(at(edge)-p)*smooth(t*2.5f);
                return project({point,0,0,.65f+.23f*t+.09f*wave-.17f*ripple});
            }
            float rise=t*(3.6f+1.5f*wave+3.f*std::abs(x))-1.1f;
            float offset=t*(7.3f+3.5f*ripple)+std::sin(t*3.14159f)*2;
            float fold=1.94f*t*ripple;
            return project({p+at({x*rise+h*fold,h*(-rise+.18f*offset)+x*fold,-offset})-at({}),
                          0,0,.835f+.062f*wave-.128f*ripple+.055f*t});
        };
        Vertex last[5];
        for(int i=0;i<=128;++i) {
            float a=(i-64)*arc/64;
            Vertex cur[5];
            for(int j=0;j<=4;++j)cur[j]=lacePoint(a,j);
            if(i)for(int j=0;j<4;++j){
                auto color=j==3?0xfffbef:j==0?0xcca6b3:0xf9e6e4;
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
                    float a=.56f+.37f*(i+t);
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
                   0xffedea,[&](P p,float x,float) {
            float base=smooth((p.y+109)/31);
            float lum=.897f-.17f*base+.038f*x+.017f*std::cos(x*23)*base;
            return Mapped{at({s*p.x,p.y-2,2+s*p.z}),0,0,lum};
        });
    }
    // Bias the knot toward the ear. The inner lobe climbs above the
    // forehead while the outer lobe wraps down behind the white trim.
    auto loop=[&](P p) {
        return at({35+.808f*p.x-.51f*p.y+.13f*p.z,-94+.58f*p.x+.84f*p.y,
                   24-.13f*p.x+.08f*p.y+p.z});
    };
    for(float s:{-1.f,1.f}){
        surface<20>(10,0xdb6587,[&](int j,float x,float z) {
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
