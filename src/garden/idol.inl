// Pixel costume. Geometry is in the same bone frames as the classic model.
// Included inside namespace garden after Model's surface templates.
namespace {
constexpr unsigned satin=0x322a52,velvet=0x201933,rose=0xff80b4,
                   pearl=0xffe5d4,aqua=0x73f6ff,lemon=0xffdf77;
P cubic(P a,P b,P c,P d,float t) {
    float u=1-t;
    return a*(u*u*u)+b*(3*u*u*t)+c*(3*u*t*t)+d*(t*t*t);
}
}

void Model::facet(P a,P b,P c,unsigned color,float light) {
    auto point=[&](P p){return project({p,0,0,light});};
    triangle(point(a),point(b),point(c),color,true);
}

void Model::flower(P center,float size,unsigned color,unsigned jewel) {
    // Four small cabochons and a contrasting pin. The pin protrudes on
    // both sides to keep the back of the wreath legible in a turn.
    for(float s:{-1.f,1.f}) {
        oval(center+P{size*.56f*s,0,0},{size*.53f,size*.4f,size*.34f},color);
        oval(center+P{0,size*.56f*s,0},{size*.40f,size*.53f,size*.34f},color);
    }
    oval(center,{size*.41f,size*.41f,size*.67f},jewel);
}

template<class Transform> auto Model::strand(Transform face) {
    // Parallel transport keeps the plait round along its curved axis.
    return [this,face](P a,P b,P c,P d,float thick,unsigned color) {
        P points[11],u[11],v[11];
        for(int j=0;j<11;++j)points[j]=face(cubic(a,b,c,d,j*.1f));
        for(int j=0;j<11;++j) {
            P dir=(points[std::min(10,j+1)]-points[std::max(j-1,0)]).normal();
            P sideVec=j?u[j-1]:dir.cross(std::abs(dir.z)>.93f?P{1,0,0}:P{0,0,1});
            u[j]=(sideVec-dir*dir.dot(sideVec)).normal();
            v[j]=u[j].cross(dir);
        }
        surface<10>(11,color,[&](int j,float x,float z) {
            float rad=thick*(j==0?.63f:j==10?.12f:j==9?.65f:1.f);
            P norm=u[j]*x+v[j]*z;
            P n=turn.yaw(norm);
            float glint=std::max(0.f,n.z*.78f-n.x*.32f-n.y*.48f);
            float rib=(j%2)?.125f:0.f;
            return Mapped{points[j]+norm*rad,0,0,.57f+.32f*n.z+.32f*glint*glint-rib};
        });
    };
}

#include "idol_head.inl"

template<class Top,class Skirt> void Model::idolOutfit(Top top,Skirt skirt,const Rig& r) {
    const auto head=idolPose(r);
    // Continue the underside of the jaw into the shoulders, with the
    // neckband on the same moving surface. The head turns independently.
    auto throat=[&](P p) {
        float t=smooth((121-p.y)/22);
        P a=top(p),b=head({201+(p.x-95)/.518f,268+(p.y-110.25f)/.518f,p.z/.518f});
        return a+(b-a)*t;
    };
    part(PixelArt::Face);
    lathe<28>({{95,95,10,11,4},{102,95,9.6f,11,2},{108,95,9.3f,11,1},
        {111,95,9.2f,10.6f},{116,95,9.65f,11},{121,95,10.6f,11.3f},
        {124,95,13.2f,12},{127,95,24,14},{134,95,35,17},
        {144,95,32,19},{155,95,29,21},{169,95,26,18}},idolSkin,[&](P p,float x,float z){
            return Mapped{throat(p),0,0,.65f+.37f*smooth((p.y-107)/12)+.04f*z-.03f*x};
        });
    part(PixelArt::Stage);
    lathe<24>({{119,95,11.4f,12},{125,95,14.8f,13}},velvet,[&](P p,float x,float z){
        p.y+=1.2f*z;
        return Mapped{throat(p),0,0,.92f+.15f*z-.10f*x};
    });
    oval(top({95,123,13}),{3.7f,3.7f,2.8f},0x4e5686);
    oval(top({95,123,16}),{2,2,1},0x88caff);
    for(float s:{-1.f,1.f}) {
        oval(top({95+2*s,130,17}),{2.7f,2.75f,2.2f},0xec53a2);
        facet(top({95+4.5f*s,131,17}),top({95,135,18}),top({95,129,20}),0xd3207a);
    }
    oval(top({93,129,19}),{1,1.1f,1},0xffd8fb);
    lathe<36>({{145,95,31,23},{151,95,32,24},{159,95,32,24},
        {174,95,28,21},{193,95,21,17},{213,95,24,20},{222,95,31,25}},satin,
        [&](P p,float x,float z){
            if(p.y<159)p.y+=(159-p.y)*(.69f*std::max(0.f,1-2.1f*std::abs(x))-.6f*std::max(0.f,-z));
            return Mapped{top(p),0,0,.9f+.2f*std::sin(x*14+p.y*.15f)-x*.12f};
        });
    // The two lapels fold over the shoulder. Their tips split into
    // spikes at the outside of the sleeve and under the neckline.
    for(float s:{-1.f,1.f}) {
        auto point=[&](float x,float y,float z){return top({95+x*s,y,z});};
        auto edge=[&](P a,P b,float radius,unsigned color){thread(a,b,radius,color);};
        P root=point(31,133,25),a=point(12,106,4),b=point(29,110,0),
          c=point(56,107,0),d=point(47,122,10),e=point(62,134,8),
          f=point(47,135,18),h=point(44,147,21),i=point(31,161,22),
          j=point(19,182,22),l=point(23,145,23);
        P rim[]{a,b,c,point(48,115,7),d,point(55,129,9),e,f,h,i,j,l,
                point(22,133,23),point(18,121,19),point(12,112,15),a};
        // Curved silk folds around the neck. The pale outer ridge picks
        // up the stage lights, the inner fold falls behind the choker.
        for(int n=0;n<15;++n) {
            unsigned rimColor=n<3?0xff9fa3:n<7?0xffc69e:n<11?0xfe97c4:0x9b325f;
            P x=root,y=root;
            auto fold=[&](P p,float t){
                P mid=point(31,133,25+12*t*(1-t));
                return p*t+mid*(1-t);
            };
            for(int k=1;k<=5;++k) {
                float t=k*.2f;
                P u=fold(rim[n],t),v=fold(rim[n+1],t);
                unsigned tint=mixRGB(n>=8?0xed80c2:0xff91ba,rimColor,t*t);
                float shine=1+.105f*std::sin(t*3.8f);
                if(k>1)facet(x,y,u,tint,shine);
                facet(u,v,y,tint,shine);
                x=u;y=v;
            }
            edge(rim[n],rim[n+1],.94f,n>=10?0xff75a9:0xffd1e1);
        }
        P back=point(30,130,-22);
        // The collar turns in behind the throat. Keep the dark lining
        // visible between the jaw and the lapel as the shoulders rotate.
        P foldTop=point(0,108,-11),foldBase=point(0,133,-12);
        facet(a,foldTop,foldBase,0x9c406b);
        facet(a,foldBase,l,0x702b50);
        facet(l,foldBase,point(7,143,6),0x542141);
        edge(a,foldTop,1.25f,0xff90bc);
        facet(back,a,c,velvet);facet(back,c,d,0x463266);facet(back,d,e,velvet);
        facet(back,e,h,0x2b2145);facet(back,h,point(27,175,-16),satin);
        facet(back,point(27,175,-16),point(6,125,-16),satin);
        edge(back,c,1.25f,rose);
        edge(point(0,154,25),point(13,146,23),1.3f,0xffb9c4);
        edge(point(13,146,23),point(23,149,18),1.3f,0xffb9c4);
        edge(point(0,187,20),point(24,172,16),1.5f,rose);
        facet(point(23,160,17),point(20,182,12),point(32,193,16),velvet);
        edge(point(20,182,12),point(32,193,16),1.1f,rose);
        flower(point(40,127,23),6.1f,s>0?aqua:lemon,0xff82cf);
        flower(point(24,117,19),4.25f,s>0?0xff64ae:aqua,0xffffff);
        flower(point(28,144,26),3.7f,0xe76dec,0xffffff);
        flower(point(53,124,14),3.5f,0xffce8e,0xfffeec);
        oval(point(35,117,19),{1.8f,1.8f,1.8f},0xffffe0);
        oval(point(32,132,28),{1.22f,1.22f,1.22f},0xfff6d8);
        // Bow loops and lacing on the back.
        for(int n=0;n<4;++n) {
            float y=159+10.f*n;
            edge(point(8,y,-23),point(-8,y+10,-23),1,0xff83b4);
        }
        oval(point(12,206,-22),{11,11,9},rose);
        facet(point(0,206,-26),point(16,217,-23),point(22,201,-27),0xffc2dd);
        facet(point(0,206,-24),point(18,226,-25),point(6,226,-30),0xea67a8);
    }
    oval(top({95,207,-28}),{6,6,5},aqua);
    for(int j=0;j<3;++j) {
        float t=1-j*.27f;
        auto heart=[&](float x,float y) {return top({95+t*x,143+t*y,-24-j*1.6f});};
        for(float s:{-1.f,1.f}) {
            unsigned c=j==0?0xff78ad:j==1?aqua:lemon;
            P line[]{heart(0,-5),heart(s*8,-12),heart(s*15,-6),heart(s*14,1),heart(0,15)};
            for(int k=0;k<4;++k)capsule(line[k],line[k+1],1.7f,1.7f,c);
        }
    }
    oval(top({95,163,25}),{6.7f,11,4},lemon);
    oval(top({95,162,28}),{5,8,3.4f},aqua);
    oval(top({95,159,30}),{4,5,3},0xff61ae);
    oval(top({94,157,33}),{1.8f,2,1.5f},0xffffff);

    // Every drop is evaluated on the same moving surface as its pleat.
    // The forward thigh lifts the corresponding panel on the passing step.
    const auto& g=r.gait;
    float lift[2]{};
    if(g.weight>0)for(int i=0;i<2;++i){
        P knee=g.run?runLeg(r,i).knee:P{0,g.foot[i].kneeY,g.foot[i].kneeZ};
        lift[i]=g.weight*std::max(0.f,knee.z-5);
    }
    constexpr int pleats=10;
    auto bell=[&](float angle,float t,float offset=0.f){
        float x=std::sin(angle),z=std::cos(angle);
        float bulge=std::sin(t*2.32f),lobe=std::cos(pleats*angle);
        float kick=std::max(0.f,z)*blend(lift[0],lift[1],smooth(.5f+x));
        float flare=(47+6*lobe)*bulge;
        float rad=23+flare+offset;
        float y=199+t*(81+5*lobe)-t*t*(kick*.28f+4*g.weight);
        float depth=20+flare*.92f+offset+t*t*kick*.52f;
        return skirt({95+x*rad,y,z*depth-t*t*g.weight*10});
    };
    surface<80>(14,satin,[&](int i,float x,float z){
        float a=std::atan2(x,z),t=std::min(1.f,i/11.f);
        P p=bell(a,t);
        if(i>=12)p=p+(skirt({95,271,0})-p)*(i==12?.28f:1.f);
        float light=.84f+.38f*std::cos(pleats*a-.64f)-x*.12f-.12f*t;
        return Mapped{p,0,0,light};
    });
    for(int j=0;j<pleats;++j) {
        float a=tau*j/pleats;
        // Concentric enamel bands. Their width narrows to a point at the hem.
        constexpr float width[]{0,.155f,.208f,.211f,.173f,.128f,.068f,0};
        constexpr unsigned foil[]{0xff99c5,0xffdf8e,0x6aeef6,0x68b1f1,0xbc8be0};
        for(int k=0;k<5;++k)for(int s:{-1,1}) {
            float u=1-k*.2f,v=u-.2f;
            auto at=[&](int n,float m) {
                return bell(a+s*width[n]*m,.32f+n*.084f+.10f*(1-m),2.3f);
            };
            P p=at(0,u),q=at(0,v);
            for(int n=1;n<8;++n) {
                P h=at(n,u),b=at(n,v);
                facet(p,q,h,foil[k],.99f-.04f*s);
                facet(h,q,b,foil[k],1.02f-.04f*s);
                p=h;q=b;
            }
        }
        flower(bell(a+.19f,j%2?.63f:.72f,4),j%2?6.6f:7.7f,j%2?lemon:aqua,0xff84ba);
        flower(bell(a-.065f,j%2?.78f:.49f,3),4.8f,j%2?aqua:0xff74c2,0xffffff);
    }

    // The thorn tails start behind the hips. Phase lag increases towards
    // the tips and the whole loop trails behind the runner.
    for(float s:{-1.f,1.f}) {
        auto vine=[&](float t) {
            P p=t<.5f?cubic({55,261,-15},{93,288,-26},{109,316,-39},{83,342,-42},2*t):
                       cubic({83,342,-42},{61,369,-44},{36,346,-36},{50,326,-36},2*t-1);
            float trail=std::sin(g.foot[0].phase*tau+s*.8f-t*3.8f);
            float sway=std::sin(stageTime*2.6f-4*t+s);
            p.x=s*(p.x+sway*t*8)+95;
            p.y+=sway*t*6-g.weight*t*(56+15*trail);
            p.z-=g.weight*t*(80+16*trail);
            return skirt(p);
        };
        P p=vine(0);
        for(int j=1;j<=22;++j) {
            P q=vine(j/22.f);
            float radius=2.6f-.085f*j;
            capsule(p,q,radius,radius,0x372d50);
            if(j%4==1)capsule(p,p+P{6*s,-7,2},2.1f,.2f,0x463855);
            if(j==4 || j==8 || j==15)flower(q,j==8?5.3f:3.8f,0xf079c2,lemon);
            p=q;
        }
    }
}

template<class Boot> void Model::dressLeg(Boot boot,int index,P hip,P knee,P ankle) {
    P up=(knee-hip).normal(),down=(ankle-knee).normal();
    auto section=[](P axis) {return (P{1,0,0}-axis*axis.x).normal();};
    P right=section(up),front=right.cross(up);
    const float swing=nymph()?summerPose.seat:0.f;
    part(swing>0?PixelArt::Stage:PixelArt::Porcelain);
    surface<16>(7,swing>0?nymphSkin:pearl,[&](int j,float x,float z){
        // The fitted qipao is closed above the side slit.
        float t=chuqing()?.53f+j*.04f:j*.137f;
        P p=hip+(knee-hip)*t+(right*x+front*z)*((chuqing()?13.6f:16)-t*3.8f);
        return Mapped{p,0,0,.95f+.1f*z-.13f*swing};
    });
    part(PixelArt::Stage);
    // A single stocking passes over the kneecap. Transport the pattern
    // over the bent joint, then into the shoe frame at the ankle.
    constexpr float radius[]{14.7f,14.5f,13,11.5f,11,10.7f,10.8f,11.1f,11.3f,11.1f,10.6f,10,9.3f,8.6f,8.2f,8,8,8.1f,8.3f};
    P center[19],sideVec[19],forward[19];
    for(int j=0;j<19;++j) {
        float t=j/4.f;
        P axis=(up+(down-up)*smooth((t-.5f))).normal();
        P p=j<4?hip+(knee-hip)*(.72f+t*.28f):knee+(ankle-knee)*((j-4)/10.f);
        if(j>=3 && j<=5) {
            float u=(j-2)*.25f;
            P a=knee+(hip-knee)*.14f,b=knee+(ankle-knee)*.2f;
            p=a*((1-u)*(1-u))+knee*(2*u*(1-u))+b*(u*u);
        }
        sideVec[j]=section(axis);
        forward[j]=sideVec[j].cross(axis);
        // The calf bulges behind the shin and tapers into the ankle.
        float calf=smooth((j-5)/4.f)*smooth((15-j)/5.f);
        center[j]=p-forward[j]*(2.35f*calf*swing);
    }
    auto at=[&](int j,float x,float z,float lift=0.f){
        float size=radius[j]*(1-.135f*swing*smooth((j-8)/6.f))+lift;
        P p=center[j]+(sideVec[j]*x+forward[j]*z)*size;
        if(j>=14) {
            P target=boot({x*size,(j-14)*10.f,z*size});
            p=p+(target-p)*smooth((j-13)*.5f);
        }
        return p;
    };
    if(chuqing()){chuqingLeg(boot,at,index);return;}
    if(wilis()){wilisLeg(boot,at,index);return;}
    if(kitty()){kittyLeg(boot,at);return;}
    if(nymph()) {
        part(swing>0?PixelArt::Stage:PixelArt::Porcelain);
        surface<16>(19,swing>0?nymphSkin:pearl,[&](int j,float x,float z){
            float shade=swing*(.1f+.115f*smooth((10-j)/6.f)+.055f*index+.085f*x*(index?-1.f:1.f));
            return Mapped{at(j,x,z),0,0,.96f+.11f*z-.07f*x-shade};
        });
        // Shape the instep and heel with the same map as the straps.
        auto sandal=[&](P p){
            float arch=swing*smooth((p.y-38)/19)*smooth((23-p.z)/31);
            p.y-=10.6f*arch+1.6f*swing*smooth((p.y-62)/4);
            p.x*=1-.15f*arch;
            return boot(p);
        };
        lathe<16>({{34,0,8,8},{43,0,9,10},{51,0,10,15,5},{57,0,11,22,11},
                   {62,0,10,21,11},{63,0,0,0,11}},swing>0?nymphSkin:pearl,[&](P p,float x,float z){
            return Mapped{sandal(p),0,0,.96f+.12f*z-.06f*x-(.075f+.055f*index)*swing};
        });
        part(PixelArt::Stage);
        // The two gold ties cross on the shin, then follow the foot into
        // the toe roll. Use the same space as the skin even on a high kick.
        for(float s:{-1.f,1.f}) {
            auto vine=[&](int j) {
                float angle=s*(j-16)*.68f+.15f;
                return at(j,std::sin(angle),std::cos(angle),1.25f-.37f*swing);
            };
            for(int j=6;j<18;++j)thread(vine(j),vine(j+1),1.04f-.13f*swing,0xd89944);
            P strap=sandal({10*s,56,19});
            thread(sandal({0,41,10}),strap,1.48f,0xdbad5b);
            thread(strap,sandal({0,54,32}),1.47f,0x90ae49);
            thread(sandal({10*s,57,24}),sandal({-3*s,53,30}),1.05f,0xb69246);
        }
        // Two iridescent wings above each ankle, behind a white blossom.
        float outward=index?1.f:-1.f;
        P pin=boot({8*outward,28,4});
        P wingTip=boot({(18+4*swing)*outward,8,-4-6*swing});
        leaf(pin,wingTip,boot({(3+1.2f*swing)*outward,2,2})-boot({0,0,0}),0xd5f4f1);
        leaf(pin,boot({(17+4*swing)*outward,22,-13-5*swing}),boot({0,4+swing,1})-boot({0,0,0}),0xb4ded8);
        thread(pin,wingTip,.88f,0xfffef1);
        flower(pin+P{0,0,2},5.4f,0xffffee,0xe8aa36);
        flower(sandal({0,54,32}),3.2f,0xfffddd,0xffb847);
        lathe<16>({{60,0,11,23,11},{63,0,11,23,11},{65,0,10,15,18},{66,0,0,0,18}},
            0xc18b44,[&](P p,float x,float z){return Mapped{sandal(p),0,0,.9f+.16f*z-.13f*x};});
        capsule(sandal({0,57,-8}),boot({0,67,-9}),3.3f,1.8f,0xbd8b3b);
        return;
    }
    surface<20>(19,0x493960,[&](int j,float x,float z){
        float shine=std::max(0.f,.45f-std::abs(x+.4f))*z;
        return Mapped{at(j,x,z),0,0,.78f+shine+.22f*z};
    });
    for(int s=0;s<4;++s) {
        float a=s*tau/4;
        auto pattern=[&](int j,float u){
            return at(j,std::sin(a+u),std::cos(a+u),.85f);
        };
        for(int j=0;j<18;++j) {
            float w=index?.21f:.72f*(1-std::abs(j%4-2)*.5f);
            float v=index?.21f:.72f*(1-std::abs((j+1)%4-2)*.5f);
            P p=pattern(j,0),q=pattern(j+1,0);
            for(float d:{-1.f,1.f}) {
                unsigned hue=s%2?0xa08ac0:0xee88b6;
                P a0=pattern(j,d*w),a1=pattern(j+1,d*v);
                facet(p,q,a0,hue,d<0?.96f:.72f);
                facet(q,a0,a1,hue,d<0?.91f:.68f);
            }
            if(j%4==1)oval(pattern(j,.87f),{1.2f,1.2f,1.2f},0xfff2d4);
        }
    }
    surface<20>(3,velvet,[&](int j,float x,float z){
        return Mapped{at(0,x,z,1.2f)+up*(j*3.f),0,0,1+.18f*x};
    });
    P pin=at(0,0,1,2.4f)+up*3;
    for(float d:{-1.f,1.f}) {
        P end=pin+right*(11*d);
        facet(pin,end-up*9,end+up*3,0x51487c);
        facet(pin,pin+up*14+right*(8*d),end+up*7,0x251b46);
        thread(pin,end-up*9,1.35f,0xba96e5);
        thread(end-up*9,end+up*3,1.35f,0x976cba);
        thread(pin,pin+up*14+right*(8*d),1.3f,0x976cba);
    }
    oval(pin,{3.7f,4,3.5f},0x988bcb);
    auto gloss=[&](P p,float x,float z) {
        float spec=std::max(0.f,.32f-std::abs(x+.34f));
        return Mapped{boot(p),0,0,.84f+.23f*z+spec*2};
    };
    lathe<20>({{30,0,9,9},{35,0,10,10},{41,0,9,10},{47,0,10,12,2},
               {51,0,11,18,8},{55,0,11,22,11},{62,0,11,22,11},{63,0,0,0,12}},velvet,gloss);
    lathe<20>({{60,0,11,14,20},{66,0,11,14,20},{68,0,9,13,20},{68,0,0,0,20}},0x18152a,gloss);
    lathe<12>({{55,0,7,6,-5},{67,0,5,5,-5},{68,0,0,0,-5}},0x201831,gloss);
    lathe<16>({{31,0,10,10},{35,0,10,10}},0x604878,gloss);
    oval(boot({0,33,10}),{2.6f,2.6f,2.6f},aqua);
    thread(boot({-6,54,29}),boot({-1,53,32}),1.4f,0xaba5df);
}

void Model::dressSleeve(P shoulder,P elbow,P wrist) {
    part(PixelArt::Porcelain);
    if(nymph())oval(shoulder,{10,10,10},pearl);
    capsule(shoulder,elbow,9,6.3f,pearl);
    oval(elbow,{6.5f,6.5f,6.5f},pearl);
    capsule(elbow,wrist,6.6f,4.8f,pearl);
    part(PixelArt::Stage);
    if(nymph()) {
        P arm=(elbow-shoulder).normal();
        P across=arm.cross(std::abs(arm.z)>.94f?P{0,1,0}:P{0,0,1}).normal();
        P forward=across.cross(arm);
        // The sleeve drapes below the shoulder and gathers on the inside.
        surface<24>(7,nymphCloth,[&](int j,float x,float z) {
            constexpr float radius[]{9.6f,13,14.8f,13.6f,15.1f,13.8f,10.2f};
            float scallop=std::sin(4*std::atan2(x,z)+.52f*j);
            P p=shoulder+arm*(8+3.5f*j+j*.63f*scallop+4*x)+(across*x+forward*z)*radius[j];
            return Mapped{p,texX+117+19*x,texY+skirtUV+52+j*9.f,.83f+.28f*scallop-.22f*x};
        },24,true);
        P stitch=shoulder+arm*10+forward*14;
        leaf(stitch,stitch+across*11-arm*7,arm*3.3f,0x70b73c);
        leaf(stitch,stitch-across*9-arm*9,arm*3.8f,0x8cca57);
        flower(stitch,5.f,0xfffef1,0xffcf68);
        P hem=shoulder+arm*24+forward*11;
        leaf(stitch,hem+across*10,arm*3.2f,0x6fc579);
        thread(stitch,hem+across*10,.85f,0xc6eb91);
        P axis=(wrist-elbow).normal();
        P u=axis.cross(std::abs(axis.z)>.94f?P{0,1,0}:P{0,0,1}).normal();
        P v=u.cross(axis);
        auto cuff=[&](int j){
            float angle=j*.55f;
            return elbow+(wrist-elbow)*(.46f+.031f*j)+(u*std::sin(angle)+v*std::cos(angle))*6.2f;
        };
        for(int j=0;j<17;++j)thread(cuff(j),cuff(j+1),1.25f,0xffc85c);
        leaf(cuff(12),cuff(12)-axis*13+u*7,u*3,0x76b849);
        flower(cuff(12),4.3f,0xfffeed,0xffb839);
        return;
    }
    auto fabric=[&](P a,P b,bool sleeve){
        P dir=(b-a).normal();
        P lateral=dir.cross(std::abs(dir.z)>.96f?P{0,1,0}:P{0,0,1}).normal();
        P front=lateral.cross(dir);
        auto point=[&](float t,float radius,float x,float z) {
            return a+(b-a)*t+(lateral*x+front*z)*radius;
        };
        if(sleeve) {
            surface<24>(11,satin,[&](int j,float x,float z) {
                constexpr float radius[]{0,12,17,18.5f,18,15,10,10.6f,15,14,7};
                constexpr float t[]{-.21f,-.14f,0,.19f,.32f,.43f,.49f,.53f,.62f,.67f,.68f};
                float fold=std::cos(8*std::atan2(x,z));
                return Mapped{point(t[j],radius[j]+fold*1.4f,x,z),0,0,.93f+.3f*fold-.2f*x};
            });
        } else {
            surface<16>(5,0x39305a,[&](int j,float x,float z){
                constexpr float radius[]{5,12,11,8,5};
                constexpr float t[]{.78f,.84f,.92f,.99f,1.08f};
                float pointy=j==1?.18f*std::cos(4*std::atan2(x,z)):0.f;
                return Mapped{point(t[j]+pointy,radius[j],x,z),0,0,1-.2f*x};
            });
        }
        surface<16>(2,rose,[&](int j,float x,float z){
            return Mapped{point((sleeve?.46f:.95f)+.055f*j,sleeve?14.f:9.f,x,z),0,0,1.f-.17f*x};
        });
        if(!sleeve)flower(point(.96f,9,0,1),3.8f,0xff81ab,aqua);
    };
    fabric(shoulder,elbow,true);
    fabric(elbow,wrist,false);
}
