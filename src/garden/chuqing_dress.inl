template<class Top,class Skirt>
void Model::chuqingDress(Top top,Skirt skirt,const Rig& r) {
    using drizzle::uv;
    part(PixelArt::Neck);
    P head=drizzle::head(r,{0,-9,4});
    surface<28,false>(10,0xf6cbb3,[&](int i,float x,float z){
        float t=i/9.f,w=8.8f+1.5f*smooth((t-.48f)/.43f);
        P rim=top({95+w*x,116,z*w}),base=top({95+w*x,133,z*w});
        P p=t<.67f?drizzle::lerp(head+P{x*w,0,z*w},rim,t/.67f):drizzle::lerp(rim,base,(t-.67f)/.33f);
        float light=.68f+.26f*smooth((t-.20f)/.51f)+.04f*z-.03f*x;
        return Mapped{p,0,0,light};
    });
    part(PixelArt::Shirt);
    // Separate the UVs on the side seams. Columns come from the native
    // front view and the oblique rear view at 63.7 seconds.
    struct Row {float y,w,depth,v,u,r,back,backR,gap=0;};
    constexpr Row profile[]{
        {116,11.6f,11.8f,412,130,24,354,22},{126,13.2f,13.6f,440,130,27,357,27},
        {129,18,14,443,132,40,360,32},{130.3f,21,15,446,132,46,361,36,4.7f},
        {133.2f,25.5f,16,451,132,55,363,43,8.7f},{137.4f,30,17,458,131,65,366,51,11.6f},
        {142,33,18.8f,466,131,72,370,55,12.7f},{146.7f,33.5f,20,478,131,73,374,54,11.9f},
        {151,33,20.5f,490,131,72,377,52,9.3f},{153.8f,32,21,496,131,70,380,50,5.2f},
        {155,32,21,499,131,70,381,50},
        {165,31,22,532,131,72,390,46},{181,27,19,570,132,66,397,43},
        {195,24,17,606,132,61,403,41},{208,25,18,639,132,63,410,43},
        {224,29,21,679,132,69,412,50},{239,34,23,719,132,78,411,56},
        {254,35,24,757,132,84,406,60},{266,36,25,787,132,87,403,62}
    };
    auto collarDip=[](float x,float z){
        float bend=std::max(0.f,1-std::abs(x));
        return 4.6f*bend*bend*std::max(0.f,z);
    };
    auto cloth=[&](Row q,float x,float z){
        P p{95+q.w*x,q.y,q.depth*z};
        if(q.y==profile[0].y)p.y+=collarDip(x,z);
        float below=smooth((q.y-195)/41);
        P result=drizzle::lerp(top(p),skirt(p),below);
        float open=smooth((q.y-202)/32);
        float extent=0;
        for(auto leg:chuqingLegs) {
            float k=std::clamp((q.y+8-leg.hip.y)/std::max(1.f,leg.knee.y-leg.hip.y),0.f,1.f);
            float offset=blend(leg.hip.z,leg.knee.z,k);
            extent=std::max(extent,(z>0?offset:-offset)+16-q.depth);
        }
        result.z+=z*extent*open*1.23f;
        result.x+=x*13*open*(r.gait.weight+drizzle::step(breezeAge,chaseAge,0)*.55f);
        return result;
    };
    auto patch=[&](auto vertex,int m,int n){
        Vertex strip[2][33]{};
        for(int j=0;j<m;++j){
            auto& cur=strip[j%2];auto& prev=strip[1-j%2];
            for(int l=0;l<=n;++l){
                cur[l]=project(vertex(j,l));
                if(j && l){
                    triangle(prev[l-1],prev[l],cur[l-1],qingSilk,true);
                    triangle(cur[l-1],prev[l],cur[l],qingSilk,true);
                }
            }
        }
    };
    // The collar slopes into the sleeves at 55.95 s. Split the front
    // and back only at the armholes, keeping a shared edge on each side.
    for(int i=0;i<2;++i) {
        auto& socket=armhole[i];
        P center=top({95,143,0});
        socket.center=top({95+(i?29.f:-29.f),143,1});
        socket.out=(top({95+(i?10.f:-10.f),143,0})-center).normal();
        socket.front=(top({95,143,10})-center).normal();
    }
    for(float d:{1.f,-1.f}){
        auto sample=[&](int j,int l,bool bib=false) {
            auto q=profile[j];
            float a=(l-16)*(tau*.25f-std::asin(q.gap/q.depth))/16;
            float x=std::sin(a),z=std::cos(a)*d;
            if(!l || l==32)z=d*q.gap/q.depth;
            float light=1.085f-.17f*x*x-.045f*x+.025f*z+(d<0?.12f:0.f)*(1-smooth((q.y-215)/45));
            float u=d>0?q.u+x*q.r:q.back+x*q.backR;
            float v=d>0?q.v:473+(q.v-416)*.707f+54*smooth((q.y-224)/42);
            if(bib){
                constexpr float rows[]{11,59,72,78,89,103,122,144,163,175,181,223,280};
                u=110+q.w*x*(j==12?66/27.f/.77f:3.08f);
                v=qingSide+rows[j]+(j?0:5.2f*collarDip(x,z));
            }
            if(d>0)light-=.045f*(1-smooth((q.y-196)/57));
            if(bib)light+=.06f*smooth((q.y-146)/14)*smooth((181-q.y)/10)*x*x;
            auto p=uv(cloth(q,x,z),u,v,light);
            if(j>=2 && j<=10 && (!l || l==32)){
                int k=x*d<0?j-2:18-j;
                armhole[l==32].edge[k%16]=p;
            }
            return p;
        };
        if(d>0){
            patch([&](int j,int l){return sample(j,l,true);},13,32);
            patch([&](int j,int l){return sample(j+12,l);},int(std::size(profile))-12,32);
        }else patch(sample,int(std::size(profile)),32);
        // Open front and back panels below the hip. Measure the supporting
        // leg and the trailing knee in the same plane as each cloth row.
        auto panel=[&](int j,int l) {
            float q=j/18.f,y=266+106*q,a=(l-16)*tau/64;
            float x=std::sin(a),z=std::cos(a)*d;
            float wave=1.4f*std::sin(stageTime*2.31f-1.8f*q);
            float w=36+6*q+wave*q+13*r.gait.weight+
                7*(drizzle::step(breezeAge,chaseAge,0)+drizzle::step(breezeAge,chaseAge,1));
            P p=skirt({95+x*w,y,z*(25+5*q)});
            // A split qipao carries the front panel over the knee. Its
            // sides hang below the centre. The trailing panel leaves
            // the thigh instead of wrapping the shin like a trouser leg.
            float move=r.gait.weight;
            float fold=std::sin(7*a+2*q+wave*.26f);
            float centre=std::max(0.f,z*d);
            P upper=sample(int(std::size(profile))-1,l).p;
            float flare=0,carry=0,drag=0;
            for(auto leg:chuqingLegs) {
                float forward=leg.knee.z-leg.hip.z;
                float bend=std::max(0.f,forward);
                float dy=leg.knee.y-leg.hip.y;
                float bulge=std::min(1.f,bend/102);
                float rise=std::max(0.f,109-dy)*smooth(bulge);
                float edge=q*(.72f+.28f*centre);
                float lifted=rise*smooth((35+116*q)/109)*(.23f+.81f*centre);
                float time=std::clamp((p.y-lifted-leg.hip.y)/std::max(1.f,dy),0.f,1.f);
                float target=leg.hip.z+forward*time;
                target-=smooth((p.y-lifted-leg.knee.y)/46)*bend*.10f;
                float trail=std::max(0.f,-leg.ankle.z);
                float back=std::max(-forward*.72f,trail*.51f)*(.47f+.62f*edge);
                if(d>0){
                    flare=std::max(flare,target-4);
                    carry=std::max(carry,lifted);
                } else {
                    flare=std::max(flare,back);
                    drag=std::max(drag,trail);
                }
            }
            float flutter=move*(4*fold+5*r.gait.trail*std::sin(q*3.12f+a));
            float drape=d>0?(.10f+.97f*centre):(.39f+.64f*centre);
            p.z+=d*(flare*drape+q*(1.13f*fold+move*(d<0?22:5)+1.3f*x*x));
            p.z=blend(upper.z,p.z,smooth(q*3.7f));
            float height=d>0?carry+move*q*6:move*q*(18+.14f*drag+16*centre);
            p.y-=(height+flutter*q*q)*smooth(q*6);
            float light=1.092f-.15f*x*x+.025f*z-.045f*x+smooth(q*5)*(.049f+.055f*fold+.075f*q);
            if(!j)p=sample(int(std::size(profile))-1,l).p;
            return uv(p,88+(40+12*q)*x,856+155*q,light);
        };
        patch(panel,19,32);
        part(PixelArt::Filigree);
        for(int j=0;j<18;++j)for(int l:{0,32})
            thread(panel(j,l).p,panel(j+1,l).p,1.16f,0x679684);
        for(int l=0;l<32;++l)thread(panel(18,l).p,panel(18,l+1).p,.77f,0x9eafa1);
        part(PixelArt::Shirt);
    }
    part(PixelArt::Filigree);
    auto jewel=[&](P p,float size){
        for(int j=0;j<5;++j){
            float a=j*tau/5;
            oval(p+P{size*std::cos(a),size*std::sin(a),0},{size*.69f,size*.7f,size*.65f},0x596937);
            oval(p+P{size*std::cos(a),size*std::sin(a),size*.51f},{size*.46f,size*.41f,size*.45f},0xffefb7);
        }
        oval(p,{size*.63f,size*.62f,size*.74f},0xffffed);
    };
    // The high collar has a scalloped opening between the two floral
    // clasps. Its edge and the embroidered front share the same vertices.
    auto binding=[&](int j,float offset){
        float a=j*tau/32,x=std::sin(a),z=std::cos(a);
        return top({95+11.8f*x,116+collarDip(x,z)+offset,12.1f*z});
    };
    for(int i=0;i<32;++i){
        thread(binding(i,.1f),binding(i+1,.1f),1.02f,0x386942);
        if(side>360)thread(binding(i,-.62f),binding(i+1,-.62f),.45f,0x92c698);
    }
    // Follow the elliptical cross-sections of the dress as it turns.
    // In particular the pearls must stay on top of the embroidered bib.
    auto bib=[&](float dx,float y,float lift){
        int j=1;
        while(j+1<int(std::size(profile)) && y>profile[j].y)++j;
        auto a=profile[j-1],b=profile[j];
        float t=(y-a.y)/(b.y-a.y),u=dx/blend(a.w,b.w,t);
        float z=blend(a.depth,b.depth,t)*std::sqrt(std::max(0.f,1-u*u));
        return top({95+dx,y,z+lift});
    };
    // The binding passes behind the pearls and wraps into the armhole.
    // Sample it on the same surface as the clasp, including on a turn.
    auto piping=[&](float t,float h) {
        float x=-15.6f-15.4f*std::sin(t*tau*.25f);
        float y=143.6f+t*(14.3f+5.6f*t);
        return bib(x,y,h);
    };
    for(int j=0;j<12;++j){
        float t=j/12.f,u=(j+1)/12.f;
        thread(piping(t,.32f),piping(u,.32f),1.82f,0x315a41);
        if(side>=360)thread(piping(t,1.84f),piping(u,1.84f),.94f,0x69946b);
    }
    // The small olive leaves turn down towards the armpit under the
    // binding. Their tips follow the narrowing side of the bodice.
    if(side>=360)for(int i=0;i<3;++i){
        float x=-21.4f-i*2.78f,y=149.1f+i*4.69f;
        P a=bib(x,y,1.16f),b=bib(x-1.1f,y+3.2f,1.27f),c=bib(x-3.45f,y+5.2f,1.14f);
        thread(piping(.29f+.26f*i,.57f),b,1.26f,0x5d8053);
        capsule(a,b,.52f,1.68f,0x556036);
        capsule(b,c,1.68f,.32f,0x5c693d);
        thread(bib(x-.58f,y+1.61f,2.48f),bib(x-2.1f,y+3.92f,2.54f),.73f,0xc2bf81);
    }
    // The double fastening has a leaf-shaped, ivory inlay on each
    // petal. The two flowers sit on either side of the diagonal binding.
    auto clasp=[&](float x,float y,float angle,float size){
        for(int j=0;j<5;++j){
            float a=angle+j*tau/5;
            auto petal=[&](float t,float lift){
                return bib(x+size*t*std::cos(a),y+size*t*std::sin(a),lift);
            };
            P p=petal(.48f,1.16f);
            capsule(petal(.1f,1.16f),p,.5f,1.51f,0x686736);
            capsule(p,petal(1,1.16f),1.51f,.23f,0x655f33);
            if(side>=360){
                thread(petal(.29f,2.35f),petal(.74f,2.35f),.78f,0xe7dfac);
                oval(petal(.44f,2.67f),{.51f,.53f,.46f},0xfff9ce);
            }
        }
        oval(bib(x,y,2.17f),{1.39f,1.34f,1.38f},0xa67f2b);
        oval(bib(x-.23f,y-.34f,3.11f),{.74f,.72f,.69f},0xffdf82);
    };
    clasp(-23.1f,140.4f,-.49f,5.04f);
    clasp(-18.4f,146.1f,.18f,5.37f);
    for(P knot: {P{-6.2f,123.9f,1.16f},P{6.7f,123.6f,1.16f}}){
        P p=bib(knot.x,knot.y,.73f);
        oval(p,{knot.z,knot.z,knot.z},0xbe963a);
        if(side>=480)oval(p+P{-.22f,-.3f,.77f},{.55f,.55f,.49f},0xffefaf);
    }
    auto seedPearl=[&](P p){
        oval(p,{1.88f,1.92f,1.87f},0xe9e1d7);
        if(side>=580)oval(p+P{-.54f,-.72f,1.51f},{.6f,.59f,.54f},0xfffef1);
    };
    constexpr float strand[][2]{
        {0,150.6f},{4.2f,150.2f},{8.2f,148.8f},{11.8f,146.6f},{14.7f,143.7f},
        {16.8f,140.3f},{18.3f,137.2f},{19.1f,134.1f},{19.3f,131.4f}
    };
    P previous{};
    for(int j=-8;j<=8;++j){
        auto q=strand[std::abs(j)];
        P p=bib(q[0]*(j<0?-1:1),q[1],3.25f);
        if(j>-8 && side>=360)thread(previous,p,.43f,0xbba786);
        seedPearl(p);
        previous=p;
    }
    for(int j=0;j<13;++j){
        float a=j*tau/24;
        seedPearl(top({95+19.6f*std::cos(a),129-1.9f*std::sin(a),4-20*std::sin(a)}));
    }
    // Small green-and-gold fasteners follow the left seam down to the slit.
    for(int j:{13,15,16}){
        P pos=cloth(profile[j],-.956f,.293f);
        jewel(pos+P{-1,0,1},2.24f);
    }
    for(int j=0;j<14;++j) {
        auto back=[&](float q){return top({95+19*q,139-11*q*q,-17+11*q*q});};
        float u=j/7.f-1;
        thread(back(u),back(u+1/7.f),1.24f,0x447654);
        if(j%3==1)jewel(back(u),1.61f);
    }
    float wind=r.gait.weight*std::sin(r.gait.foot[0].phase*tau);
    P cord=bib(-18.4f,147,1.7f),knot=bib(-19.3f,165.6f,3);
    thread(cord,knot,.45f,0x878145);
    if(side>=360){
        // The two olive silk loops stand proud of the dark piping and
        // tuck under the cap of the tassel in the 34.8 s side view.
        for(float d:{-1.f,1.f}){
            auto leaf=[&](float t,float z){
                float bend=std::sin(t*tau*.5f);
                return bib(-19.1f+d*(1.75f*t+2.18f*bend),149+11.4f*t+d*1.16f,z);
            };
            for(int k=0;k<5;++k){
                float a=k*.2f,b=a+.2f;
                thread(leaf(a,1.38f),leaf(b,1.38f),1.07f,0x6d7131);
                if(k>0 && k<4)thread(leaf(a,2.23f),leaf(b,2.23f),.52f,0xe6dda2);
            }
        }
    }
    oval(knot,{2.35f,3.4f,2.4f},0x594a30);
    oval(knot+P{-.18f,-.48f,1.52f},{1.58f,2.43f,1.15f},0xf6e4bc);
    for(int i=-2;i<=2;++i){
        P end=top({76+i*1.31f+wind*3+std::sin(stageTime*2.3f),193-.23f*std::abs(i),19+9*r.gait.weight});
        thread(knot+P{.87f*i,1,0},end,1.04f,i%2?0x364521:0x464f23);
    }
}

void Model::chuqingSleeve(int i,P shoulder,P elbow,P wrist) {
    part(PixelArt::Shirt);
    // Roll the seam with the arm, even when it points at the viewer.
    const auto& socket=armhole[i];
    P root=drizzle::lerp(socket.center,shoulder,.23f);
    P axis=(elbow-root).normal();
    P across=socket.front*(i?-1.f:1.f);
    across=(across-socket.out*socket.out.dot(across)).normal();
    P sideA=across-(socket.out+axis)*(across.dot(axis)/std::max(.001f,1+socket.out.dot(axis)));
    sideA=(sideA-axis*axis.dot(sideA)).normal();
    P outside=sideA.cross(axis);
    auto basis=[](P axis){
        P a=std::abs(axis.z)<.96f?P{0,0,1}:P{1,0,0};
        return axis.cross(a).normal();
    };
    auto rim=[&](float t,float w,float x,float z){
        float wave=std::cos(5*std::atan2(x,z));
        P mid=drizzle::lerp(root,elbow,t+.036f*wave*smooth(t));
        return mid+(sideA*x+outside*z)*(w+1.15f*wave*smooth(t));
    };
    auto cloth=[&](float t,float w,float x,float z) {
        P normal=turn.yaw(sideA*x+outside*z);
        float light=.94f+.15f*normal.z-.048f*normal.x-.064f*normal.y;
        return drizzle::uv(rim(t,w,x,z),452-z*(25+28*t),101+209*t,light);
    };
    // Shape a continuous shoulder over the clavicle. The top tangent is
    // longer than the underarm fold. Keep the palm and elbow targets fixed.
    surface<16,false>(14,qingSilk,[&](int j,float x,float z){
        if(j>=7){
            constexpr float t[]{.26f,.4f,.56f,.69f,.8f,.88f,.93f};
            constexpr float w[]{9.8f,9.85f,10.8f,12.3f,14.2f,15.6f,16.2f};
            return cloth(t[j-7],w[j-7],x,z);
        }
        int k=int(std::lround(std::atan2(x,z)*16/tau));
        auto edge=socket.edge[(k+16)%16];
        auto end=cloth(.26f,9.8f,x,z);
        float arc=.5f+.5f*z;
        float raised=1-smooth((axis.y+.15f)/.95f);
        P a=edge.p+socket.out*(2+12*arc)+P{0,(3.2f-5*raised)*z,0};
        P b=end.p-axis*(2+17*arc)-P{0,5*arc*raised,0};
        float t=j/7.f;
        P p=cubic(edge.p,a,b,end.p,t);
        // The two fabric samples are on separate islands of the atlas.
        float q=.26f*t;
        return drizzle::uv(p,452-z*(25+28*q),101+209*q,blend(edge.light,end.light,smooth(t)));
    },16,true);
    part(PixelArt::Filigree);
    for(int j=0;j<16;++j){
        auto point=[&](int n){float a=n*tau/16;return rim(.93f,16.2f,std::sin(a),std::cos(a));};
        thread(point(j),point(j+1),1.23f,0x306c54);
    }
    part(PixelArt::Skin);
    capsule(drizzle::lerp(root,elbow,.24f),elbow,7.6f,6.2f,qingSkin);
    oval(elbow,{6.5f,6.6f,6.5f},qingSkin);
    oval(wrist,{4.62f,4.75f,4.62f},qingSkin);
    axis=(wrist-elbow).normal();P right=basis(axis),front=right.cross(axis);
    surface<16>(9,qingSkin,[&](int j,float x,float z){
        float t=j/8.f;
        return Mapped{drizzle::lerp(elbow,wrist,t)+(right*x+front*z)*(6.3f-t*1.86f+std::sin(t*3.14f)),0,0,1.01f};
    });
    if(i){
        part(PixelArt::Filigree);
        for(int j=0;j<20;++j){
            auto ring=[&](int n,float r){float a=n*tau/20;
                return wrist-axis*6+(right*std::sin(a)+front*std::cos(a))*r;
            };
            capsule(ring(j,7.4f),ring(j+1,7.4f),2.42f,2.42f,j%6<2?0x7ee9bc:0x439976);
            thread(ring(j,9.4f),ring(j+1,9.4f),.65f,0xc0ffe0);
        }
    }
}

template<class Boot,class Tube> void Model::chuqingLeg(Boot boot,Tube at,int i) {
    part(PixelArt::Stage);
    surface<16>(19,0xf8e9d9,[&](int j,float x,float z){
        return Mapped{at(j,x,z,-1.34f),0,0,.89f+.097f*smooth((j-6.f)/6)-.036f*x};
    });
    auto shoe=[&](P p,float x,float z){return Mapped{boot(p),0,0,1-.09f*x+.03f*z};};
    part(PixelArt::Boot);
    lathe<18>({{31,0,7,7},{41,0,8,8},{47,0,8.6f,12,4},{53,0,9,18,11},{58,0,9.2f,21,13},{62,0,8,20,13}},0xedd9b7,shoe);
    lathe<18>({{59,0,9.4f,20,13},{63,0,8,20,13},{63,0,0,0,13}},0x8e694a,shoe);
    part(PixelArt::Filigree);
    for(float y:{23.f,29.f})for(int j=0;j<14;++j){
        auto strap=[&](int n){float a=n*tau/14;return boot({7.4f*std::sin(a),y+2*std::cos(a),7.6f*std::cos(a)});};
        thread(strap(j),strap(j+1),1.12f,0xd0ad77);
    }
    float d=i?1.f:-1.f;
    chuqingDaisy(boot({d*7,26,4}),{d,0,1},8.9f);
    for(int j=0;j<18;++j){
        auto welt=[&](int v){float a=v*tau/18;return boot({9.36f*std::sin(a),59,13+20.9f*std::cos(a)});};
        thread(welt(j),welt(j+1),.84f,0xd0a667);
    }
    for(float s:{-1.f,1.f}){
        auto strap=[&](float t){return boot({s*(7.6f-6*t),50+3*t,9+20*t});};
        thread(strap(0),strap(1),1.5f,0xd2b07a);
        thread(strap(.18f),strap(.94f),.8f,0xffefbf);
    }
    chuqingDaisy(boot({0,54,31}),{0,-.7f,1},5.8f);
}
