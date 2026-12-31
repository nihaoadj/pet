// The sailor collar, straps, pom-poms and skirt are attached to their
// own bone frames. The lower tier can move independently of the chest.
template<class Top,class Skirt> void Model::kittyDress(Top top,Skirt skirt,const Rig& r) {
    using namespace confection;
    auto head=kittyPose(r);
    auto chest=[&](float x,float y,float z){return top({95+x,y,z});};
    // Sweep the neck from the base of the skull to the collar. Rotate
    // the cross sections around the curve, never blend opposite edges
    // of two twisted rings (which used to pinch the throat in profile).
    P skull=head({0,-19,-6}),nape=head({0,-7,-10});
    P spine=chest(0,115,-8),root=chest(0,132,-1);
    auto axis=[&](float t){return cubic(skull,nape,spine,root,t);};
    P right[13],forward[13],line[13];
    for(int j=0;j<=12;++j) {
        float t=j/12.f;
        P along=(axis(t+.005f)-axis(t-.005f)).normal();
        forward[j]=P{1,0,0}.cross(along).normal();
        right[j]=along.cross(forward[j]);
        line[j]=axis(t);
    }
    part(PixelArt::Neck);
    // Match the diffuse pink at the jaw. Shade along the throat instead
    // of letting a specular rim cut diagonally across the side of the neck.
    surface<28,false>(13,0xe7aaa4,[&](int j,float x,float z){
        float t=j/12.f;
        float rad=11.5f+3.1f*smooth((.48f-t)/.38f)+6*smooth((t-.66f)/.34f);
        P p=line[j]+right[j]*(x*rad)+forward[j]*(z*(rad+1.3f));
        return Mapped{p,0,0,.90f+.075f*z-.093f*x-.14f*(1-smooth((t-.35f)/.33f))};
    });
    part(PixelArt::Stage);
    lathe<40>({{118,0,12,12},{124,0,24,15},{130,0,34,17},{137,0,34,18},
               {153,0,31,23},{163,0,30,23.5f},{179,0,25,19},{196,0,22,17},
               {212,0,24,20}},lace,[&](P p,float x,float z){
        return Mapped{chest(p.x,p.y,p.z),0,0,.86f+.14f*std::abs(z)-x*.1f};
    });
    surface<40>(5,0xdf6b92,[&](int j,float x,float z){
        float crimp=std::sin(10*std::atan2(x,z)),k=j*.25f;
        float rad=14+1.7f*crimp-3*k;
        P p=chest(x*(rad+1),111+14*k+1.3f*crimp,z*(rad+1.6f));
        return Mapped{p+(line[7]-chest(0,111,0))*(1-k)*.74f,0,0,.91f+.24f*crimp};
    },40,true);

    // Wrap the bib around the ribcage. The reference has a cream yoke,
    // gold piping and a raised criss-cross lacing below the blue tails.
    auto panel=[&](float u,float t,float offset) {
        float x=(32-15*t-2.8f*std::sin(3.14f*t))*u;
        float z=19+7*std::sin(3.37f*t)-4*t*t-6*u*u+4*std::abs(u)*(1-t);
        return chest(x,119+88*t+7*std::abs(u)*(1-t),z+offset);
    };
    auto patch=[&](auto vertex,int cols,int rows,unsigned material){
        for(int j=0;j<rows;++j) {
            float t=float(j)/rows,b=float(j+1)/rows;
            auto a=project(vertex(-1.f,t)),c=project(vertex(-1.f,b));
            for(int i=1;i<=cols;++i) {
                float u=2.f*i/cols-1;
                auto d=project(vertex(u,t)),e=project(vertex(u,b));
                triangle(a,d,c,material,true);triangle(d,e,c,material,true);
                a=d;c=e;
            }
        }
    };
    patch([&](float u,float t){
        float fold=std::cos(t*tau*12);
        float sheen=.998f-.13f*u*u+.036f*fold-.17f*smooth((.52f-t)/.26f);
        sheen+=.095f*std::cos(8*u)-.15f*smooth((std::abs(u)-.85f)/.15f);
        return Mapped{panel(u,t,2.5f),0,0,sheen};
    },10,12,0xffecd8);
    patch([&](float u,float t){
        return sample(panel(.60f*u,.35f+.62f*t,3.35f),162+u*(17-4*t),label+77+43*t,1.02f);
    },6,8,kittyFabric);
    for(float s:{-1.f,1.f}) {
        for(int j=0;j<3;++j){
            float t=.42f+.17f*j;
            auto a=panel(s*.35f,t,5),b=panel(-s*.35f,t+.17f,5);
            thread(a,b,1.19f,0x86304a);
            oval(a,{1.5f,1.44f,1.31f},0xe8b787);
        }
        auto laceEdge=[&](float t){
            float w=std::cos(t*tau*8);
            return panel(s,t,3.8f)+chest(s*(8+1.1f*w),133,2.6f*w)-chest(0,133,0);
        };
        for(int i=0;i<32;++i) {
            float t=i/32.f,b=t+1/32.f;
            P a=panel(s,t,3.4f),c=panel(s,b,3.4f),l=laceEdge(t),h=laceEdge(b);
            float v=.91f+.24f*std::sin(t*tau*8+.6f);
            facet(a,c,l,0xf798a3,v);facet(c,h,l,0xf798a3,v+.07f);
            thread(a,c,1.47f,0xba784f);thread(l,h,.89f,0xffd3d4);
            thread(panel(.92f*s,t,3.2f),panel(.92f*s,b,3.2f),.88f,0xffda86);
        }
    }

    // Paired satin loops, pin and long folded tails share the chest frame.
    auto across=chest(1,141,26)-chest(0,141,26),down=chest(0,142,26)-chest(0,141,26);
    float sway=std::sin(3.6f*stageTime)+2*r.gait.weight*r.gait.trail;
    for(float s:{-1.f,1.f}){
        for(int layer:{0,1}){
            patch([&](float u,float t){
                float fold=std::sin(u*4+s)*t;
                float x=s*(4+10*t)+u*(layer?6.8f:10.f)+sway*t;
                float y=139+(layer?25:37)*t+t*(3*s*u+fold);
                float z=36+layer*3.f-2*t+1.4f*fold;
                return Mapped{chest(x,y,z),0,0,.94f+.16f*fold-.22f*(1-t)};
            },6,4,layer?0xe48884:0x9eadd8);
        }
        patch([&](float u,float t){
            float x=5+17*t+2.5f*(1-u*u)*t;
            float y=u*(6+8*t)-1.5f*t;
            float fold=std::cos(u*9+.4f)*(.94f-.43f*t);
            float depth=38+4*std::sin(t*2.8f)-2*u*u+1.58f*fold;
            return sample(chest(x*s,139+y,depth),162+s*(15+37*t),bow+46+1.57f*y,
                          1+.34f*fold-.3f*smooth((.42f-t)/.4f));
        },12,6,kittyFabric);
    }
    surface<20>(11,kittyFabric,[&](int j,float x,float z){
        float v=(j-5)*.2f,q=std::sqrt(std::max(0.f,1-v*v));
        return sample(chest(8.4f*x*q,139+v*7.f,46+3*z*q),162+24*x*q,bow+44+20*v,1.03f);
    });
    // The blue heart on the front and the small white back badge are
    // deliberately distinct appliques in the two provided videos.
    for(int i=0;i<16;++i)for(int j=0;j<7;++j) {
        auto collar=[&](float u,float t) {
            float edge=1-u*u;
            return project(sample(chest(-u*(32-4*t),123+t*(22+10*edge)+4*edge,
                                         -11-edge*10-5*t),
                                  160+u*(85-18*t),sailor+71+89*t-9*u*u,1.f));
        };
        float u=i/8.f-1,t=j/7.f;
        auto a=collar(u,t),b=collar(u+.125f,t),c=collar(u,t+1.f/7),d=collar(u+.125f,t+1.f/7);
        triangle(a,b,c,kittyFabric,true);triangle(b,d,c,kittyFabric,true);
        if(!j)oval(chest(-u*28,159-14*u*u,-27+9*u*u),{3.4f,4.4f,2.4f},candy);
    }
    P tie=chest(0,204,20);
    ribbon(tie,across,down,11,berry,candy);
    for(float s:{-1.f,1.f}) {
        P p=chest(s*17,211+1.3f*std::sin(4*stageTime+s)*r.gait.weight,21);
        oval(p,{7,7.9f,7},sugar);
        for(int i=0;i<8;++i)oval(p+P{6*std::sin(i*tau/8),6*std::cos(i*tau/8),1},{2,2,2},lace);
    }

    // Continue the waist into a bell skirt. Its folds follow the hips
    // while the front is pushed out by the leading knee on each stride.
    const auto& g=r.gait;
    float wind=g.weight*(g.run?1.f:.42f),lift[2]{};
    if(g.weight>0)for(int i=0;i<2;++i) {
        auto step=g.foot[i];
        P thigh{0,step.kneeY-gait::hipY-g.drop,step.kneeZ};
        if(g.run) {
            auto leg=runLeg(r,i);
            thigh=leg.knee-leg.hip;
        }
        lift[i]=std::max(0.f,std::atan2(thigh.z,thigh.y)-.28f)*g.weight;
    }
    auto hem=[&](float a,float t,float out=0.f,float length=0.f) {
        float x=std::sin(a),z=std::cos(a),q=t*t;
        float pleat=std::sin(11*a+.8f*t),rim=std::cos(18*a+.6f*t);
        float kick=(.25f*blend(lift[0],lift[1],smooth(.5f+x))+.75f*std::max(lift[0],lift[1]))*smooth(z+.32f);
        float flare=1-std::cos(t*1.61f);
        float flutter=std::sin(stageTime*3.6f+2*a-3*t);
        // Gather at the waistband and turn the pink overskirt under
        // before the pleated satin and white petticoat fan out below.
        float balloon=11*std::sin(2.86f*t)*t-4*smooth((t-.87f)/.13f);
        float radius=24+39*t+4*flare+balloon+out+(2.9f-1.1f*t)*pleat*t
                     +q*(1.48f*rim+1.4f*flutter+6*wind);
        float trail=wind*smooth(-z+.27f);
        float drop=101*t+q*(2.1f*rim+1.7f*flutter-20*trail)+length;
        float depth=radius*.81f*z-32*q*trail;
        if(kick>0) {
            // Rotate the cloth from the hip, so at maximum leg flexion
            // the leading thigh remains below the moving front panel.
            float reach=std::max(0.f,drop-18.f),travel=std::sin(kick);
            drop-=(1-std::cos(kick))*reach+.61f*depth*travel*smooth(t*4);
            depth+=travel*reach*.91f;
        }
        return skirt({95+radius*x,203+drop,depth});
    };
    for(int i=0;i<3;++i) {
        unsigned color=i==0?0xfff1e4:i==1?0xf79999:0xf596a5;
        int count=i==2?14:6;
        surface<72>(count,color,[&](int j,float x,float z) {
            float a=std::atan2(x,z),u=j/float(count-1);
            float t=i==2?.945f*u:.866f+u*.134f;
            float gather=std::cos(a*18+t);
            float light=.936f-.083f*x+.063f*std::sin(11*a+.8f*t)+.048f*std::cos(6*a+t*1.3f);
            float drape=i==2?0.f:i==1?8.f:19.f;
            float spread=i==2?0:(i==1?11.f:14.f)*u-4+3*std::sin(18*a)*u;
            float hj=i==2?0:(i==1?2.3f:2.9f)*std::cos(18*a+.55f)*u;
            if(i<2)light=.92f-.08f*x+.216f*std::cos(18*a+.7f)-.25f*(1-u);
            if(i==2)light+=.081f*std::sin(u*3.86f)-.079f*std::cos(a*9)*u-.17f*(j==0)
                         +.118f*gather*(1-u)-.154f*smooth((u-.87f)/.13f);
            return Mapped{hem(a,t,spread,drape*u+hj),0,0,light};
        },72,true);
    }
    for(int i=0;i<72;++i) {
        float a=i*tau/72,b=(i+1)*tau/72;
        auto piping=[&](float angle,float u){
            return hem(angle,.866f+.134f*u,11*u-3.3f+3*std::sin(18*angle)*u,
                       (8+2.3f*std::cos(18*angle+.55f))*u);
        };
        thread(piping(a,1),piping(b,1),1.16f,0xb75564);
        thread(piping(a,.76f),piping(b,.76f),1.17f,0xffdb86);
        if(i%3==0)thread(hem(a,.91f,1),hem(b,.91f,1),1.1f,0xffddd8);
    }
    for(int i=0;i<2;++i)for(float s:{-1.f,1.f}){
        float t=.27f+.117f*i;
        thread(hem(-.85f+.077f*s,t,1.35f),hem(-.85f-.077f*s,t+.09f,1.35f),1.13f,0xffefd1);
    }
    // The periwinkle inverted pleat and small bows sit opposite the
    // name patch. Keep them attached to the same panels on turns.
    for(int i=0;i<9;++i){
        float t=i/9.f,u=(i+1)/9.f;
        auto insert=[&](float s,float t){return hem(-.85f+s*.135f*t,.59f+.41f*t,2+3*t,7*t);};
        for(float s:{-1.f,1.f}) {
            facet(insert(0,t),insert(s,t),insert(s,u),s<0?0xb3caee:0xf6efff);
            facet(insert(0,t),insert(s,u),insert(0,u),s<0?0xb3caee:0xf6efff);
        }
    }
    for(int i=0;i<7;++i) {
        float a=(i-1)*tau/7+.46f;
        P p=hem(a,.785f,5);
        P u=(hem(a+.02f,.785f,5)-p).normal(),v=(hem(a,.805f,5)-p).normal();
        ribbon(p,u,v,14,0xd75b87,0xffbfd2,true);
        P front=u.cross(v).normal();
        P gold=p+front*6;
        for(int j=0;j<10;++j) {
            auto point=[&](int l){
                return gold+(u*std::sin(l*tau/10)-v*std::cos(l*tau/10))*(l%2?2.9f:5.9f);
            };
            facet(gold+front*1.4f,point(j),point(j+1),confection::gilt,j%2?.93f:1.2f);
        }
    }
    for(float a:{-.85f,.52f}) {
        for(int j=0;j<2;++j) {
            float t=.58f+.09f*j;
            P p=hem(a,t,3);
            ribbon(p,(hem(a+.02f,t,3)-p).normal(),(hem(a,t+.02f,3)-p).normal(),8,j?blue:berry,blush,true);
        }
    }
    for(int j=0;j<12;++j) {
        float t=j*.031f;
        oval(hem(.58f,t,1),{4,2.9f,3.6f},j%2?0xca5c82:candy);
    }
    // The blue scalloped binding and embroidery are sampled together.
    patch([&](float u,float t) {
        float v=std::abs(u),edge=std::sqrt(std::max(0.f,1-(v*2-1)*(v*2-1)));
        float y=blend(7-6*edge,39-26*std::pow(v,1.7f),t);
        float f=.285f+y*.0084f;
        float a=.58f+u*17.5f/(26+38*f);
        return sample(hem(a,f,4.f+2*(1-v)),203+22*u,label+174+y-3*u,.85f);
    },16,9,kittyFabric);
    ribbon(hem(3.14159f,.058f,3),{-1,0,0},{0,1,0},16,berry,candy,true);
    oval(hem(3.14159f,.147f,9),{10,10,10},sugar);
}

template<class Boot,class Tube> void Model::kittyLeg(Boot boot,Tube at) {
    using namespace confection;
    // The common ankle tube keeps both sides of the ribbed stocking
    // connected to the shoe during a toe roll.
    part(PixelArt::Face);
    surface<16>(8,0xffd3c3,[&](int i,float x,float z) {
        return Mapped{at(i,x,z),0,0,.91f+.07f*z-.09f*x};
    });
    part(PixelArt::Stage);
    surface<24>(12,0xf8d5ce,[&](int i,float x,float z){
        float rib=std::cos(std::atan2(x,z)*11);
        return Mapped{at(i+7,x,z,.28f+.19f*rib),0,0,.92f+.056f*rib+.07f*z-.08f*x};
    });
    for(int j=0;j<16;++j) {
        float a=tau*j/16;
        oval(at(7,std::sin(a),std::cos(a),1),{2.7f,3.6f,2.8f},sugar);
    }
    for(float s:{-1.f,1.f})for(int j=7;j<17;++j) {
        thread(at(j,.45f*s,.89f,1),at(j+1,.45f*s,.89f,1),.94f,0xfff6df);
        if(j>8)thread(at(j,.36f*s,.93f,1),at(j+1,-.36f*s,.93f,1),.62f,0xffecd7);
    }
    auto badge=[&](float x,float y,float z){
        P a=at(6,x,.97f,z),b=at(7,x,.97f,z);
        return a+(b-a)*y;
    };
    oval(badge(0,.51f,1),{7.7f,5.2f,2.2f},0xffeed7);
    for(float s:{-1.f,1.f}){
        oval(badge(s*.37f,.46f,3.1f),{.94f,1.15f,.98f},0x562e45);
        oval(badge(s*.48f,.10f,1.2f),{2.21f,2.4f,1.7f},s>0?0xd45474:lace);
    }
    for(int i:{8,11,14}) {
        P p=at(i,0,1,1.3f);
        ribbon(p,(at(i,1,0)-at(i,-1,0)).normal(),(at(i+1,0,1)-p).normal(),
               i==8?6.f:4.4f,i==8?0xf7c3bc:0xf3c5bf,lace);
    }
    lathe<16>({{35,0,8,8},{42,0,9,9},{47,0,10,12,3},{53,0,10,19,9}},
              lace,[&](P p,float x,float z){return Mapped{boot(p),0,0,.9f+.09f*z-.09f*x};});
    part(PixelArt::Boot);
    auto shoe=[&](P p,float x,float z){
        return Mapped{boot(p),0,0,.93f+.19f*z-.12f*x+.19f*std::max(0.f,1-4*std::abs(x+.45f))};
    };
    lathe<20>({{42,0,9,10,-1},{46,0,10,13,1},{50,0,11,21,10},{53,0,11.6f,23,12},
               {59,0,12,23,12},{63,0,11,22,12},{64,0,0,0,12}},0xe97685,shoe);
    lathe<16>({{61,0,11,22,12},{65,0,10,21,12},{66,0,0,0,13}},0x92325c,shoe);
    lathe<16>({{29,0,9.3f,9.4f},{33,0,9.3f,9.4f}},berry,shoe);
    for(float s:{-1.f,1.f}) {
        thread(boot({0,31,9}),boot({s*10,50,12}),1.46f,berry);
        thread(boot({s*9,31,-4}),boot({s*10,45,-9}),1.61f,candy);
    }
    oval(boot({0,32,10}),{2.2f,2.2f,1.3f},confection::gilt);
    ribbon(boot({0,49,25}),boot({1,0,0})-boot({}),boot({0,1,0})-boot({}),8,berry,blush);
    oval(boot({0,48,28}),{3.1f,2.75f,3.4f},sugar);
}

void Model::kittySleeve(P shoulder,P elbow,P wrist) {
    using namespace confection;
    part(PixelArt::Stage);
    auto axis=[&](P a,P b){
        P d=(b-a).normal(),r=d.cross(std::abs(d.z)>.94f?P{1,0,0}:P{0,0,1}).normal(),f=r.cross(d);
        return [=](float t,float x,float z){return a+(b-a)*t+r*x+f*z;};
    };
    auto upper=axis(shoulder,elbow),lower=axis(elbow,wrist);
    surface<16>(8,0xfff2ea,[&](int j,float x,float z) {
        constexpr float t[]{-.19f,-.13f,0,.18f,.56f,.92f,1.05f,1.11f};
        constexpr float r[]{0,9,12,11,9.4f,9.1f,8,1};
        return Mapped{upper(t[j],x*r[j],z*r[j]),0,0,.91f+.07f*z-.07f*x};
    });
    surface<20>(13,0xfff2ea,[&](int j,float x,float z){
        constexpr float t[]{-.12f,-.05f,.08f,.32f,.51f,.58f,.69f,.72f,.74f,.79f,.81f,1,1.03f};
        constexpr float r[]{1,7,9,11,14,15,14.5f,12,9,7,7.5f,6.6f,0};
        float h=std::cos(std::atan2(x,z)*6+.39f*j),v=r[j]+h*.56f;
        return Mapped{lower(t[j],x*v,z*v),0,0,.89f+.11f*z-.08f*x+.07f*h-.16f*(j==9)};
    });
    for(float t:{.85f,.94f})oval(lower(t,0,7.2f),{1.6f,1.65f,1.6f},berry);
    surface<28>(5,candy,[&](int j,float x,float z){
        float h=std::cos(std::atan2(x,z)*7),v=7+j*(1.2f+.52f*h);
        return Mapped{lower(.96f+.042f*j,x*v,z*v),0,0,.92f+.21f*h+.09f*z};
    },28,true);
}
