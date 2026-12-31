namespace confection {
// Both wrist targets and the brass key use the same moving toy frame.
// Coordinates here are relative to the hips, before camera rotation.
struct Winder {
    P cradle,center,axis,span,face;
    Winder(welcome::Toy p,float t) {
        using namespace welcome;
        Rotation roll(p.roll),pitch(p.pitch*.42f),yaw(p.yaw);
        auto at=[&](P q){
            return P{p.x,p.y,p.z}+roll.roll(pitch.pitch(yaw.yaw(q*p.size)));
        };
        float held=pulse(t,-3.56f,-3.13f)*(1-pulse(t,.85f,1.24f));
        P origin=at({0,43,-12});
        cradle=at({0,44,0});
        center=at({0,41+16*held,-48});
        axis=(center-origin).normal();
        // The cutouts rotate edge-on around the spindle at 8.0 and 9.15 s.
        // Once released the key unwinds as the toy rounds the shoes.
        Rotation wind(180*winding(t)-150*pulse(t,.94f,1.63f)-590*pulse(t,1.74f,4.91f));
        P across=axis.cross(at({1,0,0})-P{p.x,p.y,p.z}).normal();
        span=across*wind.c+axis.cross(across)*wind.s;
        face=axis.cross(span);
    }
};
}

void Model::kittyArms(const Rig& r,int index,P shoulder,P& elbow,P& wrist,P& fingers) {
    float s=index?1.f:-1.f;
    float rest=1-r.amount;
    float sway=1.9f*std::sin(stageTime*2.5f+s);
    auto mix3=[](P a,P b,float t){return a+(b-a)*t;};
    P e=shoulder+P{s*(index?14.f:17.f),53,index?4.f:16.f};
    P h=e+P{s*((index?17.f:23.f)+sway),44,index?14.f:28.f};
    P tips=h+P{index?11.f:-2.f,24,7};
    elbow=mix3(elbow,e,rest);
    wrist=mix3(wrist,h,rest);
    fingers=mix3(fingers,tips,rest);
    if(entryAge<0)return;
    using namespace welcome;
    // The wrist holds the key, then the near palm guides the toy over
    // the shoulder. Keep the elbows bent until the fingers open.
    float t=entryAge-lead,k=weight(entryAge);
    float lift=pulse(t,.85f,1.22f),release=pulse(t,1.17f,1.84f);
    float switchSides=pulse(t,2.2f,2.84f)-pulse(t,3.05f,3.51f);
    float turnBack=pulse(t,2.72f,3.44f)-pulse(t,3.69f,4.24f);
    float roll=7*std::sin(4.3f*t+1);
    float catchToy=pulse(t,-3.86f,-3.50f);
    float hug=pulse(t,-3.48f,-3.13f);
    float hold=welcome::grip(t);
    confection::Winder key(path(std::clamp(t,-3.57f,.94f)+lead),t);
    auto world=[&](float dx,float y,float z){
        return pivot+Rotation(-r.yaw).yaw({dx,y-208,z});
    };
    P target,dir,pole;
    if(index) {
        P p=key.cradle+P{16,7,35};
        target=mix3(world(72,184,30),world(p.x,p.y,p.z),catchToy);
        target=mix3(target,world(46,187,69),lift);
        target=mix3(target,world(83+9*switchSides,188-21*turnBack+roll,44),release);
        dir=mix3({19,16,9},{-21,-15,-3},catchToy);
        dir=mix3(dir,{27,3-14*turnBack+roll,8},release);
        dir.z+=24*std::sin(.5f*tau*release);
        pole={.88f,1,.19f};
    } else {
        // Receive the jump with open fingers. Regrip the outside loop
        // between the two turns, then briefly touch the lifted toy.
        P rim=key.center+key.span*blend(-14,14,pulse(t,-1.62f,-1.36f));
        float reach=pulse(t,-2.95f,-2.48f)-pulse(t,-.34f,.04f);
        P wave=key.center+P{-39,12-21*reach,9};
        P palm=mix3(wave,rim+P{-14,10,9},hold);
        target=mix3(world(-89,203,40),world(-60,155,87),catchToy);
        target=mix3(target,world(palm.x,palm.y,palm.z),hug);
        target=mix3(target,world(-59,106,83),lift);
        target=mix3(target,world(-84,149+roll+28*turnBack-9*switchSides,48),release);
        dir=mix3({-17,19,6},{21,-5,-2},catchToy);
        dir=mix3(dir,mix3({9,-22,0},{21,-13,-6},hold),hug);
        dir=mix3(dir,{7,-17,-10},lift);
        dir=mix3(dir,{-25,-9+6*turnBack,7},release);
        dir.z+=15*std::sin(.5f*tau*release);
        pole={-.92f,1,-.12f};
    }
    // Two-link solve. Project the guiding pole into the plane normal
    // to the shoulder-wrist vector to keep the elbow on its own side.
    P arm=target-shoulder;
    // Ease into full extension so that the hinge never locks or snaps.
    float len=std::max(arm.length(),16.f);
    if(len>104)len=104+10.75f*(1-std::exp((104-len)/10.75f));
    P axis=arm.normal();
    float along=(len*len+61*61-54*54)/(2*len);
    P out=(pole-axis*pole.dot(axis)).normal();
    P hinge=shoulder+axis*along+out*std::sqrt(std::max(0.f,61*61-along*along));
    target=shoulder+axis*len;
    elbow=mix3(elbow,hinge,k);
    wrist=mix3(wrist,target,k);
    fingers=mix3(fingers,target+Rotation(-r.yaw).yaw(dir.normal())*27,k);
}

// The beaded wristlet is a separate prop. Unlike the wind-up companion
// it has brown oval eyes, no white stitches and a short chain.
void Model::kittyBag(P anchor,float k,float roll,float pitch,float yaw) {
    if(k<.035f)return;
    using namespace confection;
    part(PixelArt::Stage);
    Handle handle{anchor,Rotation(roll),Rotation(pitch),Rotation(yaw)};
    auto at=[&](float x,float y,float z){return handle(P{x,y,z}*k);};
    auto bead=[&](float t){return at(std::sin(t)*16,18-18*std::cos(t),0);};
    for(int i=-6;i<6;++i) {
        float u=tau*i/16;
        thread(bead(u),bead(u+tau/16),1.1f*k,0xd9bfd4);
        oval(bead(u),P{2.1f,2.2f,2.1f}*k,i%3==0?candy:sugar);
    }
    lathe<24>({{19,0,0,0},{20,0,14,7},{24,0,21,10},{31,0,24,12},
               {40,0,25,12},{48,0,21,10},{52,0,12,7},{53,0,0,0}},
              sugar,[&](P p,float x,float z){
        return Mapped{at(p.x,p.y,p.z),0,0,.91f+.13f*z-.09f*x-.13f*smooth((p.y-37)/14)};
    });
    for(float s:{-1.f,1.f}) {
        capsule(at(16*s,26,1),at(19*s,17,1),7*k,2*k,lace);
        oval(at(12*s,37,11.4f),P{2.25f,3.06f,2.1f}*k,plum);
        for(int i=-1;i<=1;++i)
            thread(at(18*s,39+4.f*i,8.7f),at(25*s,39+7.f*i,7),1.06f*k,plum);
    }
    oval(at(0,40,12.2f),P{2.5f,1.7f,1.5f}*k,confection::gilt);
    ribbon(at(11,22,8.5f),handle.rotate({.95f,.31f,0}),handle.rotate({-.31f,.95f,0}),10*k,berry,candy);
}

void Model::windUpToy(float age) {
    using namespace confection;
    using namespace welcome;
    float t=age-lead;
    auto p=path(age);
    float k=p.size;
    // World axes keep the orbit independent of the Gardener's waist.
    // The same Z buffer draws it behind both calves at the far crossing.
    Rotation camera=turn;camera.s=-camera.s;
    auto world=[&](P v){return pivot+camera.yaw(v-P{0,208,0});};
    // A short burst at the catch and at the final click. All five points
    // are in the same depth buffer as the fingers and brass.
    for(float beat:{-3.34f,.49f}) {
        float u=(t-beat)/.77f;
        if(u<=0 || u>=1)continue;
        float glow=std::sin(std::sqrt(u)*3.14159f);
        part(PixelArt::Filigree);
        for(int i=0;i<3;++i) {
            P center={-60.f+61*i+(i-1)*17*u,145.f-20*(i%2)-43*u,145};
            auto ray=[&](int j){
                float a=tau*j/10+(i-1)*u*.86f;
                return world(center+P{std::sin(a),-std::cos(a),0}*((j%2?4.4f:9.9f)*glow));
            };
            for(int j=0;j<10;++j)facet(world(center),ray(j),ray(j+1),j%2?0xffea99:0xfff4bf);
        }
    }
    auto heart=[&](P center,float radius){
        if(radius<1.5f)return;
        part(PixelArt::Filigree);
        auto point=[&](int i){
            float a=i*tau/18,s=std::sin(a);
            return world(center+P{s*s*s,-(.8125f*std::cos(a)-.31f*std::cos(2*a)-
                                      .125f*std::cos(3*a)-.0625f*std::cos(4*a)),0}*radius);
        };
        for(int j=0;j<18;++j)thread(point(j),point(j+1),std::max(.85f,radius*.19f),j<6?lace:0xff7db8);
    };
    for(int i=0;i<6;++i) {
        float s=i%2?-1.f:1.f;
        float u=std::fmod(age*.81f+i*.49f,1.f);
        heart({s*(75+31*std::sin(i*9.2f)+39*u),206-104*u+i*3.f,-88},
              (i%3?5.7f:9.2f)*std::sin(tau*.5f*u)*weight(age));
    }
    // Tiny cloth-coloured puffs mark contact and the steps through the
    // far arc. They shrink in place and never leave the desktop window.
    for(float beat:{impact,2.16f,2.54f,2.95f,3.32f,3.73f,4.15f}) {
        float u=(t-beat)/.32f;
        if(u<0 || u>=1)continue;
        auto step=path(beat+lead);
        for(float s:{-1.f,1.f}) {
            P dust=world({step.x+s*(11+16*u),step.y+step.size*69-12*u,step.z-18});
            float rad=(beat<2?10.f:7.6f)*std::sin(3.14159f*std::sqrt(u));
            if(rad>.6f)oval(dust,P{rad,rad*.64f,rad},s>0?lace:blush);
        }
    }
    float finish=pulse(t,4.80f,5.38f);
    if(finish>0 && finish<1)for(float s:{-1.f,1.f})
        heart({53+s*25*finish,429-(s>0?63:93)*finish,140},11*std::sin(finish*tau*.5f));
    if(k<.035f)return;
    float run=running(t),step=stride(t);
    float kick=std::sin(step)*run;
    float cuddle=pulse(t,-3.56f,-3.13f)*(1-pulse(t,.85f,1.24f));
    float land=pulse(t,1.63f,1.76f)-pulse(t,1.76f,1.96f);
    float lean=run*std::sin(step-.33f);
    Handle body{world({p.x,p.y,p.z}),Rotation(p.roll),Rotation(p.pitch*.42f),Rotation(p.yaw)};
    auto turnVector=[&](P v){return camera.yaw(body.rotate(v));};
    auto at=[&](float x,float y,float z){return body.center+turnVector({x*k,y*k,z*k});};
    P right=turnVector({1,0,0}),down=turnVector({0,1,0});
    part(PixelArt::Stage);
    // The pinafore flares over the leading boot. Both the white lining
    // and the rose scallops are visible in the 68.8 s close-up.
    lathe<18>({{17,0,9,9},{26,0,17,15},{36,0,19,16},{45,0,17,15}},sugar,
             [&](P q,float x,float z){
        return Mapped{at(q.x,q.y,q.z),0,0,.94f-.1f*x+.12f*z};
    });
    auto frock=[&](float x,float z,float u,float lining,float out=0.f){
        float flute=std::cos(18*std::atan2(x,z));
        float rad=17+u*(12+lining*2+1.4f*flute)+out;
        float lift=std::abs(kick)*smooth((z+.4f)*.9f);
        return at(rad*x+1.4f*u*lean,39+u*(24+5*lining+1.35f*flute-3*lift),
                  (rad+2*lift)*z*.88f);
    };
    for(int row=1;row>=0;--row) {
        surface<36>(6,row?lace:0xe184a8,[&](int j,float x,float z){
            float u=j*.2f,fold=std::cos(18*std::atan2(x,z));
            return Mapped{frock(x,z,u,float(row)),0,0,.91f+.087f*fold*u+.16f*z-.13f*x};
        },36,true);
    }
    for(int i=0;i<18;++i){
        auto stitch=[&](float u){
            float a=(i+u)*tau/18;
            return frock(std::sin(a),std::cos(a),.89f,0,.68f);
        };
        thread(stitch(.18f),stitch(.82f),.86f*k,0x7f568a);
    }
    for(float s:{-1.f,1.f}) {
        float strideHeight=std::max(0.f,-std::cos(step)*s)*run;
        P shoe=at(10*s,73-10*strideHeight-5*land,3+kick*s*18);
        capsule(at(s*10,59,0),shoe,7*k,5*k,lace);
        oval(shoe,P{8,6.7f,9.2f}*k,sugar);
        P paw=at(s*(28-4*run),46-5*run+4*lean*s,-kick*s*18+5);
        P joint=at(14*s,27,1),edge=joint+(paw-joint)*.62f;
        capsule(joint,edge,9*k,8.1f*k,lace);
        oval(edge,P{8.7f,8.8f,8.8f}*k,candy);
        capsule(edge,paw,6*k,5*k,lace);
        oval(paw,P{7.3f,7.8f,7.1f}*k,sugar);
        thread(at(16*s,26,10),at(14*s,42,13),1.85f*k,berry);
        oval(at(14*s,43,14),P{4.7f,4.6f,4.4f}*k,sugar);
        capsule(at(12+2.4f*s,51,20),at(12,56,21),3.65f*k,1.4f*k,blue);
        capsule(at(12+2.1f*s,51,21),at(12,55,22),2.9f*k,1.25f*k,lace);
    }
    ribbon(at(0,33,17),right,down,14*k,blue,blush,true);
    ribbon(at(0,34,21),right,down,9*k,candy,blush,true);

    // A solid, bevelled brass key with two cutouts. The spindle runs
    // through the waist. Its broad face rolls into view on alternate steps.
    float keyBase=41+16*cuddle;
    capsule(at(0,43,-12),at(0,keyBase,-46),4.7f*k,3.3f*k,0x926039);
    capsule(at(0,keyBase,-36),at(0,keyBase,-46),6.7f*k,6.4f*k,0x654125);
    Winder spindle(p,t);
    float pass=pulse(t,3.96f,4.26f)-pulse(t,4.29f,4.6f);
    auto key=[&](float x,float y,float z) {
        return world(spindle.center+(spindle.span*x+spindle.axis*y+spindle.face*z)*k);
    };
    for(float s:{-1.f,1.f}) {
        auto edge=[&](int i,int layer){
            constexpr float width[]{7.7f,7.7f,8.6f,13.2f,14.4f,14.4f,13.2f,8.6f};
            constexpr float h[]{-3.7f,3.7f,4.5f,4.5f,3.4f,-3.4f,-4.5f,-4.5f};
            float a=tau*i/16;
            float x=std::cos(a),y=std::sin(a);
            return key(13*s+width[layer]*x*(1+.16f*y*y),width[layer]*y*(1+.22f*x*x),h[layer]);
        };
        constexpr unsigned metal[]{0x59351e,0xffdf8f,0xbc8247,0xffdb93,
                                    0x63442c,0xe8bd6b,0x9b6a40,0xf8d394};
        for(int i=0;i<16;++i) {
            P a=edge(i,0),b=edge(i+1,0);
            for(int j=0;j<8;++j) {
                P c=edge(i,(j+1)%8),d=edge(i+1,(j+1)%8);
                float glint=.91f+.14f*std::sin(i*tau/16+4*t);
                facet(a,b,c,metal[j],glint);facet(b,d,c,metal[j],glint);
                a=c;b=d;
            }
        }
    }
    capsule(key(-1,0,0),key(1,0,0),6*k,6*k,0xc99043);
    // Lead turns with the head, then let the body catch up. The plush
    // compresses at ground contact without moving the shoe contact plane.
    float lookAhead=(path(age+.048f).yaw-p.yaw)*.82f;
    float glance=lookAhead-14*run+5*std::sin(4*t)*run+11*pass;
    float dip=land*13+3.2f*std::sin(2*step-.6f)*run;
    Rotation turnHead(p.yaw+glance),nod(p.pitch-dip),bank(p.roll+2.1f*lean);
    auto rotateHead=[&](P v){return camera.yaw(bank.roll(turnHead.yaw(nod.pitch(v))));};
    auto head=[&](float x,float y,float z){
        P axis=at(0,16,0);
        return axis+rotateHead({x*k,(y-19+land*4)*k,z*k});
    };
    constexpr Profile rows[]{{-33,0,0,0},{-31.8f,0,22,18},{-28,0,35,28},
        {-21,0,41,32},{-14,0,45,35},{-6,0,47,37},{2,0,48,38},
        {9,0,47,37.4f},{16,0,44.3f,36},{22,0,40,33},
        {27,0,33,27},{30,0,25,21},{32.5f,0,12,11},{33,0,0,0}};
    part(PixelArt::Face);
    auto shell=[&](const Profile& row,float x,float z) {
        return head(row.rx*x,row.y,z*row.rz*(1+.26f*(1-std::abs(z))));
    };
    surface<36>(int(std::size(rows)),0xfcf9ff,[&](int j,float x,float z){
        auto row=rows[j];
        return Mapped{shell(row,x,z),0,0,.927f-.046f*x-.126f*smooth((row.y-6)/24)};
    });
    for(float s:{-1.f,1.f}) {
        lathe<16>({{-41,34,0,0},{-40,34,4.4f,4},{-35,32,8.8f,7.4f},
                   {-28,29,12.4f,11},{-19,28,13.6f,12},{-14,26,12,11}},
                  0xfaf8ff,[&](P q,float x,float){
            return Mapped{head(q.x*s,q.y,q.z*s+2),0,0,.98f-.12f*x-.14f*smooth((q.y+34)/18)};
        });
        // Use the original button centres instead of projecting the same
        // rectangular face over the curved sides of the skull.
        auto patch=[&](float x,float y,float z){
            return head(s*(25.6f+x),6.6f+y,34.4f-.46f*x-.16f*y+z);
        };
        surface<16>(7,kittyFabric,[&](int j,float x,float z){
            constexpr float r[]{0,.52f,.87f,1,1.05f,1,.9f};
            constexpr float d[]{2.6f,2.3f,1.86f,1.3f,.4f,-1,-3.5f};
            float u=x*r[j],v=z*r[j];
            return sample(patch(5.5f*u,7.5f*v,d[j]),164+50*s+(12-1.3f*s)*s*u,
                          companion+226-5*s+16*v-.6f*s*u,1.04f);
        },16,true);
        // The cheek and the back of the head share the same fabric.
        // Only the three whiskers sit above its continuous surface.
        for(int i=-1;i<=1;++i) {
            auto whisker=[&](float t) {
                float a=.942f+t*.56f;
                float y=8+i*(8.7f+3.3f*t)-t*1.7f;
                int j=4;
                while(rows[j+1].y<y)++j;
                float u=(y-rows[j].y)/(rows[j+1].y-rows[j].y);
                float r=blend(rows[j].rx,rows[j+1].rx,u)+.5f;
                float z=blend(rows[j].rz,rows[j+1].rz,u)+.5f;
                float h=std::cos(a);
                return head(s*r*std::sin(a),y,z*h*(1+.26f*(1-h)));
            };
            for(int j=0;j<4;++j)
                thread(whisker(j*.25f),whisker((j+1)*.25f),1.08f*k,0x292132);
        }
    }
    surface<14>(7,0xe2b544,[&](int j,float x,float z){
        float y=(j-3)/3.f,q=std::sqrt(std::max(0.f,1-y*y));
        return Mapped{head(5.85f*x*q,15+3.8f*y,36.1f+3.6f*z*q),0,0,1.09f-.24f*y-.11f*x};
    });
    oval(head(-1.4f,13.35f,39.4f),P{1.95f,.77f,.8f}*k,0xffefaa);
    // The satin bow has a visible repair stitch on the left loop.
    auto knot=[&](float x,float y,float z){
        return head(22+x*.94f-y*.32f,-27+x*.32f+y*.94f,24+z-.24f*x);
    };
    for(float s:{-1.f,1.f}){
        surface<14>(8,0xea88ae,[&](int j,float x,float z){
            constexpr float width[]{0,5,11,16,20,22,23,24};
            constexpr float height[]{4,6,9.5f,12,12.5f,11,8,0};
            float h=height[j];
            return Mapped{knot(s*width[j],x*h,z*h*.61f),0,0,
                .95f+.18f*z-.12f*x-.13f*std::cos(5*x)*smooth((5.f-j)/5)};
        },14,true);
    }
    capsule(knot(0,-4,2),knot(0,4,2),6*k,6*k,0xed92b5);
    for(int i=0;i<8;++i){
        auto mend=[&](int j){return knot(-22+2.f*j,j%2?-1.3f:1.3f,8-.14f*std::abs(3-j));};
        thread(mend(i),mend(i+1),.73f*k,0xac427a);
    }
}
