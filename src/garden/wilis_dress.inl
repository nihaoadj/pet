namespace tide {
float skinLight(P normal) {
    float key=.79f*normal.z-.32f*normal.x-.53f*normal.y;
    return .82f+.234f*key+.10f*std::max(0.f,normal.x-.6f*normal.z);
}
}

template<class Top,class Skirt> void Model::wilisDress(Top top,Skirt skirt,const Rig& r) {
    using tide::uv;
    part(PixelArt::Skin);
    auto chest=[&](float x,float y,float z){return top({95+x,y,z});};
    P head=local(r.chin,2-19*r.leanBack+r.gait.weight*r.gait.chest*1.1f);
    auto neck=[&](float x,float y,float z) {
        P fixed=chest(x,y,z);
        return fixed+(head+P{x,y-110,z}-fixed)*smooth((128-y)/24);
    };
    // The front and back meet at the neck and part around the armholes.
    // Both sleeves start on these same vertices, even during a torso twist.
    struct ChestRow {float y,width,depth,opening,offset=0;};
    constexpr ChestRow rows[]{
        {91,11,10,0,3},{104,9,10,0,2},{115,8,10,0},{121,11,12,0},
        {125,17,13,0},{126,18,13.7f,5},{129,19,14.8f,9.4f},
        {133,20,16,12},{138,21,17,13.3f},{143,22,18,12.6f},
        {147,23,19,9.8f},{150,24,19.6f,5.3f},{151,25,20,0},
        {158,30,20,0},{169,24,17,0}};
    P right=(chest(10,138,0)-chest(0,138,0)).normal();
    P front=(chest(0,138,10)-chest(0,138,0)).normal();
    P down=front.cross(right).normal();
    for(float face:{1.f,-1.f}) {
        surface<24,false>(int(std::size(rows)),face>0?wilisCollar:0xf6cdcb,[&](int j,float x,float z) {
            auto q=rows[j];
            float flat=q.opening/q.depth;
            float u=face*blend(x,std::asin(x)*(4/tau),flat);
            float lateral=q.width*u;
            float crease=q.y+.36f*std::abs(lateral)-135.5f;
            float collar=face>0?smooth((std::abs(lateral)-1)/6)*smooth((20-std::abs(lateral))/7):0;
            float relief=collar*(.85f*tide::falloff((crease+3)/4,0)-.52f*tide::falloff(crease/4,0));
            P p=neck(lateral,q.y,q.offset+face*blend(q.opening,q.depth,z)+relief);
            float rise=smooth((q.y-114)/12)*(1-smooth((q.y-125)/16));
            P normal=right*(u*(1-.64f*flat))+front*(face*blend(z,1,flat))-down*(.65f*rise);
            float light=tide::skinLight(turn.yaw(normal.normal()))-.14f*smooth((119-q.y)/15);
            light-=.04f*smooth((q.y-121)/9)*smooth((155-q.y)/12);
            Mapped point=uv(p,227.5f+3.2f*lateral,wilisBodice+22.5f+3.2f*(q.y-125),light);
            if(j>=4 && j<=12 && std::abs(x)>.999f) {
                auto& socket=wilisArmhole[u>0];
                int k=u*face<0?j-4:20-j;
                socket.edge[k%16]=point;
            }
            return point;
        },6);
    }
    for(int i=0;i<2;++i) {
        auto& socket=wilisArmhole[i];
        socket.center=chest(i?30.f:-30.f,138,0);
        socket.out=i?right:right*(-1);
        socket.front=front;
    }
    part(PixelArt::Filigree);
    // The heart and its silver fittings replace the three front beads.
    for(float d:{-1.f,1.f})
        thread(neck(3.5f*d,123.6f,15.2f),neck(6.8f*d,122.9f,12.4f),.62f,0xdce4ff);
    for(int j=2;j<=20;++j) {
        float a=j*tau/22,frontness=std::cos(a);
        float width=(j==2 || j==20)?11.35f:12.15f;
        P p=neck(width*std::sin(a),116.7f+7.5f*frontness,15.3f*frontness);
        float radius=1.78f+.18f*frontness;
        surface<8,false>(5,wilisPearl,[&](int k,float x,float z) {
            constexpr float ys[]{-1,-.7071f,0,.7071f,1},rs[]{0,.7071f,1,.7071f,0};
            P n=turn.yaw({x*rs[k],ys[k],z*rs[k]});
            return Mapped{p+P{x*rs[k],ys[k],z*rs[k]}*radius,texX+n.x,texY+n.y,1};
        });
    }
    auto gem=[&](P p,float width,float height,unsigned color) {
        P up{0,height,0},out{width,0,0},tip=p+P{0,0,2.4f};
        facet(p-up,p-out,tip,color,.87f);facet(p-up,p+out,tip,color,1.19f);
        facet(p+up,p-out,tip,color,1.15f);facet(p+up,p+out,tip,color,.73f);
        oval(tip+P{-.48f,-1,.52f},{.81f,.86f,.84f},0xffffff);
    };
    // The 83 s pendant has a silver setting, a navy bevel and a smaller
    // heart reflected in the stone. The mount follows the collar in 3D.
    constexpr V heart[]{
        {0,-1.81f},{1.36f,-3.08f},{2.9f,-3.17f},{4.18f,-2.4f},{4.79f,-.82f},
        {4.51f,.47f},{3.86f,1.37f},{0,4.94f},{-3.86f,1.37f},{-4.51f,.47f},
        {-4.79f,-.82f},{-4.18f,-2.4f},{-2.9f,-3.17f},{-1.36f,-3.08f}};
    struct Bevel {float scale,depth;unsigned color;};
    constexpr Bevel facets[]{
        {1,0,0x5a536e},{1,.92f,0xbac3e2},{.85f,1.18f,0x222355},
        {.73f,1.53f,0x383b95},{.56f,1.70f,0xa3bcff},{.41f,1.88f,0x5762bd},{0,2.2f,0}};
    auto jewel=[&](float x,float y,float z){return neck(x,125+y,15.1f+.24f*y+z);};
    for(size_t j=0;j<std::size(heart);++j) {
        auto at=[&](size_t index,const Bevel& row) {
            V q=heart[index%std::size(heart)]*row.scale;
            return jewel(q.x,q.y,row.depth);
        };
        V a=heart[j],b=heart[(j+1)%std::size(heart)];
        float shine=std::clamp(.94f+.08f*(b.y-a.y)-.06f*(b.x-a.x),.70f,1.25f);
        for(size_t k=0;k+1<std::size(facets);++k) {
            auto outer=facets[k],inner=facets[k+1];
            P p=at(j,outer),q=at(j+1,outer),s=at(j,inner),t=at(j+1,inner);
            facet(p,q,s,outer.color,shine);
            if(inner.scale>0)facet(q,t,s,outer.color,shine+.07f);
        }
    }
    oval(jewel(1.95f,.72f,1.9f),{.65f,.44f,.36f},0xf4ffff);
    thread(jewel(0,4.26f,.84f),jewel(0,8.68f,.86f),.45f,0xa6a9c7);
    for(int j=0;j<3;++j) {
        P p=jewel(0,5.24f+j*.91f,.6f);
        oval(p,{.59f,.57f,.55f},j==1?0xe4ebff:0x9b9cb6);
    }
    // Use the actual cyan-to-sapphire refraction from the pear cut.
    surface<12>(7,wilisSilk,[&](int j,float x,float z) {
        constexpr float h[]{0,.8f,2.4f,3.61f,4.48f,4.98f,5.14f};
        constexpr float width[]{0,.62f,1.18f,1.48f,1.19f,.72f,0};
        float dx=width[j]*x;
        P p=jewel(dx,7.59f+h[j],.79f+width[j]*z);
        return uv(p,228.3f+dx*2.73f,wilisBodice+48.4f+2.62f*h[j],1.05f-.12f*x);
    });
    // Bodice. Free petal edges fold out from the corset. The brooch
    // follows the centre seam when the rib cage twists above the hips.
    part(PixelArt::Stage);
    surface<56>(14,wilisSilk,[&](int i,float x,float z) {
        float a=std::atan2(x,z),k=i/13.f,flute=std::cos(12*a+.37f);
        float flounce=(1-k)*(1-k);
        float size=blend(34,22,smooth(k))+(1.1f+1.3f*flute)*flounce;
        float y=blend(146,211,k)+flounce*(4*flute+3*z);
        float u=213+size*x*3.41f-12*k;
        float v=wilisBodice+blend(81,256,k)+flounce*(5*flute+3*x);
        if(z<0){u=211+x*75;v=wilisBodice+83+135*k;}
        return uv(chest(x*size,y,z*(19+8*std::sin(k*4)+2*flute*flounce)),u,v,1.02f+.12f*flute*flounce);
    },56,true);
    for(int i=-2;i<=2;++i) {
        float s=float(i),theta=.525f*s;
        Vertex verts[2][9];
        for(int j=0;j<9;++j) {
            float t=j*.125f;
            auto& now=verts[j%2];auto& prev=verts[1-j%2];
            for(int l=0;l<9;++l) {
                float x=l*.25f-1;
                float a=theta*(1-.72f*t)+x*(.37f-.14f*t);
                float bend=std::sin(t*3.2f);
                float y=blend(144+3*std::cos(4*s)+6*x*x,198,t);
                float dx=(36-15*t)*std::sin(a);
                float z=(24+8*bend-6*t)*std::cos(a)+2.8f*(1-x*x);
                auto p=chest(dx,y,z);
                now[l]=project(uv(p,213+dx*3.58f-15*t,wilisBodice+75+151*t+13*x*x,1.05f-.096f*x));
                if(l&&j) {
                    triangle(prev[l-1],prev[l],now[l-1],wilisSilk,true);
                    triangle(now[l-1],prev[l],now[l],wilisSilk,true);
                }
            }
        }
    }
    // Pink bow with faceted blue crystal star and an offset spray.
    auto bow=chest(-3,202,25);
    for(int j=0;j<8;++j) {
        float a=j*tau/8-.24f;
        P radial{std::sin(a),std::cos(a),0},wide{radial.y,-radial.x,0};
        P center=bow+radial*11,mid=center+P{0,0,1.8f},last=bow+radial*(j%2?18.f:14.f);
        facet(bow,mid,center-wide*4,0xe297c8);
        facet(bow,mid,center+wide*4,0xffc9df);
        facet(mid,last,center-wide*4,0xffb9d9);
        facet(mid,last,center+wide*4,0xce80b9);
        gem(bow+radial*(j%2?8.1f:6.6f)+P{0,0,2},2.45f,3.5f,j%2?0xe3ebff:0x8bd6ff);
    }
    gem(bow+P{0,0,4},4.1f,5,0x475cb6);
    for(int j=0;j<3;++j)gem(chest(8+4.f*j,196-3.f*j,23),2.7f,3,0x96caff);
    float move=r.gait.weight,beat=2.43f*stageTime;
    float speed=move*(r.gait.run?1:.55f);
    float dance=bloomAge<0?0:tide::weight(bloomAge);
    // Three independent ruffles cut on a bias. The edge sparkles are
    // anchored to the folds, so they travel with a swaying skirt.
    for(int tier=2;tier>=0;--tier) {
        float n=float(tier);
        auto edge=[&](float x,float z,float k) {
            float a=std::atan2(x,z),fold=std::sin(a*9+.65f*n+.24f*k);
            float ripple=std::sin(a*5+beat-.51f*n);
            float rad=23+10*n+k*(24-2*n)+k*(fold*3+ripple*(1+2*move+2*dance));
            float y=202+23*n+42*k+5*x+k*(7*x+4.1f*fold+1.7f*ripple);
            float sweep=smooth((y-215)/100);
            float depth=rad*(.84f+.16f*speed);
            y-=speed*std::abs(z)*k*(10+6*n);
            float u=209+(178-15*(1-k))*x;
            float v=wilisBodice+255+85*n+109*k+35*x-13*fold;
            if(tier==0){u=204+(.52f+.48f*k)*139*x;v=wilisBodice+241+113*k+42*x;}
            v=std::min(wilisTrain-6.f,v);
            P p=skirt({95+x*rad+sweep*(dance*6+2)*std::sin(beat-.52f*n),y,
                       z*(depth+28*speed*sweep)-18*speed*sweep});
            return uv(p,std::clamp(u,52.f,388.f),v,.95f+.10f*fold+.06f*ripple+.09f*z);
        };
        surface<56>(9,wilisSilk,[&](int row,float x,float z){
            return edge(x,z,row/8.f);
        },56,true);
        part(PixelArt::Filigree);
        constexpr unsigned crystal[]{0xe2dbff,0x72c7ea,0xffe7fb,0xa9b7f7,0xfff4fa};
        for(int j=0;j<68;++j) {
            float a=tau*j/68+.19f*n,x=std::sin(a),z=std::cos(a);
            auto q=edge(x,z,.96f-.083f*std::sin(19*a));
            P p=q.p+P{x,0,z}*2.1f;
            float light=std::pow(std::max(0.f,std::cos(beat*1.99f+j*2.67f+n)),12.f);
            float h=1.45f+light*1.36f;
            P dx{h*z,0,-h*x},dy{0,h,0};
            facet(p-dx,p-dy,p+dx,crystal[j%5],1.14f);
            facet(p-dx,p+dy,p+dx,crystal[(j+1)%5],.94f);
            if(light>.84f)thread(p-dy*1.63f,p+dy*1.63f,.62f,0xffffff);
        }
        part(PixelArt::Stage);
    }
    // Split translucent-looking train. Each side is a two-sided
    // sector so the feet and the darker underside remain visible.
    for(float d:{-1.f,1.f}) {
        Vertex grid[2][25];
        for(int i=0;i<=12;++i) {
            float t=i/12.f;
            auto& now=grid[i%2];auto& prev=grid[1-i%2];
            for(int j=0;j<=24;++j) {
                float k=j/24.f;
                float a=(.045f+.19f*t)+(3.15f-.19f*t)*k;
                float x=d*std::sin(a),z=std::cos(a);
                float fold=std::sin(9*a+.79f*d+1.2f*t);
                float flutter=std::sin(beat*1.8f+4*a-3*t);
                float radius=46+t*(16+9*flutter+7*dance)+fold*4;
                float y=259+t*(130-14*z)+t*t*(fold*10+10*flutter+7*x+
                        10*std::sin(a*17)-speed*(80+10*z));
                P p=skirt({95+radius*x+9*t*t*std::sin(beat-1.26f)*dance,
                          y,z*(41+10*t+6*fold+9*speed)-t*t*(61*speed+9)});
                float u=d>0?255+108*std::abs(x):148-81*std::abs(x);
                float v=wilisTrain+105+t*166+7*fold;
                now[j]=project(uv(p,u,v,.89f+.15f*fold+.13f*z+.22f*t));
                if(i && j) {
                    triangle(prev[j-1],prev[j],now[j-1],wilisSilk,true);
                    triangle(now[j-1],prev[j],now[j],wilisSilk,true);
                }
            }
        }
    }
}

void Model::wilisSleeve(int index,P shoulder,P elbow,P wrist) {
    part(PixelArt::Skin);
    const auto& socket=wilisArmhole[index];
    // Keep the ends of the clavicles attached to the animated rib cage.
    // The hand target and elbow are still set by the action or the prop.
    P root=socket.center+(shoulder-socket.center)*.36f;
    P upper=(elbow-root).normal(),lower=(wrist-elbow).normal();
    P across=socket.front*(index?-1.f:1.f);
    across=(across-socket.out*socket.out.dot(across)).normal();
    // Parallel transport prevents a sudden twist when a raised arm
    // points at the camera. Transport across the elbow in two steps.
    auto transport=[](P u,P from,P to) {
        P v=u-(from+to)*(u.dot(to)/std::max(.001f,1+from.dot(to)));
        return (v-to*v.dot(to)).normal();
    };
    P sideA=transport(across,socket.out,upper),frontA=sideA.cross(upper);
    P bisector=(upper+lower).normal();
    P sideB=transport(transport(sideA,upper,bisector),bisector,lower);
    P frontB=sideB.cross(lower);
    auto arm=[&](float t,float x,float z){return root+upper*t+sideA*x+frontA*z;};
    auto cuff=[&](float t,float x,float z){return wrist-lower*t+sideB*x-frontB*z;};
    // A single loft from clavicle to wrist. Allow the outside of the
    // deltoid a longer tangent than the soft fold under the raised arm.
    float bend=.5f*(1-upper.dot(lower));
    float span=std::min(7+7*bend,.36f*std::min((elbow-root).length(),(wrist-elbow).length()));
    P start=elbow-upper*span,end=elbow+lower*span;
    surface<16,false>(18,0xf6cdcb,[&](int j,float x,float z) {
        P p{},normal=sideA*x+frontA*z;
        if(j<=5) {
            int k=int(std::lround(std::atan2(x,z)*16/tau));
            const auto& edge=socket.edge[(k+16)%16];
            if(j==0)return edge;
            P a=edge.p;
            P b=arm(14,10*x,10*z);
            float arc=std::clamp(.5f+.5f*normal.dot(socket.out),0.f,1.f);
            P c=a+socket.out*(3+11*arc)+P{0,1.8f*z,0};
            P d=b-upper*(3+24*arc);
            float t=j*.2f,s=1-t;
            p=a*(s*s*s)+c*(3*s*s*t)+d*(3*s*t*t)+b*(t*t*t);
            // Share the edge irradiance as well as its position. Separate
            // finite differences on either patch would draw a vertical seam.
            float light=blend(edge.light,tide::skinLight(turn.yaw(normal)),smooth(t));
            return Mapped{p,0,0,light+t*s*(.074f*z-.024f)};
        } else if(j<=8) {
            float t=(j-5)/3.f;
            float radius=blend(10,7.2f,t)+.55f*(1-t)*t;
            P b=root+upper*14;
            p=b+(start-b)*t+normal*radius;
        } else if(j<=12) {
            float t=(j-8)*.25f,s=1-t;
            P tangent=(upper*s+lower*t).normal();
            P u=transport(sideA,upper,tangent);
            normal=u*x+u.cross(tangent)*z;
            p=start*(s*s)+elbow*(2*t*s)+end*(t*t)+normal*(7.2f+.4f*t);
        } else {
            constexpr float radii[]{7.85f,7.45f,6.44f,5.43f,5.14f};
            normal=sideB*x+frontB*z;
            p=end+(wrist-end)*((j-12)*.2f)+normal*radii[j-13];
        }
        return Mapped{p,0,0,tide::skinLight(turn.yaw(normal))+.036f*smooth((j-5)*.3f)};
    });
    part(PixelArt::Stage);
    for(int i=0;i<2;++i) {
        surface<24>(5,wilisSilk,[&](int j,float x,float z) {
            float f=std::cos(6*std::atan2(x,z)),t=j*.25f;
            float size=11+t*(5+1.6f*f)-i;
            P p=arm(6+7.f*i+t*(11+f*2),size*x,size*z);
            // Stay inside the satin petals. The video background crosses
            // the outside of the first flounce at the old UV coordinates.
            float u=i?96+9*x:323+8*x;
            return tide::uv(p,u,wilisBodice+107+i*34+18*t,1.04f+.13f*f);
        },24,true);
    }
    part(PixelArt::Filigree);
    for(int j=0;j<11;++j) {
        float x=std::sin(tau*j/11),z=std::cos(tau*j/11);
        oval(arm(24+2*x,x*14,z*14),{1.4f,1.6f,1.4f},0xe9f6ff);
        oval(cuff(4,9*x,9*z),{1.87f,2.3f,1.9f},j%3?0xe2faff:0x98cfff);
    }
    oval(cuff(-1,0,0),{7,7,7},0xd693bc);
    flower(wrist+P{0,0,7},6,0xf393bc,0xffefd9);
    flower(wrist+P{3,6,6},4.9f,0xac9dda,0xfff4ff);
}

template<class Boot,class Tube> void Model::wilisLeg(Boot boot,Tube at,int i) {
    part(PixelArt::Stage);
    surface<16>(19,0xd3cffb,[&](int j,float x,float z) {
        return Mapped{at(j,x,z),0,0,.74f+.09f*z-.075f*x+.24f*smooth((j-6.f)/6)};
    });
    constexpr unsigned plum=0x633652;
    for(float s:{-1.f,1.f}) {
        for(int j=0;j<32;++j) {
            auto ribbon=[&](float t,float k){
                float a=s*(t*.82f+.4f);
                float y=std::clamp(9+t+k,8.f,18.f);
                int row=int(y);
                auto p=at(row,std::sin(a),std::cos(a),.83f);
                auto q=at(std::min(18,row+1),std::sin(a),std::cos(a),.83f);
                return p+(q-p)*(y-row);
            };
            float u=j*.28f;
            P a=ribbon(u,-.235f),b=ribbon(u,.235f),c=ribbon(u+.28f,-.235f),d=ribbon(u+.28f,.235f);
            facet(a,b,c,plum);facet(c,b,d,plum,1.1f);
        }
    }
    P bow=at(9,i?.97f:-.97f,.23f);
    for(float d:{-1.f,1.f})oval(bow+P{d*4,-2,0},{4,3,2.3f},plum);
    auto shoe=[&](P p,float x,float z){return Mapped{boot(p),0,0,.94f+.17f*z-.08f*x};};
    lathe<16>({{34,0,8,8},{45,0,9,10},{50,0,10,15,5},{56,0,10,19,11}},0xdacbf0,shoe);
    lathe<20>({{44,0,8.4f,8},{51,0,10,18,8},{54,0,10,23,11},
        {61,0,9.5f,22,11},{64,0,8,21,11},{64,0,0,0,11}},0x86415a,shoe);
    lathe<16>({{61,0,9.6f,22,11},{65,0,8,21,11},{65,0,0,0,11}},0x452443,shoe);
    for(float s:{-1.f,1.f})thread(boot({s*7,37,6}),boot({-s*6,52,21}),1.9f,plum);
    P stone=boot({0,52,32});
    oval(stone,{4.1f,3.2f,4.2f},0x4984ed);oval(stone+P{-1,-2,2},{1.6f,1.4f,1.7f},0xeafcff);
}

void Model::wilisBag(const Handle& handle,float amount) {
    if(amount<.025f)return;
    part(PixelArt::Filigree);
    auto bag=[&](P p){return handle(p*amount);};
    for(int j=-6;j<=6;++j) {
        float a=j*.27f;
        P p=bag({16*std::sin(a),18-18*std::cos(a),0});
        oval(p,P{2.4f,2.4f,2.4f}*amount,0xeaf4ff);
    }
    part(PixelArt::Box);
    surface<32>(17,wilisSilk,[&](int row,float x,float z){
        float a=tau*row/32;
        float rc=std::sin(a);
        float rad=rc*(27+1.6f*std::sin(std::atan2(x,z)*7+row*.34f));
        P p=bag({x*rad,39-26*std::cos(a),z*rad*.89f});
        return tide::uv(p,232+89*x*rc,wilisPearls+122-91*std::cos(a),1.11f);
    });
    for(int j=0;j<8;++j) {
        float a=j*tau/8;
        P p=bag({24*std::sin(a),34+22*std::cos(a),9});
        flower(p,5.4f*amount,j%2?0xb495df:0xe3a0df,0xe6f5ff);
    }
}

void Model::wilisFlowers(const Rig& r) {
    part(PixelArt::Filigree);
    float t=bloomAge>=0?bloomAge:stageTime;
    float gather=tide::ramp(t,1.8f,3.92f)*(1-tide::ramp(t,4.16f,4.96f));
    float dance=bloomAge>=0?tide::weight(t):0;
    float time=stageTime*1.64f;
    if(bloomAge<0)gather=0;
    P center=local(r.belt);
    auto star=[&](P p,float radius){
        for(float d:{-1.f,1.f}) {
            P u{radius*.2f,0,0},v{0,radius,0};
            facet(p-u,p+u,p+v*d,0xf9ffff);
            facet(p-v*.18f,p+v*.18f,p+u*(4*d),0xa5efff);
        }
    };
    for(int i=0;i<3;++i) {
        float a=time+tau*i/3;
        float f=std::cos(a);
        P p=center+P{(92+27*dance)*std::sin(a),-47+55*std::sin(a*2.0f+.8f)+18*i,86*f};
        p=p+(center+P{12*std::sin(a),-67+11*f,85}-p)*gather;
        if(p.z>0 && p.y<center.y-65 && std::abs(p.x-center.x)<55)
            p.y+=smooth((55-std::abs(p.x-center.x))/30)*(center.y-65-p.y);
        float radius=(9.75f+2.28f*f)*(1+.23f*dance);
        // Five glass petals, each divided by a pale raised midrib.
        for(int j=0;j<5;++j) {
            float b=a+tau*j/5;
            P u{std::sin(b),std::cos(b),0},v{u.y,-u.x,.41f};
            P mid=p+u*(radius*.63f)+P{0,0,2.5f};
            P tip=p+u*radius+P{0,0,1.5f};
            for(float d:{-1.f,1.f}) {
                P end=mid+v*(radius*d*.35f);
                P rim=tip+v*(radius*d*.14f)-u*(radius*.08f);
                facet(p,mid,end,0x4c77d2);
                facet(rim,mid,end,d<0?0x6ab3ff:0x94d7ff);
                facet(tip,rim,mid,0xadddff);
                thread(end,rim,.47f,0xe8faff);
            }
        }
        star(p+P{0,0,4},radius*.42f);
        for(int j=0;j<5;++j) {
            float b=a-j*.155f;
            float dist=8.f+5*j;
            star(p+P{-dist*std::cos(b),.4f*dist*std::sin(3*b),-2},
                 (1+.72f*std::sin(4*stageTime+j))*(1+gather));
        }
    }
    for(int i=0;i<24;++i) {
        float a=stageTime*.91f+i*2.4f,k=.5f+.5f*std::sin(3*stageTime+2.4f*i);
        float rad=61+14*std::cos(5*a);
        P p=center+P{rad*std::sin(a),164+31*std::sin(3*a)-42*r.gait.weight,rad*std::cos(a)};
        star(p,1.2f+2.2f*k*k);
    }
    if(gather>0)star(center+P{0,-65,96},gather*16);
}
