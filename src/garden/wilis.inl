// The face and costume use the native crops in wilis.png.

namespace tide {
Mapped uv(P p,float u,float v,float value=1) {
    return {p,u+texX-.5f,v+texY-.5f,value};
}
float falloff(float x,float y) {
    float f=std::max(0.f,1-x*x-y*y);
    return f*f;
}
}

void Model::prepareWilisMap(std::vector<unsigned>& pixels) {
    // Compensate for the grey-blue arena light. Preserve the lavender
    // shadows and the individual white pearl rims around the buttons.
    const auto original=pixels;
    for(int y=1;y<wilisHeight-1;++y)for(int x=1;x<wilisWidth-1;++x) {
        auto p=original.data()+y*wilisWidth+x;
        float face=(y<412 && x>113 && x<295)?smooth((y-208.f)/42):0;
        float eye=face*smooth((40.f-std::abs(std::abs(x-208)-54))/6)*smooth((40.f-std::abs(y-287))/6);
        auto channel=[&](int s) {
            auto get=[&](int offset){return float((p[offset]>>s)&255);};
            float c=get(0),blur=(get(-1)+get(1)+get(wilisWidth)+get(-wilisWidth))*.25f;
            float detail=std::clamp((c-blur)*(.59f+.48f*eye),-18.f,18.f);
            float light=face*(1-eye)*(s==16?14.f:s==8?9.f:6.f);
            float value=(c-109)*1.065f+112+detail+light+(y<wilisBack?4.f:0.f);
            if(y>=wilisBack && y<wilisBodice)value*=s==16?.58f:s==8?.74f:1.03f;
            if(y<407 && y>246) {
                // The spiral stitches are only two pixels wide in the
                // footage. Keep a light blue seam around the thread.
                float dx=x-(x<209?154.f:262.f),dy=y-291.f;
                float dist=std::sqrt(dx*dx+dy*dy);
                if(dist<19) {
                    float swirl=std::cos(.72f*dist-std::atan2(dy,dx));
                    float accent=(1-smooth((dist-13)/6))*(s==16?.45f:1.f);
                    value+=accent*(21+32*swirl);
                }
            }
            return unsigned(std::clamp(value,0.f,255.f))<<s;
        };
        pixels[y*wilisWidth+x]=channel(16)|channel(8)|channel(0);
    }
}

void Model::wilisHead(const Rig& r) {
    using tide::uv;
    float travel=r.gait.weight,rest=1-r.amount;
    float sway=std::sin(2.7f*stageTime);
    float yaw=r.look+rest*(5+.84f*sway)-travel*(.12f*r.gait.turn+8*std::clamp(r.yaw/28.f,-1.f,1.f));
    Rotation swivel(yaw),pitch(-r.nod*(26-19*travel-11*r.liftCase)),roll(r.tilt+1.3f*rest);
    P anchor=local(r.chin,2-19*r.leanBack+travel*r.gait.chest*1.1f);
    auto at=[&](P p){return anchor+roll.roll(pitch.pitch(swivel.yaw(p)));};
    mouth=at({0,-11.4f,37});
    part(PixelArt::Face);
    // The tip is at (15,67) in the user profile. The underside meets
    // the philtrum at (39,77) and the jaw turns back at (76,144).
    // Each row stores the actual depth of the silhouette, including
    // separate samples for the ridge, nose base and two lip edges.
    struct Slice {float v,half,center,front,ridge=0;};
    constexpr Slice profile[]{
        {129,60,-3,21},{163,103,-2,29},{195,114,-1,34},{223,115,0,36},
        {244,110,0,37},{258,104,0,37},{270,98,0,37},{281,95,1,37},
        {291,94,1,38.65f,1.65f},{298,92,2,39.55f,2.75f},{305,91,2,40.48f,3.88f},
        {312,89,3,41.6f,5.f},{319,87,4,42.59f,5.99f},{326,85,4,43.58f,6.93f},
        {332,83,5,44.4f,7.7f},{335,82,6,44.79f,8.19f},{337,81,6,44.92f,8.32f},
        {339,81,6,43.99f,7.39f},{342,80,6,40.62f,4.39f},{345,79,7,37.33f,1.53f},
        {346,78,7,37.06f,1.4f},{351,76,8,36.72f,1.45f},{356,73,8,36.54f,1.45f},
        {362,68,9,36.31f,1.4f},{365,65,9,35.97f,1.27f},{367,63,9,35.51f,1.04f},
        {369,60,10,34.84f,.62f},{371,58,10,34.82f,.85f},{373,56,11,34.50f,.78f},
        {376,53,11,33.55f,.4f},{379,50,12,32.55f},{383,46,12,31.89f},
        {388,40,13,31.48f},{394,34,14,30.48f},{399,28,15,29.64f},
        {403,21,17,28.90f},{406,15,19,27.84f},{408,9,22,26.78f},{409,0,26,26}};
    constexpr float unit=.293f;
    auto jawline=[&](float v,float depth) {
        // Continue the underside towards the ear. Lift the back of
        // each section instead of closing all rings on a flat plane.
        float back=std::max(0.f,26.5f-depth);
        return (v-406)*unit-smooth((v-350)/54)*back*(.248f-.026f*smooth(back/20));
    };
    auto forward=turn.yaw(roll.roll(pitch.pitch(swivel.yaw({0,0,1}))));
    wilisProfile=smooth((.68f-std::abs(forward.z))/.53f);
    surface<80>(int(std::size(profile)),wilisFace,[&](int j,float x,float z) {
        auto q=profile[j];
        float u=q.half*x,v=q.v,front=std::max(0.f,z);
        float depth=q.center+(q.front-q.ridge-q.center)*front*(1+.41f*(1-front));
        float eye=tide::falloff((std::abs(u)-54)/35,(v-287)/34);
        depth=blend(depth,32.3f-.18f*(std::abs(u)-54)+1.2f*eye,smooth(eye*4.6f));
        float noseWidth=16+4*smooth((v-320)/18)+12*smooth((v-349)/13);
        depth+=q.ridge*tide::falloff(u/noseWidth,0);
        float fringe=tide::falloff((u-49)/62,(v-264)/41);
        float cheek=smooth((v-313)/36)*smooth((std::abs(x)-.42f)/.58f);
        // The third interpolant holds local depth for the side camera.
        return uv(at({unit*u,jawline(v,depth),depth}),208+u*(1-.29f*cheek),
                  v+11*fringe,depth);
    },20);
    surface<32>(int(std::size(profile)),0xe7b6c3,[&](int j,float x,float z){
        auto q=profile[j];
        float depth=q.center-(q.front-q.ridge-q.center)*z;
        return Mapped{at({-q.half*x*unit,jawline(q.v,depth),depth}),0,0,.9f};
    },8);
    // Hidden shell below the comb. Keep the photographed ornament colours
    // out of this layer or a second set of flowers appears during a turn.
    part(PixelArt::Hair);
    auto normalAt=[&](P n){return turn.yaw(roll.roll(pitch.pitch(swivel.yaw(n))));};
    auto fibre=[&](P p,float pink,float ice,float value) {
        return Mapped{at(p),texX+pink,texY+ice,value};
    };
    struct Ring {float y,w,d,z;};
    constexpr Ring cap[]{
        {-98,1,2,-7},{-95,19,20,-5},{-88,29,31,-4},{-81,35,37,-3},
        {-73,38,41,-3},{-65,40,42,-3},{-56,40,42,-4},{-47,38,40,-5},
        {-39,35,35,-7},{-31,30,29,-8},{-23,23,23,-10},{-16,14,14,-11},{-14,0,0,-11}};
    surface<48>(int(std::size(cap)),wilisHair,[&](int i,float x,float z) {
        auto q=cap[i];
        float a=std::atan2(x,z),groove=std::cos(22*a+.47f*i);
        float y=blend(q.y,-76+9*x*x,smooth((z-.04f)/.7f)*smooth((i-3.f)/3));
        float ridge=(.74f*groove+.26f*std::sin(39*a))*smooth(q.w/16)-5*smooth((z-.65f)/.35f);
        P n=normalAt(P{x,(q.y+60)/46,z}.normal());
        return fibre({x*(q.w+ridge),y,q.z+z*(q.d+ridge)},.06f,0,
                     .34f+.13f*groove+.12f*n.z-.12f*n.x-.15f*n.y);
    });

    // Rotate a cross section along each centreline without flipping its
    // normal at inflections. Highlights run along the direction of the
    // fibres, with a second, much narrower reflection on the outer bend.
    float drift=0;
    if(bloomAge>=0)
        drift=tide::weight(bloomAge)*(tide::sample(std::max(0.f,bloomAge-.14f)).turn-
                                      tide::sample(bloomAge).turn)*.48f;
    auto lock=[&](std::initializer_list<P> nodes,float radius,float roseStart,
                  float mint,float key,float loose=0.f) {
        constexpr int limit=41;
        P centers[limit],right[limit],axis[limit];
        const P* knot=nodes.begin();
        int spans=int(nodes.size())-1;
        const bool lowRes=side<416;
        int steps=std::min(limit,spans*(lowRes?(loose?3:2):4)+1);
        for(int i=0;i<steps;++i) {
            float t=float(i)/(steps-1),s=t*spans;
            int j=std::min(int(s),spans-1);
            const auto &a=knot[std::max(0,j-1)],&b=knot[j],&c=knot[j+1],&e=knot[std::min(spans,j+2)];
            centers[i]=cubic(b,b+(c-a)*(1.f/6),c-(e-b)*(1.f/6),c,s-j);
            if(loose!=0) {
                float phase=stageTime*2.52f+key-t*1.38f;
                float stride=tau*r.gait.foot[0].phase;
                float wind=travel*(r.gait.run?1.f:.6f);
                float spring=wind*std::sin(2*stride-t*1.67f+key);
                centers[i]=centers[i]+P{1.06f*std::sin(phase)+drift+spring*1.3f,
                        .51f*std::cos(phase)+spring*2.84f-1.2f*wind,
                        .93f*std::sin(phase+.83f)-wind*(8+2*std::cos(stride-t))}*(loose*t*t);
            }
        }
        for(int i=0;i<steps;++i) {
            axis[i]=(centers[std::min(i+1,steps-1)]-centers[std::max(i-1,0)]).normal();
            P v=i?right[i-1]:axis[i].cross(std::abs(axis[i].z)>.92f?P{1,0,0}:P{0,0,1});
            right[i]=(v-axis[i]*axis[i].dot(v)).normal();
        }
        auto ring=[&](int i,float x,float z) {
            float t=float(i)/(steps-1);
            float taper=1-.96f*smooth((t-(loose?.85f:.78f))/(loose?.15f:.22f));
            float size=radius*(.91f+.09f*std::sin(t*4.1f+key*.32f))*taper;
            P n=right[i]*x+right[i].cross(axis[i])*z;
            P l=normalAt(n);
            float diffuse=.65f*l.z-.52f*l.x-.55f*l.y;
            float rim=std::max(0.f,l.x*.75f-l.y*.33f-l.z*.43f);
            float h=.81f*l.z-.38f*l.x-.44f*l.y;
            float gleam=tide::falloff((h-.96f)*4.65f,0);
            float grain=.052f*std::sin(x*15+key+t*6)+.036f*std::sin(z*17-t*19);
            float value=.295f+.386f*diffuse+.26f*gleam+.44f*rim*rim+grain;
            value+=.071f*std::sin(t*15+key*2.3f)+.06f*std::sin(3*key+t*5.4f);
            value-=.065f*smooth((centers[i].y+65)/14);
            value*=.83f+.17f*smooth(t*6);
            float pink=roseStart<0?-roseStart:smooth((t-roseStart)*3.7f);
            if(roseStart==1) {
                value+=.051f*std::sin(key*5+t*22);
                pink=.19f*smooth((centers[i].y+58)/32);
            }
            return fibre(centers[i]+n*size,pink,mint,value);
        };
        if(lowRes)surface<8>(steps,wilisHair,ring);
        else surface<10>(steps,wilisHair,ring);
    };

    // The parted fringe in the 130.0 s portrait. A rose tipped strand
    // passes in front of its neighbours and turns back below the comb.
    for(int i=0;i<4;++i) {
        float j=float(i);
        lock({{-11+6*j,-76-2*j,33-1.3f*j},{-4+6*j,-65-3*j,42-1.1f*j},
              {2+7*j,-52-4*j,43-1.6f*j},{13+6*j,-43-2.4f*j,39-3.4f*j},
              {25+4*j,-42-2*j,33-3*j},{31+1.9f*j,-44-2*j,24-4*j}},
              3.91f-.18f*j,.294f+.036f*j,.61f,.74f*j);
        lock({{-12-4*j,-75-1.7f*j,35-3*j},{-18-5*j,-68,40-1.8f*j},
              {-22-5*j,-53-j,41-3*j},{-30-3*j,-46-2*j,36-3*j},
              {-38-1.3f*j,-39-2*j,23-3*j}},3.87f,.46f,.89f,j*.85f);
    }
    lock({{-28,-79,26},{-20,-82,32},{-13,-81,36},{-5,-77,37},{0,-76,35}},4.24f,-.86f,0,2);
    for(int i=-2;i<=1;++i) {
        float j=float(i);
        lock({{-10+4*j,-76+2*j,35},{-4+5*j,-85+2*j,32},{4+6*j,-89+2*j,32},
              {14+6*j,-86+2*j,28},{24+6*j,-74+2*j,26}},3.86f,1,.14f,2*j);
    }
    // Ridged crown and the low folded knot seen at 125.5 s (review).
    for(int i=-5;i<=5;++i) {
        float j=float(i),a=j*j,k=std::sin(2.34f*j+.85f);
        lock({{j*5,-76+.48f*a,31},{j*6+3,-88+.53f*a+2*k,24},
              {j*6.5f+4,-97+.58f*a+4*k,5},{j*7.3f+2,-97+.64f*a,-14},
              {j*7.5f-3,-84+.54f*a,-37+.61f*a},{j*6.3f-5,-65+.23f*a,-44+.52f*a},
              {j*3-6,-36,-39}},4.69f+.37f*std::cos(j),1,.08f,i*.57f);
    }
    for(float d:{-1.f,1.f})for(int i=0;i<6;++i) {
        float j=float(i);
        lock({{d*(24+2.7f*j),-84+6*j,21},{d*(30+2.4f*j),-85+6*j,4},
              {d*(34+1.64f*j),-81+6*j,-14},{d*32,-73+6*j,-27},
              {d*21,-58+4.5f*j,-42},{d*4,-34,-37}},4.24f,1,.08f,.91f*i);
    }
    for(int i=-3;i<=3;++i) {
        float x=i*3.45f;
        lock({{x+3,-45,-34},{x*1.44f+4,-34,-48},{x*1.43f-2,-22,-46},
              {x-2,-15,-36},{x-4,-21,-26}},4.08f,1,.47f,i*.76f);
    }
    // Non-mirrored ringlets. The pink hook points towards the cheek.
    // Behind it two heavier locks cross again below the jaw (126.5 s).
    // Tuck the blue band underneath the row of lilies and the side
    // fringe. A thin silver branch ties the crown to the temple comb.
    for(int i=0;i<3;++i) {
        float j=float(i);
        lock({{31,-73+3*j,28},{39,-68+4*j,22},{43,-63+4*j,10},
              {43,-54+4*j,-4},{40,-45+4*j,-12}},3.78f,.85f,.90f,j);
    }
    lock({{28,-62,25},{33,-47,23},{32,-36,12},{28,-25,17},
          {25,-24,26},{21,-28,27}},3.85f,.13f,.54f,1.12f,.35f);
    lock({{35,-58,14},{37,-42,10},{32,-31,1},{27,-24,6},
          {26,-18,12},{29,-11,10},{34,-5,1},{36,2,-10},
          {32,7,-9},{27,5,-6}},3.76f,.44f,.21f,.9f,.95f);
    lock({{33,-50,9},{37,-39,2},{37,-31,-1},{33,-24,-7},
          {29,-17,-6},{25,-10,1},{24,-2,1},{27,8,-4},
          {32,14,-16},{32,11,-18}},3.84f,1,.29f,-.16f,1.13f);
    lock({{-27,-55,34},{-34,-46,32},{-42,-41,25},{-43,-34,15},
          {-39,-29,7},{-32,-23,8},{-29,-16,16},{-35,-9,18},
          {-41,-5,9},{-39,-8,5}},3.36f,.07f,.64f,1.8f,.94f);
    lock({{-32,-52,15},{-35,-42,13},{-34,-34,18},{-37,-27,24},
          {-42,-21,22},{-41,-16,14},{-35,-14,6},{-31,-9,3},
          {-35,-4,9},{-41,-3,14}},3.88f,.94f,.29f,2.3f,.83f);
    // Pin centres from the close-up at 126.5 s, the opposite temple
    // at 125.03 s and the rear comb at 125.5 s in the review.
    struct Pin {P center;float size,angle;};
    constexpr Pin flowers[]{
        {{39,-58,32},11.52f,.39f},{{43,-44,24},10.96f,.23f},
        {{48,-60,1},14.27f,.04f},{{45,-39,-10},12.55f,.28f},
        {{44,-59,-20},11.29f,.56f},{{39,-82,20},8.12f,.28f},
        {{-38,-54,18},8.45f,-.14f},{{-42,-46,6},10.5f,.8f},
        {{-46,-58,2},11.5f,.38f},{{-42,-64,-12},10.3f,.31f},
        {{-38,-76,11},6.5f,-.19f},{{-26,-72,-41},5.2f,-.36f},
        {{19,-49,-44},5.3f,.59f},{{-10,-37,-50},4.35f,.42f}};
    constexpr Pin jewels[]{
        {{34,-75,28},7.4f,.24f},{{47,-74,10},8.73f,.62f},
        {{29,-89,33},8.4f,.24f},{{18,-97,25},7.14f,.12f},
        {{46,-39,-22},8.48f,.08f},{{42,-27,-4},7.8f,.7f},
        {{-39,-62,27},7.6f,.58f},{{-35,-72,24},7.4f,-.42f},
        {{-30,-81,30},6.24f,.81f},{{-37,-54,-28},5.85f,.8f},
        {{-38,-33,0},6.4f,.78f},{{-8,-93,-32},5.1f,0}};
    part(PixelArt::Filigree);
    auto stem=[&](P root,P tip,P flat) {
        P a=at(root),b=at(tip),w=at(root+flat)-a;
        P m=(a+b)*.5f;
        P ridge=m+(b-a).cross(w).normal()*1.26f;
        facet(a,m-w,ridge,0x8796bd);facet(a,m+w,ridge,0x47507d);
        facet(b,m-w,ridge,0xf6ffff);facet(b,m+w,ridge,0xc3d4ed);
    };
    for(auto [p,len,angle]:flowers) {
        P n=P{p.x,(p.y+61)*.73f,p.z}.normal();
        P u=P{n.z,0,-n.x}.normal(),v=n.cross(u);
        P hub=at(p);
        capsule(hub,at(p-n*8),len*.34f,len*.27f,0x712043);
        for(int j=0;j<5;++j) {
            float a=angle+j*tau/5;
            P out=u*std::cos(a)+v*std::sin(a),wide=v*std::cos(a)-u*std::sin(a);
            // A dark groove runs up the cupped middle of each petal.
            Vertex row[2][5];
            for(int l=0;l<5;++l) {
                constexpr float distance[]{.04f,.29f,.55f,.84f,1.15f};
                constexpr float span[]{.05f,.307f,.38f,.248f,.023f};
                constexpr float cup[]{.12f,.10f,.143f,.22f,.38f};
                auto& line=row[l%2];auto& prev=row[1-l%2];
                for(int m=0;m<5;++m) {
                    float x=(m-2)*.5f;
                    float k=cup[l]+.09f*x*x+.08f*std::abs(x);
                    P pos=p+(out*distance[l]+wide*(x*span[l])+n*k)*len;
                    float shine=.38f+.21f*distance[l]+.35f*(1-std::abs(.8f+x*1.6f))+.32f*(m==3);
                    shine+=l==2?.24f:l==3?.12f:0;
                    shine+=.16f*normalAt(n).z+.065f*std::sin(2.1f*j);
                    // Sample the silk sheen along the actual red petal
                    // just behind the temple in the 126.5 s close-up.
                    line[m]=project(uv(at(pos),245+distance[l]*34,
                                       wilisSide+194+x*span[l]*24,shine*1.18f));
                    if(m && l) {
                        unsigned ruby=p.x>0 && p.z<12?wilisSilk:0xa44060;
                        triangle(prev[m-1],prev[m],line[m-1],ruby,true);
                        triangle(line[m-1],prev[m],line[m],ruby,true);
                    }
                }
            }
        }
        P center=at(p+n*(len*.31f));
        if(len>8) {
            for(int i=-1;i<=1;++i) {
                P q=at(p+n*5.4f+v*(i*2.04f)+u*(.7f*i*i));
                oval(q,{1.71f,1.71f,1.71f},0xf8eff6);
                oval(at(p+n*6.13f+v*(i*2.04f)+u*(.7f*i*i)),{1.08f,1.08f,1.08f},0x595071);
            }
        } else oval(center,{1.84f,1.84f,1.84f},0xffdbef);
    }
    auto crystal=[&](Pin pin) {
        auto [p,radius,angle]=pin;
        P n=P{p.x,p.y+55,p.z}.normal();
        P u=P{n.z,0,-n.x}.normal(),v=n.cross(u);
        for(int j=0;j<5;++j) {
            float a=angle+tau*j/5;
            P along=u*std::cos(a)+v*std::sin(a);
            P wide=v*std::cos(a)-u*std::sin(a);
            stem(p,p+(along+n*.32f)*radius,wide*(radius*.347f));
        }
        oval(at(p+n*1.87f),{2.85f,2.78f,2.85f},0x3465a7);
        oval(at(p+n*4-u*.44f),{1.3f,1.29f,1.3f},0xd1f9ff);
    };
    for(auto pin:jewels)crystal(pin);
    for(float d:{-1.f,1.f}) {
        for(int i=0;i<3;++i) {
            float j=float(i);
            P p{d*(48-2*j),-62+3*j,-10-9*j};
            stem(p,p+P{d*3,-19+2*j,-5-2*j},{2.67f*d,.3f,2.84f});
        }
        stem({d*30,-81,23},{d*41,-97,21},{2.85f*d,-2.6f,2.5f});
        thread(at({d*29,-77,32}),at({d*46,-60,4}),.78f,0x4d547e);
        stem({d*35,-73,18},{d*44,-81,23},{2*d,2.2f,1});
        stem({d*33,-36,-29},{d*43,-44,-34},{2*d,1,1.69f});
    }
    stem({12,-95,18},{11,-113,16},{2.6f,0,2.5f});
    stem({11,-102,8},{6,-106,10},{1,-1.3f,1});
    // Trailing scalloped veil, hinged on the jeweled comb. The point
    // nearest the hair remains pinned while the free hem lifts on a run.
    part(PixelArt::Filigree);
    auto veil=[&](float a,float k){
        float x=std::sin(a),z=std::cos(a),flutter=std::sin(3.5f*stageTime+5*a);
        float fold=std::cos(a*16);
        P root=at({38*x,-42,-9-35*z});
        float flow=travel*(r.gait.run?1.f:.54f);
        float step=tau*r.gait.foot[0].phase;
        P end=anchor+P{(59+3*fold)*x+4*flutter+2.4f*drift,
                       29+32*z+4*fold+3*flutter-flow*(28+28*z+6*std::sin(2*step+3*a-1.2f)),
                       -28-38*z-43*flow-4*fold+4*flutter+flow*6*std::sin(step-1.2f)};
        return root+(end-root)*k+P{0,0,-k*(1-k)*(24+8*fold)};
    };
    Vertex mesh[2][41];
    for(int j=0;j<=7;++j) {
        float k=j/7.f;
        for(int i=0;i<=40;++i) {
            float a=(i-20)*.070f;
            auto& current=mesh[j%2];auto& prev=mesh[1-j%2];
            current[i]=project({veil(a,k),0,0,.73f+.26f*std::cos(16*a)});
            if(i && j){
                triangle(prev[i-1],prev[i],current[i-1],wilisVeil,true);
                triangle(current[i-1],prev[i],current[i],wilisVeil,true);
                if(j==7)thread(veil(a-.07f,1),veil(a,1),.95f,0xffdded);
            }
        }
    }
    for(int i=-8;i<=8;++i) {
        float a=i*.17f;
        P p=veil(a,.91f);
        oval(p,{1.65f,i%2?2.2f:3.7f,1.7f},i%2?0xc4e4ff:0x708cda);
        P jewel=at({42*std::sin(a),-42+3*std::cos(a*2),-10-38*std::cos(a)});
        if(i%2==0)crystal({{44*std::sin(a),-42+3*std::cos(a*2),-12-38*std::cos(a)},7.5f,.22f*i});
        oval(jewel,{3.2f,3.2f,3.2f},i%3?0xf3ecff:0x5871b0);
        if(i%2==0) {
            auto leaf=[&](float x,float y){return jewel+P{x*std::cos(a),y,x*std::sin(a)};};
            for(float d:{-1.f,1.f}){
                P q=leaf(5.7f*d,-6.1f);
                facet(jewel,q,leaf(d,-4.3f),0xe2faff);
                facet(jewel,q,leaf(4.5f*d,-1.8f),0x829bd2);
            }
            P inset=jewel+P{2.5f*std::sin(a),0,-2.5f*std::cos(a)};
            oval(inset,{2.1f,2.5f,2.1f},(i%4)?0x577ebc:0xb13a62);
        }
    }
}

#include "wilis_dress.inl"
