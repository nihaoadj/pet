// Coordinates are in the 400 x 512 cutout at (380,80) of frame 801.
// Each bone is posed in 3D. Only the cloth and forearm patches sample
// the original camera; the head, straps, fingers and shark turn in depth.
struct Model::Leo {
    Model& m;
    static constexpr unsigned seam=0x483020,bronze=0xb78a55;
    static constexpr P waist{220,243,0};
    Gait step{};
    float walk=0,air=0,load=0,lean=0,nod=0,breath=0,drift=0,flex=0,hang=0;
    float time=0,glance=0;
    Rotation swivel,tip,tilt,neck,look,chin;
    P root{},throat{};
    Leo(Model& model,const Frame& f):m(model) {
        const float age=float(f.pose.age);
        const bool still=f.scene==Scene::Still;
        time=still?0:float(std::fmod(f.pose.time,3600.0));
        if(f.scene==Scene::Walk) {
            step=gait::pose(false,age,f.strideScale);
            walk=step.weight;
        }
        if(f.scene==Scene::Nod)nod=smooth(age/.38f)*smooth((1.85f-age)/.72f);
        if(f.scene==Scene::Carry)air=smooth(age/.17f);
        if(f.scene==Scene::Toss || f.scene==Scene::Slide)air=1;
        if(f.scene==Scene::Land)load=std::sin(3.14159f*std::min(age/.38f,1.f));
        lean=float(f.pose.lean)*air;
        // The idle fragments at 25.3-25.9 and 26.6-27.1 s overlap in
        // phase. The empty hand turns inward noticeably later than the
        // shoulder. The shoe soles stay put even at peak inhalation.
        float phase=tau*time/1.78f+.14f*std::sin(.92f*time);
        float idle=still?0:1-.8f*walk;
        breath=idle*std::sin(phase);
        hang=idle*std::sin(phase-.64f);
        drift=idle*std::sin(phase*.5f-.6f);
        flex=idle*smooth((std::sin(phase-1.2f)-.03f)*1.13f);
        glance=idle*std::sin(phase*.25f)*smooth(.1f-std::cos(phase*.5f));
        float roll=walk*step.bank*.56f+1.04f*breath+.55f*drift;
        m.turn=Rotation(walk*step.angle*f.pose.facing);
        root={.8f*drift+walk*step.bank,walk*(step.drop+2)+load*13-air*4,0};
        swivel=Rotation(walk*step.turn*1.35f+.75f*hang);
        tip=Rotation(3*walk+4*nod+5*load);
        tilt=Rotation(roll-lean*6);
        throat=chest({216,87,13});
        neck=Rotation(16+2.8f*hang+2*drift-9*nod-11*walk);
        // Lead the shoulders with the mask, then let them catch up
        // before changing to the side view for the kneel.
        float gaze=8+3.2f*breath+9*glance+nod*9-4*walk;
        if(m.meeting && !m.meeting->release){
            float t=m.meeting->turn;
            gaze-=64*t*(1-std::abs(t));
        }
        look=Rotation(gaze);
        chin=Rotation(-3+1.7f*breath+nod*(14-2*std::cos(6*age))+load*7);
        if(m.meeting)m.turn=Rotation(-74*m.meeting->turn);
        if(m.familyPose)familyStance();
    }
    static P world(P p){return p-P{122,21,0};}
    static Mapped cloth(P p,float u,float v,float l=1){
        return {world(p),u+texX-60,v+texY-64,l};
    }
    // The standing and bent poses use different islands of the atlas.
    // During a turn, draw the same moving surface with both sets of UVs.
    // Interpolating the UVs themselves would sample unrelated clothing.
    float bendWeight() const {
        return !m.familyPose?0.f:m.meeting?m.meeting->pose:1.f;
    }
    template<class Draw> void fabric(Draw draw) const {
        float w=bendWeight();
        if(w<1)draw(false,leoFabric);
        if(w>0)draw(true,w<1?leoFold:leoFabric);
    }
    P chest(P p) const {
        float amount=std::clamp((243-p.y)/142,0.f,1.f);
        p.y-=amount*(2.4f*breath+1.4f*drift);
        p.z+=amount*breath*(p.z>0?2.f:.5f);
        return root+waist+tilt.roll(tip.pitch(swivel.yaw(p-waist)));
    }
    P head(P p) const {
        // The face pivots from the base of the wrapped neck.
        return throat+neck.roll(look.yaw(chin.pitch(p-P{0,43,0})));
    }
    void line(P a,P b,float r,unsigned c){m.thread(world(a),world(b),r,c);}
    void ball(P center,P radius,unsigned color){m.oval(world(center),radius,color);}
    void tri(P a,P b,P c,unsigned color,float light=1){
        auto v=[&](P p){return m.project({world(p),0,0,light});};
        m.triangle(v(a),v(b),v(c),color,true);
    }
    void quad(P a,P b,P c,P d,unsigned color,float l=1){
        tri(a,b,c,color,l);tri(c,d,a,color,l);
    }
    // Disc in an arbitrary plane. Rings are bevelled independently of
    // the surface below, so their rim stays visible at glancing angles.
    void disc(P c,P u,P v,float r,unsigned color,float height=1,float depth=0) {
        P n=u.cross(v).normal();
        P top=c+n*height;
        P last=c+u*r;
        for(int i=1;i<=16;++i) {
            float a=i*(tau/16);
            P next=c+(u*std::cos(a)+v*std::sin(a))*r;
            tri(top,last,next,color,.92f-.16f*std::sin(a)-.08f*std::cos(a));
            if(depth>0)quad(last,next,next-n*depth,last-n*depth,color,.58f);
            last=next;
        }
    }
    void fastener(P c,float r,float yaw) {
        P h=swivel.yaw(Rotation(yaw).yaw({1,0,0})),v=tilt.roll({0,1,0}),n=h.cross(v).normal();
        disc(c,h,v,r+.9f,0x392724);
        disc(c+n*1.1f,h,v,r,0xc4ad89);
        disc(c+n*2.2f,h,v,r*.74f,0x837058);
        for(float x:{-1.f,1.f})for(float y:{-1.f,1.f})
            disc(c+n*3.4f+(h*x+v*y)*(r*.27f),h,v,.84f,0x302922,.3f);
    }

    void mask(){
        m.part(PixelArt::Face);
        // Three projecting tufts and the pink strip above the top wrap.
        m.lathe<24>({{-33,0,3,5},{-30,0,17,21},{-23,0,25,28},{-9,0,29,32},
                     {9,0,30,34},{25,0,27,31},{37,0,23,24},{45,0,14,17}},0xa47e76,
                     [&](P p,float,float){return Mapped{world(head(p))};});
        for(int j=-1;j<=1;++j){
            float x=j*12.f;
            m.surface<12>(4,0x38333e,[&](int i,float a,float b) {
                float t=i/3.f;
                P p{x-4*t+(1-t)*9*a,-26-t*(j?14:18.f),2+t*14+(1-t)*16*b};
                return Mapped{world(head(p)),0,0,.79f+.28f*b-.3f*a+.1f*t};
            });
        }
        // Overlapping strips of linen with different winding angles.
        for(int i=0;i<7;++i){
            float y=-7.f+i*8.f;
            float slant=(i==2||i==4?8.f:-10.f);
            m.surface<32>(6,i%2?0xe9dcc0:0xf1e6cf,[&](int k,float x,float z){
                constexpr float q[]{-9,-8,-5,1,5,6};
                constexpr float light[]{.59f,.80f,1.03f,.99f,.9f,.62f};
                float py=y+q[k]+slant*x+3*z+2*x*z;
                float r=30.4f-.14f*std::max(0.f,py-13)-.2f*std::max(0.f,-py-7)+i*.38f;
                float bulge=k==0 || k==5?-1.4f:k==2?.85f:0;
                P p{x*(r+bulge),py,z*(r+3+bulge)+smooth((py-12)/15)*4};
                return Mapped{world(head(p)),0,0,light[k]*(.88f+.15f*z+.046f*std::sin(py*1.4f+x*9))};
            });
        }
        // Two buckled leather straps around the back of the skull.
        for(int j=0;j<2;++j){
            m.surface<32>(5,0x88492b,[&](int i,float x,float z){
                constexpr float w[]{-4.7f,-4,-3,3,4.5f},relief[]{0,1,2,2,-.7f};
                float y=(j?14.f:-15.f)+w[i]+z*(j?-2.f:5.f);
                float r=(j?32.1f:29.8f)+relief[i];
                return Mapped{world(head({x*r,y,(r+3)*z})),0,0,i==2?1.3f:i==4?.5f:.93f};
            });
        }
        // The metal face plate has a broken W-shaped lip over the gauze.
        auto plate=[&](float a,float t,float depth){
            float x=std::sin(a),z=std::cos(a);
            float bottom=10+7*smooth((z-.20f)/.36f)+6*smooth((.37f-std::abs(x-.40f))/.31f)
                +5*smooth((.32f-std::abs(x+.48f))/.28f);
            float y=blend(-22-5*z,bottom,t);
            float r=29+2.4f*std::sin(t*3.1f)+depth;
            return head({r*x,y,7+(r+3)*z});
        };
        for(int i=0;i<26;++i) {
            float a=(i-13)*.098f,b=a+.098f;
            for(int j=0;j<8;++j){
                float u=j/8.f,v=u+.125f;
                float l=.49f+.58f*std::cos(1.4f*a)+.21f*std::cos(2.8f*u-1)
                    -.16f*std::sin(a*3);
                quad(plate(a,u,0),plate(b,u,0),plate(b,v,0),plate(a,v,0),0x35343d,l);
            }
            for(float t:{0.f,1.f}){
                quad(plate(a,t,.4f),plate(b,t,.4f),plate(b,t,-4),plate(a,t,-4),0x181720);
                line(plate(a,t,.1f),plate(b,t,.1f),.82f,0x211f26);
            }
        }
        for(float sign:{-1.f,1.f}) {
            for(float t:{.17f,.82f}){
                P pin=plate(sign*1.24f,t,.2f);
                ball(pin,{3.7f,3.8f,3.7f},0xb18b55);
                ball(plate(sign*1.24f,t,2.4f),{2,2,2},0x332528);
            }
            for(float a:{.23f,.84f})ball(plate(sign*a,.916f,.4f),{1.35f,1.35f,1.35f},0x13161d);
            Rotation eye(sign*30);
            auto axis=[&](P p){return head(eye.yaw(p))-head({});};
            P u=axis({1,0,0}),v=axis({0,1,0}),n=axis({0,0,1});
            P c=plate(sign*.51f,.416f,.52f);
            disc(c,u,v,11.4f,0x14141b,1,3);
            disc(c+n*1.1f,u,v,10.2f,0x938562,1,1.3f);
            disc(c+n*2.2f,u,v,9.1f,0x3a3027,1,1.3f);
            disc(c+n*3.2f,u,v,8.1f,0x141618,1,1.3f);
            for(int j=-2;j<=2;++j) {
                float y=j*2.78f,dx=std::sqrt(61-y*y);
                P a=c+n*4.36f+v*y;
                line(a-u*dx,a+u*dx,.73f,j==2?0x736649:0x817657);
            }
        }
    }

    // Shirt rows are shared with the suspender path. Fit straps to the
    // actual chest section instead of a straight line through the pecs.
    struct Section {float y,x,w,d,z,bank;};
    static constexpr Section shirt[]={
        {76,216,33,31,1,-.108f},{84,216,57,43,0,-.118f},
        {94,215,81,53,0,-.118f},{107,215,98,61,0,-.118f},
        {124,215,102,67,1,-.115f},{146,216,98,71,3,-.107f},
        {164,217,89,69,3,-.097f},{180,218,83,65,1,-.086f},
        {198,218,78,62,0,-.063f},{219,219,73,60,0,-.025f},
        {235,220,68,57,0,0},{242,220,66,55,0,.018f},{247,220,60,51,0,.02f}
    };
    static P shirtPoint(Section r,float x,float z) {
        return {r.x+x*r.w,r.y+r.bank*x*r.w,r.z+r.d*z};
    }
    void upper(){
        m.part(PixelArt::Shirt);
        // Reverse half uses unadorned cloth, split at the side seam.
        constexpr int n=int(std::size(shirt));
        // Both halves meet at the same UV and underneath the same
        // arm shadow when the torso is seen in profile.
        auto flank=[&](P p,float x,float z){
            float fold=.016f*std::sin(.51f*p.y+5*z);
            float shadow=smooth((p.y-120)/48)*smooth((236-p.y)/54);
            float shade=.90f+.12f*z+fold-.28f*shadow*x;
            return cloth(chest(p),237+14*z,116+(p.y-84)*.70f,shade);
        };
        fabric([&](bool side,unsigned material){
            m.surface<40>(n,material,[&](int i,float x,float z){
                P p=shirtPoint(shirt[i],x,z);
                if(side && x>.38f)return flank(p,x,z);
                float u=std::clamp(p.x,138.f,302.f),v=std::max(p.y,91.f);
                if(v<121 && std::abs(u-217)<38)v=std::max(92.f,v);
                if(p.x<175 && p.y<117)v=std::max(v,108.f);
                if(p.y>216)u=std::clamp(u,160.f,280.f);
                return cloth(chest(p),u,v,.93f+.045f*z);
            },10);
            m.surface<40>(n,material,[&](int i,float x,float z){
                P p=shirtPoint(shirt[i],-x,-z);
                if(side && -x>.38f)return flank(p,-x,-z);
                return cloth(chest(p),240-10*x,125+(p.y-80)*.46f,.8f+.14f*z);
            },10);
        });
        // Folded collar and the opening at the top of the placket.
        m.lathe<28>({{74,216,36,39,9},{77,216,38,41,9},{86,216,39,42,10},{112,214,42,48,9}},
              0xb8904c,[&](P p,float x,float z){
            p.y+=12*z-6*x+23*smooth((z-.83f)/.17f);
            return Mapped{world(chest(p)),0,0,.9f+.13f*z};
        });
        m.lathe<24>({{53,218,25,26,14},{71,217,30,32,13},{84,216,33,34,13},{102,215,31,37,8}},
              0xb5a484,[&](P p,float x,float z){
            p.y+=z*6-5*x;
            return Mapped{world(chest(p)),0,0,.83f+.14f*z};
        });
        for(float s:{-1.f,1.f}){
            P edge=chest({216+s*32,83-5*s,35}),tipA=chest({215+s*15,109-5*s,60});
            P tipB=chest({213+s*3,144-2*s,76});
            tri(edge,tipA,tipB,0xb98f4a);
            line(edge,tipA,1.7f,0xe4bb72);line(tipA,tipB,1.3f,0xe4bb72);
        }
        for(P p:{P{213,155,73},P{218,182,66},P{220,212,61}})
            fastener(chest(p),4.1f,0);
        m.part(PixelArt::Belt);
        for(int k=0;k<2;++k) {
            float s=k?1.f:-1.f;
            // Projected positions of the leather down the front and the back.
            static constexpr float track[2][n]={
                {193,178,169,161,157,157,161,167,174,179,182,184,185},
                {242,256,263,267,269,270,269,268,265,261,256,254,253}
            };
            auto belt=[&](int i,float off,float out,bool back) {
                auto r=shirt[i];
                float x=back?s*(i<6?51.f:51-(i-5)*1.9f):track[k][i]-r.x;
                x=std::clamp(x+off,-r.w+.3f,r.w-.3f);
                float a=x/r.w,b=std::sqrt(1-a*a)*(back?-1.f:1.f);
                return chest(shirtPoint(r,a,b)+P{out*a,0,out*b});
            };
            for(bool back:{false,true}){
                constexpr float edge[]{-8.9f,-7.f,-5.6f,-3.6f,5.6f,7,8.9f};
                constexpr unsigned colors[]{0x54301c,0xce9657,0x98602d,0x985923,0x73401c,0x4b2715};
                for(int i=2;i<12;++i)for(int j=0;j<6;++j){
                    auto at=[&](int row,int col){
                        return belt(row,edge[col],col==0||col==6?.7f:2.6f,back);
                    };
                    float l=(back?.69f:1.f)*(.95f+.16f*std::sin(.8f*i)+.16f*std::sin(.4f*i+j));
                    quad(at(i,j),at(i,j+1),at(i+1,j+1),at(i+1,j),colors[j],l);
                }
            }
            for(int j=0;j<9;++j) {
                auto at=[&](int i,float dx){
                    float u=i/9.f;
                    P a=belt(2,dx,2.6f,false),b=belt(2,dx,2.6f,true);
                    return a+(b-a)*u+P{0,-13*std::sin(3.1415926f*u),0};
                };
                quad(at(j,-8),at(j,8),at(j+1,8),at(j+1,-8),0x81481e,.82f+.18f*std::cos(j*.33f));
                for(float x:{-8.f,8.f})line(at(j,x),at(j+1,x),1,seam);
            }
            for(int i:{5,11}){
                P a=belt(i,-10,3.3f,false),b=belt(i,10,3.3f,false);
                P v{0,5,0};
                quad(a-v,b-v,b+v,a+v,0x302321);
                if(i==5){
                    quad(a-v*.8f,b-v*.8f,b+v*.7f,a+v*.7f,0x7c8283);
                    line(a-v*.65f,b-v*.65f,.8f,0xf8e7c8);
                    line(a+v*.36f,b+v*.36f,1.3f,0x373944);
                }
            }
            P stud=chest({219+s*34,255+s*1.4f,48});
            P buckle=belt(11,0,3,false);
            line(buckle,stud,4.4f,seam);
            ball(buckle,{4.6f,4.6f,4.6f},bronze);
            fastener(stud,5.3f,s*23);
        }
    }

    // Standing sleeve and forearm landmarks are also the first and
    // last rings of the invitation, including the ragged rolled hem.
    static constexpr float sleeveY[]{-31,-29,-22,-10,6,17,25,38,54,61,63,68,71,75,79,82};
    static constexpr float sleeveR[]{4,17,27,34,35,34,31,35,37,38,37,38,37,39,40,35};
    static P relaxedSleeve(P a,P b,int j,float x,float z,float sign,bool held){
        float y=sleeveY[j],r=sleeveR[j],q=smooth((y+20)/98);
        float flap=smooth((y-70)/10)*std::sin(17*x+z*7)*5;
        float t=std::max(0.f,y/(held?69.f:70.f));
        return a+(b-a)*t+P{sign*(q*16-6-t*(held?13.f:17.f))+x*r,
            y+flap-sign*x*(y>44?12.f:-2.f)-t*(held?69.f:70.f),z*(r+5)-t*(held?3.f:4.f)};
    }
    static Mapped sleeveCloth(P p,int j,float x,bool held){
        float y=sleeveY[j],r=sleeveR[j],q=smooth((y+20)/98);
        float u=310+q*16+x*r*.72f,v=std::clamp(121+y-x*(y>38?10.f:2.f),101.f,190.f);
        if(y<0)v=std::max(v,105+8*x);
        if(y>59)v=180+(y-59)*.57f-11*x;
        float l=(j==10||j==12?.77f:j==14?1.1f:.98f)*(held?.87f:1.f);
        return cloth(p,u,v,l);
    }
    static Mapped armSkin(P p,float t,float r,float x,float z,bool held){
        float u=held?108-10*t:334+13*t;
        float v=held?218+t*70:193+t*80;
        float back=smooth(-z);
        u=blend(u,held?98.f:345.f,back);
        v=blend(v,held?267.f:249.f,back);
        r=blend(r,10.f,back);
        if(held && t<.06f)v=224;
        if(held)v=std::max(214.f,v);
        float shade=.78f+.21f*z+.07f*std::sin(3.14159f*t);
        if(held)u=std::clamp(u+r*.75f*x,89.f,124.f);
        else u=std::clamp(u+r*.75f*x,314.f,359.f);
        return cloth(p,u,v-(held?-x:x)*7,shade);
    }

    // The relaxed knuckles are also the starting points of the invitation.
    // Mirror the whole local frame when the toy hand faces the viewer.
    struct RestHand {
        P wrist;
        bool holding,mirror;
        float curl,sign;
        Rotation yaw,roll,pitch;
        RestHand(const Leo& l,P p,bool hold,bool reverse=false):
            wrist(p),holding(hold),mirror(reverse),
            curl(hold?1.f:.21f+.31f*l.flex+.2f*l.nod),sign(hold?-1.f:1.f),
            yaw(hold?12.f:6-10*l.flex),roll(sign*(hold?-6.f:3+6*l.flex)),pitch(hold?-8.f:2.f+6*l.hang){
            if(l.m.meeting)curl=blend(curl,.35f,smooth(std::abs(l.m.meeting->turn)));
        }
        P at(float x,float y,float z)const{
            P offset=roll.roll(yaw.yaw(pitch.pitch({sign*x,y,z})));
            if(mirror)offset.x=-offset.x;
            return wrist+offset;
        }
        std::array<P,3> joints(int j)const{
            if(j==4)return {at(-5,17,21),at(-15-4*curl,29,36),at(-27+8*curl,42+4*curl,36-17*curl)};
            float z=26-15.f*j,reach=1-std::abs(1-j)*.083f;
            float fold=curl+(holding?0:.055f*j);
            return {at(2+j*1.8f,37,z),at(1+j*1.9f-fold*10,38+(20-6*fold)*reach,z+1),
                    at(-3+j*1.6f-fold*18,38+(43-30*fold)*reach,z+4)};
        }
    };

#include "family_leo.inl"
    void trousers() {
        m.part(PixelArt::Jeans);
        float weight=bendWeight();
        fabric([&](bool side,unsigned material){
            m.lathe<36>({{240,220,64,54},{245,220,65,55},{258,220,65,55},
                           {278,220,65,54},{298,220,66,51},{314,220,65,43},{325,220,50,33},{326,220,6,5}},
                        material,[&](P p,float x,float z){
                p.y+=x*1.2f;
                if(side){
                    // Keep the side of the seat continuous with the lifted thigh.
                    float u=std::clamp(82-30*z,52.f,112.f);
                    float v=std::clamp((p.y-241)*.68f,8.f,56.f);
                    return profile(p+root,128+u,v,(p.y<=245?.74f:1.f)*(.92f+.1f*x));
                }
                float u=std::clamp(p.x,158.f,281.f);
                float back=smooth(-z*2);
                u=blend(u,194+12*x,back);
                return cloth(p+root,u,std::min(318.f,p.y),.94f-.22f*back);
            });
        });
        for(int i=0;i<2;++i){
            float s=i?1.f:-1.f;
            const auto& foot=step.foot[i];
            bool mirror=m.meeting && m.meeting->mirror;
            bool torn=bool(i)!=mirror;
            P hip=waist+P{34*s,51,0}+root;
            // Retain the game's uneven stance. Short trousers, slim shins
            // and work shoes use one knee and a single ankle pivot.
            P ankle{220+s*(48-9*walk)+10*(1-walk),
                481+(foot.jointY-459)*walk-7*air,
                (1-walk)*s*13+foot.jointZ*walk+lean*24-air*16};
            // Compensate the longer sole about its actual toe and heel.
            float angle=foot.pitch*walk*radians;
            float pin=(foot.pinZ-(-8.f))/42.f;
            float dz=blend(-14,30,pin);
            ankle.y+=dz*std::sin(angle);
            ankle.z+=dz*(1-std::cos(angle));
            P knee{hip.x+s*10,hip.y+93+walk*(foot.kneeY-341)*.83f-air*4-load*7,
                5+(1-walk)*s*10+walk*(foot.kneeZ-4)*.88f+21*load+21*air};
            float bootPitch=foot.pitch*walk-10*air;
            if(m.familyPose)kneelingLeg(i,knee,ankle,bootPitch);
            auto leg=[&](float y){
                float t=(y-294)/93;
                return t<=1?hip+(knee-hip)*t:knee+(ankle-knee)*((y-387)/94);
            };
            constexpr float rows[]{276,289,307,323,345,361,376,389,401,410,421,428,430,433};
            constexpr float radii[]{26,29,32,32,30,28,26,25,26,25,22,17,16,10};
            auto trouser=[&](int j,float x,float z,bool side){
                float y=rows[j];
                float bend=y<382?(knee.z-hip.z)/93:(ankle.z-knee.z)/94;
                float depth=(radii[j]+(j<4?12.f:4.f))*z;
                float pleat=(j<8?0.f:2.6f*std::sin(j*3.6f+x*4)*z);
                P p=leg(y)+P{radii[j]*x,pleat-depth*bend*.6f,depth-(j<4?(3-j)*4.f:0)};
                float fold=0;
                if(m.familyPose){
                    P a=(knee-hip).normal(),b=(ankle-knee).normal();
                    P tangent=(a+(b-a)*smooth((y-352)/57)).normal();
                    P face=P{0,-tangent.z,tangent.y}.normal();
                    fold=std::sin(5*x+3*z+j*2.7f)*smooth((y-376)/32);
                    float rim=j==10?1.3f:j==11?-1.f:j==12?1.4f:0.f;
                    P bent=leg(y)+P{(radii[j]+rim)*x,0,0}+face*(depth+z*(rim+fold))+
                      tangent*(pleat+fold*1.3f);
                    p=p+(bent-p)*weight;
                }
                if(side){
                    // Profile UVs follow the rolled hem around the knee.
                    // A front-facing torn patch would stretch over the calf.
                    if(i){
                        constexpr float highX[]{97,85,64,45,28,16,6,4,9,12,13,15,16,17};
                        constexpr float highY[]{13,14,15,16,18,24,36,54,72,85,93,96,98,99};
                        constexpr float lowX[]{99,90,77,65,54,52,51,48,47,45,43,41,39,37};
                        constexpr float lowY[]{55,63,70,71,72,72,75,79,85,90,95,96,98,99};
                        float q=.5f+.47f*z;
                        float u=blend(lowX[j],highX[j],q),v=blend(lowY[j],highY[j],q);
                        float light=j==11?.71f:j==12?1.14f:1.f+.06f*fold;
                        return profile(p,128+u,v,light);
                    }
                    float u=std::clamp(62+(y-388)*.58f,39.f,97.f);
                    float v=std::clamp(91+z*12,81.f,103.f);
                    return profile(p,128+u,v,(j==10?.72f:j==12?1.1f:1.f)*(.9f+.09f*fold));
                }
                // Follow the torn patch on his left thigh and the turned hems.
                float u=torn?255+std::clamp((y-320)*.29f,0.f,19.f):181;
                float v=y-(torn?0:7.f);
                float span=(y<329?26.f:17.f);
                if(y<=323){u=220+(torn?1:-1)*(34+(y-294)*.10f);v=y;}
                if(!torn && y>384){u=182;span=13;v=371+std::abs(411-y)*.46f;}
                if(torn && y>389){u=270;span=14;v=std::min(v,422.f);}
                // Both sides of each seam sample the same trouser leg.
                // The gap between the legs in the film is background.
                float back=smooth(-z*2);
                if(torn){
                    u=blend(u,265,back);
                    v=blend(v,287+(y-320)*.26f,back);
                    span=blend(span,12,back);
                }
                if(torn && y>=345)span=std::min(span,15.f);
                float l=(j==11?.77f:j==12?1.13f:j<4?1.05f:.97f)*(.83f+.17f*z);
                return cloth(p,std::clamp(u+span*(mirror?-x:x),157.f,293.f),v,l);
            };
            fabric([&](bool side,unsigned material){
                m.surface<24>(int(std::size(rows)),material,[&](int j,float x,float z){
                    return trouser(j,x,z,side);
                });
            });
            if(torn && weight<1){
                // Fold the standing flap against the knee before the
                // inside of the tear comes into view.
                P hole=leg(358)+P{6*s,0,32};
                P a=hole+P{-10*s,10,0},b=hole+P{12*s,8,-5};
                P flap=leg(391)+P{24*s,0,23};
                P anchor=leg(387)+P{5*s,0,31};
                float fold=smooth(weight/.72f);
                flap=flap+(a-flap)*fold;
                b=b+(a-b)*fold;
                tri(a,b,flap,0xb08958);
                tri(a,flap,anchor,0x825d3c);
                line(b,flap,.95f*(1-fold),0xe0ba79);
            }
            if(m.familyPose){
                auto seamAt=[&](int row,float a,float extra=1.f){
                    P radial{std::cos(a),0,std::sin(a)};
                    return trouser(row,radial.x,radial.z,true).p+P{122,21,0}+radial*extra;
                };
                for(int j=0;j<14;++j){
                    float t=(j-7)*.19f;
                    line(seamAt(11,t),seamAt(11,t+.19f),.85f*weight,0x4a2d1d);
                    line(seamAt(10,t),seamAt(10,t+.19f),.56f*weight,0xaa8058);
                }
                if(i){
                    for(int j=1;j<10;++j){
                        auto legSeam=[&](int row){
                            return seamAt(row,.12f+.27f*std::sin((row-2)*.34f));
                        };
                        line(legSeam(j),legSeam(j+1),.61f*weight,j==5?0x75533e:0x9b7557);
                    }
                    // A small lip curls up from the tear on top of the knee.
                    P a=seamAt(4,1.08f),b=seamAt(5,.89f),c=seamAt(6,1.14f);
                    P rim=seamAt(5,1.31f)+P{2,-3,3};
                    P flap=rim+P{0,-2,6};
                    float open=smooth((weight-.18f)/.72f);
                    a=b+(a-b)*open;c=b+(c-b)*open;
                    rim=b+(rim-b)*open;flap=b+(flap-b)*open;
                    tri(a,b,c,0x482c28);tri(c,rim,a,0x39232a);
                    tri(a,flap,rim,0xa77a55);tri(flap,c,rim,0x956b4d);
                    line(a,flap,.9f*open,0xc49c71);line(flap,c,.82f*open,0xca9f6f);
                }
            }
            m.part(PixelArt::Skin);
            if(m.familyPose){
                P start=leg(420),axis=(ankle-start).normal();
                P outside=P{1,0,0},front=outside.cross(axis).normal();
                outside=axis.cross(front);
                m.surface<18>(6,0xb78d7e,[&](int j,float x,float z){
                    float t=j*.2f,r=12-t*1.62f;
                    P p=start+(ankle-start)*t+(outside*x+front*z)*r;
                    return Mapped{world(p),0,0,(j<2?.66f:j==5?.63f:.91f)+.1f*x};
                });
            }else m.capsule(world(leg(420)),world(ankle),12,10,0xa48276);
            m.part(PixelArt::Boot);
            float toeAngle=(1-walk)*s*29+walk*s*7;
            if(m.familyPose)toeAngle=blend(toeAngle,i?6.f:-4.f,m.meeting?m.meeting->pose:1.f);
            Rotation toe(toeAngle),pitch(bootPitch);
            auto boot=[&](P p){return ankle+toe.yaw(pitch.pitch(p));};
            // Heel to toe, with a layered sole, cap seam and crossed laces.
            m.lathe<18>({{-16,0,12,13,1},{-10,0,15,16,1},{-3,0,16,18,2},
                         {5,0,17,29,13},{9,0,18,39,20},{15,0,19,41,21},{19,0,18,40,21}},
                         0xa87740,[&](P p,float x,float z){
                float shade=p.y<-10?.27f:p.y<0?.80f:1.f;
                return Mapped{world(boot(p)),0,0,shade*(.84f+.17f*z-.16f*x)};
            });
            m.lathe<18>({{16,0,19,42,21},{19,0,20,43,21},{24,0,19,43,21},{25,0,1,2,20}},
                         0x4a362a,[&](P p,float,float){
                return Mapped{world(boot(p)),0,0,p.y==19?1.32f:.79f};
            });
            for(int j=0;j<3;++j)for(float k:{-1.f,1.f}) {
                P a=boot({k*8,-6+j*4.f,20+j*10.f}),b=boot({-k*8,-3+j*4.f,30+j*10.f});
                line(a,b,1.5f,0x432d20);
                ball(a,{1.9f,1.9f,1.9f},0xc69653);
            }
            for(int j=-5;j<5;++j){
                auto edge=[&](int i,float y){
                    float a=i*.28f;
                    return boot({20*std::sin(a),y,21+43*std::cos(a)});
                };
                line(edge(j,17),edge(j+1,17),1.05f,0xd0af7d);
                line(edge(j,22),edge(j,25),1.15f,0x231f22);
            }
            for(float k:{-1.f,1.f})
                line(boot({k*14,1,15}),boot({k*17,13,31}),1.3f,0x614527);
            if(m.familyPose){
                // Heel counter, welt and tread also show on the rolled rear shoe.
                for(int k=0;k<20;k++){
                    auto welt=[&](int j,float y){
                        float t=tau*j/20.f;
                        return boot({20*std::sin(t),y,21+43*std::cos(t)});
                    };
                    line(welt(k,16),welt(k+1,16),.84f*weight,0xdebc82);
                    if(k>5 && k<15)line(welt(k,22),welt(k,22+3*weight),1.03f*weight,0x291c15);
                }
                line(boot({15,-6,-8}),boot({18,11,-3}),.9f*weight,0x6e492f);
                line(boot({18,11,-3}),boot({19,6,10}),.9f*weight,0xdeb572);
            }
            m.part(PixelArt::Jeans);
        }
    }

    // Fingers bend from the knuckles rather than scaling with the palm.
    // The thumb opposes the curled fingers around the narrow tail grip.
    void hand(P wrist,bool holding){
        RestHand palm(*this,wrist,holding);
        float sign=palm.sign;
        auto at=[&](float x,float y,float z){return palm.at(x,y,z);};
        m.surface<16>(6,0xac8c80,[&](int i,float x,float z){
            constexpr float y[]{-6,3,16,32,45,49};
            constexpr float w[]{12,14,16,16,12,3},d[]{14,19,29,32,30,18};
            P p=at((i-2)*-.7f+sign*x*w[i],y[i],z*d[i]+i);
            return Mapped{world(p),0,0,.8f+.21f*z+.07f*sign*x};
        });
        auto digit=[&](P a,P b,P c,float r,unsigned color){
            ball(a,{r,r,r},color);
            m.capsule(world(a),world(b),r,r*.93f,color);
            ball(b,{r*.94f,r*.94f,r*.94f},color);
            m.capsule(world(b),world(c),r*.92f,r*.79f,color);
            ball(c,{r*.79f,r*.79f,r*.79f},color);
        };
        for(int j=0;j<5;++j){
            auto p=palm.joints(j);
            digit(p[0],p[1],p[2],j==4?9.8f:7.4f,j==4?0xb4968a:j==0?0xb9988a:0xa9887c);
        }
        // Fine branching scar at the root of the thumb.
        line(at(7,4,16),at(6,9,22),1.1f,0x87564e);
        line(at(6,9,22),at(10,14,24),.85f,0x82584c);
        line(at(6,9,22),at(0,12,27),.7f,0x744440);
    }
    void arms(){
        for(int i=0;i<2;++i) {
            bool hold=i==0;
            float s=i?1.f:-1.f;
            P shoulder=hold?P{119,147,-3}:P{313,122,-3};
            P elbow=hold?P{106,216,0}:P{330,192,1};
            P wrist=hold?P{99,292,28}:P{345,275,35};
            // Use the opposite foot. Heavy forearms and the weighted toy
            // trail the shoulder; the elbow stays clear of the ribcage.
            float swing=-s*walk*step.swing;
            float sweep=hold?hang*1.7f:hang*2-flex*6;
            P a=chest(shoulder);
            P b=chest(elbow)+P{s*(walk*6+air*11+breath),swing*2,-swing*22+air*5};
            P c=wrist+root+P{s*(sweep+air*21+walk*9)-lean*18,hang*1.5f-4*air-5*std::abs(swing),
                             -swing*53+breath*2+5*flex};
            // Shorten the backswing at the ribs. On a left turn the
            // extra reach of the snout is foreshortened by the wrist.
            if(hold)c.z-=walk*51-11*swing;
            auto axis=[&](P p,float y){
                float t=std::max(0.f,(y-shoulder.y)/(elbow.y-shoulder.y));
                P offset=p-(shoulder+(elbow-shoulder)*t);
                // Keep the seam at the shoulder fixed as the cuff swings.
                return a+(b-a)*t+offset;
            };
            m.part(PixelArt::Shirt);
            m.surface<24>(int(std::size(sleeveY)),leoFabric,[&](int j,float x,float z){
                return sleeveCloth(relaxedSleeve(a,b,j,x,z,s,hold),j,x*s,hold);
            });
            // Jagged cuff with a lighter folded edge.
            auto hem=[&](float phi,float extra){
                float x=std::sin(phi),z=std::cos(phi);
                float y=79-12*s*x+4*std::sin(17*x+z*7)+extra;
                return axis(shoulder+P{10*s+x*40,y,45*z},shoulder.y+79);
            };
            for(int j=0;j<24;++j){
                float v=tau*j/24,w=v+tau/24;
                line(hem(v,0),hem(w,0),1.12f,0xe0b775);
                if(j%3==0)tri(hem(v,-2),hem(w,-2),hem(w,7),0x9d7746);
            }
            m.part(PixelArt::Skin);
            constexpr float along[]{-.16f,.03f,.20f,.38f,.52f,.74f,.94f,1.08f};
            constexpr float radius[]{22,28,30,29,26,19,15,14};
            m.surface<24>(int(std::size(along)),leoFabric,[&](int j,float x,float z){
                float t=along[j],r=radius[j],w=std::sin(3.14159f*t);
                float bulge=w*s*5;
                P p=b+(c-b)*t+P{bulge+x*r,-(c.z-b.z)*z*r/89-s*x*6,(r+3)*z};
                return armSkin(p,t,r,x,z,hold);
            });
            hand(c,hold);
            if(hold)shark(c);
        }
    }

    // Loft a single shell from the tail in the fist, around the nose
    // and down to the lip. The red lining and the two rows of teeth share
    // its rim, so the profile has a real opening even on a walking turn.
    void shark(P wrist){
        float amount=m.meeting?1-smooth(std::abs(m.meeting->turn)*1.45f):1.f;
        if(amount<.01f)return;
        m.part(PixelArt::Box);
        P anchor=wrist+P{10,46,0};
        Rotation roll(1+1.6f*hang+lean*5),pitch(-1.1f*breath+4*walk*step.trail+air*8),
                 yaw(-14+1.3f*drift+walk*22);
        auto at=[&](float x,float y,float z){
            return anchor+roll.roll(yaw.yaw(pitch.pitch({x,y,z})))*amount;
        };
        constexpr unsigned grey=0x494b55,fin=0x383946,red=0xb84a51;
        // A wide top jaw and a V at the tongue. Use the same vertices
        // along adjoining strips, including the two corners.
        constexpr int count=24;
        constexpr P rim[count]={
            {0,81,156},{11,81,156},{22,80,155},{33,79,154},{41,78,152},
            {46,82,146},{46,90,137},{41,101,130},{36,111,124},{29,122,119},
            {21,132,115},{11,141,112},{0,147,111},{-11,141,112},{-21,132,115},
            {-29,122,119},{-36,111,124},{-41,101,130},{-46,90,137},{-46,82,146},
            {-41,78,152},{-33,79,154},{-22,80,155},{-11,81,156}
        };
        P palate{0,109,131};
        auto section=[&](int k,int j){
            P lip=rim[j];
            float x=std::sin(j*tau/count),v=std::cos(j*tau/count);
            float high=smooth((v+.12f)/1.12f);
            switch(k){
            case 0:return P{0,0,-42};
            case 1:return P{x*9,-10*v,-36};
            case 2:return P{x*10,-10*v,32};
            case 3:return P{x*23,17-21*v,53};
            case 4:return P{x*43,44-46*v,79};
            case 5:return P{x*52,64-60*v,100+high*36};
            case 6:return P{x*53,70-61*v,98+high*76};
            case 7:return P{lip.x*1.09f,lip.y-5-76*high,lip.z-14+high*46};
            case 8:return lip+(lip-palate)*(v>0?.21f:.082f);
            case 9:return lip;
            case 10:return lip+(palate-lip)*.45f+P{0,0,-4};
            default:return palate+P{0,0,-11};
            }
        };
        auto map=[&](P p){return at(p.x,p.y,p.z);};
        for(int j=0;j<count;++j) {
            int next=(j+1)%count;
            float x=std::sin((j+.5f)*tau/count),v=std::cos((j+.5f)*tau/count);
            for(int k=0;k<11;++k){
                bool inside=k>=9;
                unsigned color=inside?0xf06c70:k==8?red:grey;
                float l=inside?(.96f-.17f*v-(k==9?.11f:0.f)):
                    k==8?.96f:.85f+.19f*v-.09f*x+.04f*std::sin(k*2.f+j*.3f);
                quad(map(section(k,j)),map(section(k,next)),map(section(k+1,next)),map(section(k+1,j)),color,l);
            }
            P left=rim[j],right=rim[next],mid=(left+right)*.5f;
            P tooth=mid+(palate-mid)*(v>.5f?.36f:.26f)+P{0,0,1};
            line(map(left),map(right),1.6f,0x64232b);
            left=left*.95f+mid*.05f;
            right=right*.95f+mid*.05f;
            tri(map(left),map(right),map(tooth),0xfff3de,.94f+.06f*v);
        }
        for(float s:{-1.f,1.f}){
            P a=at(s*40,49,131),b=at(s*40,76,84),edge=at(s*91,76,68);
            P ridge=at(s*55,62,108);
            tri(a,ridge,edge,grey);tri(b,ridge,edge,fin);tri(a,b,ridge,0x272933);
            tri(a,b,edge,0x33323b,.86f);
            P eye=at(s*36,72,159);
            tri(eye,at(s*18,79,159),at(s*44,81,156),red);
        }
        // Red cross on the upper seam and a narrow dorsal fin.
        tri(at(0,12,74),at(0,22,129),at(0,-14,103),fin);
        auto stitch=[&](float j,float h){
            int index=(int(std::floor(j))+count)%count;
            auto point=[&](int i){
                P p=section(7,i),q=section(8,i);
                return p+(q-p)*h+P{0,0,1};
            };
            P from=point(index),to=point((index+1)%count);
            return map(from+(to-from)*(j-std::floor(j)));
        };
        for(float s:{-1.f,1.f}){
            for(int j=0;j<5;++j){
                auto cross=[&](int q,float w){return stitch(q*.53f-.5f,.15f+s*(q*.036f-.09f)+w);};
                quad(cross(j,0),cross(j,.054f),cross(j+1,.054f),cross(j+1,0),red);
            }
        }
        for(int j=0;j<6;++j)line(stitch(-1.8f,.08f+j*.13f),stitch(-1.8f,.15f+j*.13f),.7f,0x292831);
    }
    void draw(){
        trousers();
        upper();
        mask();
        if(m.familyPose)embraceArms();
        else arms();
    }
};
