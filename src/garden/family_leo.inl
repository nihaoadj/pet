// Poses in the reference camera are converted back into the turning
// character's own space before the sleeve, fingers and shoes are built.
    P relative(P cameraPoint) const {
        auto& h=*m.familyPose;
        P d=cameraPoint-P{h.leoX,h.leoY,0};
        return P{217,229,0}+Rotation(-h.leoYaw).yaw(d*(1/h.view.leo));
    }
    // UV islands from the side shot at frame 890, below the standing
    // atlas. Keep the edges of each island out of the bilinear filter.
    static Mapped profile(P p,float u,float v,float light){
        return {world(p),texX+u,texY+368+v,light};
    }
    void familyStance(){
        const auto& h=*m.familyPose;
        m.turn=Rotation(h.leoYaw);
        float w=m.meeting?m.meeting->pose:1.f;
        root=root*(1-w);
        breath=blend(breath,.75f*std::sin((h.t-858)*.14f),w);
        tip=Rotation(h.track({{801,0},{813,-11},{817,-8},{828,-4},{852,-2},
                              {876,-2},{899,-2},{941,-3},{956,-10},{972,0}}));
        swivel=Rotation(h.track({{802,0},{834,5},{866,2},{881,-6},{944,-7},{957,6},{975,0}}));
        tilt=Rotation(-3*h.close+.65f*breath);
        throat=chest({216,87,13});
        neck=Rotation(5-13*h.close+breath);
        look=Rotation(9+5*h.close);
        float pitch=h.track({{801,-14},{821,-2},{842,1},{858,0},{881,-7},{892,-9},
                             {924,-9},{946,-8},{964,-16},{980,-12}});
        if(m.meeting){
            // The idle mask is tilted toward the heavy hand. Turn its
            // gaze toward her first and only then lower the chin.
            float sign=m.meeting->mirror?-1.f:1.f;
            neck=Rotation(blend(sign*(16+2.8f*hang+2*drift),5+breath,w));
            look=Rotation(blend(sign*(8+3.2f*breath+9*glance),9,w));
            pitch=blend(-3+1.7f*breath,pitch,w);
        }
        chin=Rotation(pitch);
    }
    void kneelingLeg(int i,P& knee,P& ankle,float& pitch){
        const auto& h=*m.familyPose;
        P fromKnee=knee,fromAnkle=ankle;
        if(i){
            // The forward boot stays planted from invitation to release.
            knee=relative({h.track({{801,351},{816,344},{830,345},{946,345},{971,351}}),
                           404+12*h.kneel,49});
            ankle=relative({343,508,47});
            pitch=0;
        }else{
            // Lower the other knee and roll the boot onto the tip.
            knee=relative(family::path(h,{{801,{384,392,-38}},{813,{394,421,-40}},
                 {819,{384,451,-41}},{831,{379,452,-40}},{942,{378,452,-40}},
                 {952,{378,440,-40}},{963,{372,401,-39}},{975,{385,392,-38}}}));
            ankle=relative(family::path(h,{{802,{392,483,-42}},{811,{432,454,-42}},
                 {819,{471,438,-42}},{829,{472,444,-42}},{944,{472,444,-42}},
                 {950,{464,438,-42}},{958,{419,457,-42}},{965,{392,482,-42}},{974,{392,483,-42}}}));
            pitch=h.track({{802,0},{810,-42},{817,-111},{827,-115},{944,-115},{951,-91},
                           {958,-11},{965,0}});
        }
        if(m.meeting){
            if(m.meeting->mirror){
                fromKnee.x-=6;fromKnee.z=10-fromKnee.z;
                fromAnkle.x-=26;fromAnkle.z=-fromAnkle.z;
            }
            knee=fromKnee+(knee-fromKnee)*m.meeting->pose;
            ankle=fromAnkle+(ankle-fromAnkle)*m.meeting->pose;
        }
    }

    void familyPalm(P wrist,bool frontArm,P direction,P wide,float fan,float bend){
        // Four independent rays wrap around the back. The rear thumb
        // remains behind the brim while the other fingers pass in front.
        P forward=direction.normal();
        P across=(wide-forward*wide.dot(forward)).normal();
        P normal=across.cross(forward).normal();
        const auto& h=*m.familyPose;
        Rotation inv(-h.leoYaw);
        // The fingers finish uncurling after the elbow starts moving.
        // Match the length and shade of the resting hand at the turn.
        float rest=1-bendWeight();
        bool reverse=m.meeting && m.meeting->mirror;
        RestHand relaxed(*this,wrist,frontArm==reverse,reverse);
        auto follow=[rest](P target,P start){return target+(start-target)*rest;};
        float light=1-rest*.07f;
        auto at=[&](float lateral,float along,float out){
            return wrist+inv.yaw(across*lateral+forward*along+normal*out)*(1/h.view.leo);
        };
        m.part(PixelArt::Skin);
        float stroke=frontArm?0.f:h.hold(870,879,936,947);
        float around=frontArm?h.hold(865,874,940,953):0.f;
        const float beckon=h.hold(827,834,835,843);
        const float invite=fan*(1-.75f*beckon);
        const float roll=frontArm?1.f:.87f;
        // A broad thenar pad flows into a narrower scarred wrist. The
        // metacarpals slope down from index to little finger.
        m.surface<24>(9,mixRGB(0xc09a87,0xac8c80,rest),[&](int j,float x,float z){
            constexpr float y[]{-11,-4,3,12,23,35,43,49,52};
            constexpr float w[]{15,19,20,24,30,33,33,29,16};
            constexpr float thick[]{14,18,19,20,19,16,14,11,5};
            float pad=std::max(0.f,-x)*smooth((y[j]-2)/18)*smooth((50-y[j])/19);
            P p=at(x*w[j]-pad*6,y[j]-6*x,z*(thick[j]+3*pad)-bend*j*.58f);
            if(rest>0){
                constexpr float height[]{-6,-2,3,10,16,25,32,45,49};
                constexpr float depth[]{14,16,19,24,29,31,32,30,18};
                constexpr float radius[]{12,13,14,15,16,16,16,12,3};
                p=follow(p,relaxed.at(z*radius[j],height[j],2-x*depth[j]));
            }
            float scar=std::exp(-.017f*(y[j]-10)*(y[j]-10))*(1-x*x);
            return Mapped{world(p),0,0,light*roll*(.95f-.06f*x+.09f*z-.16f*scar)};
        });
        // Round the sides of the three phalanges but keep a flat finger
        // pad and tapered, squared end. Rings share the joint tangent.
        auto digit=[&](int index,P a,P b,P c,P d,float radius,unsigned color){
            bool thumb=index==4;
            if(rest>0){
                auto p=relaxed.joints(index);
                a=follow(a,p[0]);b=follow(b,p[1]);
                c=follow(c,p[1]+(p[2]-p[1])*.52f);d=follow(d,p[2]);
                radius=blend(radius,thumb?9.8f:7.4f,rest);
                color=mixRGB(color,thumb?0xb4968a:index==0?0xb9988a:0xa9887c,rest);
            }
            auto center=[&](float t){
                if(t<1)return a+(b-a)*t;
                if(t<2)return b+(c-b)*(t-1);
                return c+(d-c)*(t-2);
            };
            constexpr float t[]{-.35f,-.18f,0,.53f,.86f,1,1.13f,1.70f,1.95f,2.13f,2.68f,2.91f,3,3.03f};
            constexpr float r[]{.15f,.82f,1.02f,1,.94f,.99f,.94f,.89f,.91f,.86f,.83f,.78f,.60f,.03f};
            P ref=inv.yaw(thumb?normal:across);
            m.surface<12>(int(std::size(t)),color,[&](int j,float x,float z){
                P axis=(center(t[j]+.28f)-center(t[j]-.28f)).normal();
                P lateral=(ref-axis*axis.dot(ref)).normal();
                P out=lateral.cross(axis);
                float w=radius*r[j];
                P p=center(t[j])+lateral*(x*w*(1.22f-.22f*x*x))+out*(z*w*(1.06f-.18f*z*z));
                float joint=j==5||j==8?.93f:j==12?.91f:1.f;
                return Mapped{world(p),0,0,light*joint*(.97f+.11f*z-.055f*x)};
            });
        };
        constexpr float reach[]{44,48,44,36};
        constexpr float splay[]{-5,-1,2,5};
        for(int j=0;j<4;++j){
            float s=j-1.5f,d=s*15.9f;
            float rootY=43-3.4f*s;
            float length=reach[j];
            float spread=splay[j]*invite;
            float curl=std::min(1.f,bend+.49f*beckon+.036f*j);
            // The index leads. The last three fingers dip together before
            // their tips turn back in. Keep the thumb on the other side.
            float dip=invite*(j==0?3.f:10.f);
            float fold=curl*(1-.68f*stroke);
            // Curl across the hat, with the middle joint leading the
            // pad. A straight approach points all four tips at the camera.
            float turnIn=around*6+stroke*15;
            P a=at(d,rootY-3,-3*bend);
            P b=at(d+spread*.38f+dip*.63f,rootY+.42f*length,-3-3*fold+stroke*5);
            P c=at(d+spread*.8f+dip,rootY+(.77f-.13f*fold)*length,-4-13*fold+turnIn);
            P endPoint=at(d+spread+dip*.32f,rootY+(1.09f-.25f*fold)*length,
                     -5-(28.f+j*1.4f)*fold+turnIn+stroke*14);
            digit(j,a,b,c,endPoint,j==3?7.9f:8.55f,frontArm?0xc09c86:0xa27c70);
        }
        P thumbBase=at(-15,11,0);
        P saddle=at(-33-8*fan+9*stroke,26,5);
        P hinge=at(-40-13*fan+14*stroke+7*around,49,3+12*stroke);
        P endPoint=at(-36-20*fan+14*stroke+8*around,65+20*fan,-4-8*bend+11*stroke-8*around);
        digit(4,thumbBase,saddle,hinge,endPoint,11.3f,frontArm?0xc39c8b:0x977568);
        if(frontArm){
            // Broken branch at the base of the thumb, visible both in
            // the invitation and when the large hand falls to his side.
            auto scar=[&](float x,float y){
                return at(x,y,20.9f-.014f*x*x-.12f*std::abs(12-y)-bend*1.6f);
            };
            auto mark=[&](float x,float y,float u,float v,float width){
                line(scar(x,y),scar(u,v),width*(1-rest),0x83574e);
            };
            mark(-17,21,-11,17,1.03f);mark(-11,17,-4,18,.88f);
            mark(-4,18,0,13,1.04f);mark(0,13,6,12,.85f);
            mark(6,12,11,5,.88f);mark(-10,17,-8,10,.64f);
            mark(-4,18,-1,24,.7f);mark(0,13,-4,10,.74f);
        }
    }

    void embraceArms(){
        const auto& h=*m.familyPose;
        // The two hands arrive at different times. On the reverse view
        // (78-80 s) the lower one stays on the apron while the other hand
        // brushes the head three times before dropping toward the shoulder.
        const float brush=h.track({{873,0},{879,1},{890,0},{899,1},{910,.07f},
                                   {922,1},{935,0}});
        const float wrap=h.hold(863,874,941,956);
        const float pat=h.hold(868,879,935,949);
        const float fan=h.hold(803,820,850,874)+h.hold(942,957,961,981)*.55f;
        float lowered=m.meeting?1-m.meeting->pose:0.f;
        for(int i=0;i<2;++i){
            bool frontArm=i!=0;
            float sign=frontArm?1.f:-1.f;
            P a=chest({216+sign*96,frontArm?119.f:137.f,-4});
            P elbow=frontArm?family::path(h,{
                {801,{390,213,105}},{811,{396,270,136}},{818,{380,335,132}},
                {828,{334,326,135}},{844,{376,336,132}},{854,{374,334,136}},
                {863,{345,318,140}},{873,{296,305,149}},{882,{290,292,149}},
                {897,{285,297,148}},{916,{284,295,148}},{940,{285,297,148}},
                {949,{330,313,149}},{957,{383,274,143}},{967,{398,224,128}},
                {978,{386,211,103}}}):family::path(h,{
                {801,{351,220,-103}},{819,{318,316,-126}},{833,{302,308,-125}},
                {853,{318,309,-121}},{866,{292,275,-112}},{876,{272,248,-73}},
                {898,{260,247,-62}},{940,{262,251,-62}},{950,{281,293,-88}},
                {967,{338,241,-118}},{981,{351,220,-103}}});
            P wrist=frontArm?family::path(h,{
                {801,{369,312,100}},{810,{341,364,152}},{817,{301,387,179}},
                {827,{236,343,165}},{833,{241,339,156}},{842,{280,362,188}},
                {852,{292,357,188}},{858,{281,348,182}},{864,{250,322,168}},
                {868,{223,304,136}},{872,{245,300,99}},{881,{244,290,100}},
                {893,{238,299,97}},{919,{235,294,96}},{939,{237,299,98}},
                {946,{232,308,117}},{951,{250,319,154}},{958,{320,337,174}},
                {966,{375,318,126}},{981,{372,312,104}}}):
                family::path(h,{
                {801,{351,316,-86}},{817,{321,318,-139}},{826,{267,297,-136}},
                {841,{298,301,-167}},{856,{300,304,-168}},{864,{257,279,-136}},
                {868,{229,248,-78}},{873,{239,225,-17}},{879,{239,221,2}},
                {890,{232,232,8}},{899,{233,223,6}},{911,{232,231,9}},
                {923,{234,224,9}},{935,{233,230,9}},{941,{231,248,2}},
                {950,{227,292,-72}},{961,{298,303,-133}},{977,{352,316,-92}}});
            if(!frontArm){wrist.x+=pat*7;wrist.y-=brush*23;elbow.y-=brush*11;}
            if(frontArm){
                a.z+=3*wrap;
                elbow.x+=24*wrap;
                elbow.y-=3*wrap;
                wrist.x-=7*wrap;
                wrist.z+=16*wrap;
            }
            P b=relative(elbow),c=relative(wrist);
            bool reversed=m.meeting && m.meeting->mirror,held=frontArm==reversed;
            if(m.meeting){
                // Continue from the actual resting elbow and wrist. In
                // the reversed shot the toy hand is the nearer one.
                auto rest=[&](P p){
                    if(reversed)p.x=434-p.x;
                    return p;
                };
                float w=m.meeting->pose;
                P u=chest(rest(held?P{119,147,-3}:P{313,122,-3}));
                P v=chest(rest(held?P{106,216,0}:P{330,192,1}))+P{sign*breath,0,0};
                P hand=rest(held?P{99,292,28}:P{345,275,35})+root+
                    P{sign*(held?hang*1.7f:hang*2-flex*6),hang*1.5f,breath*2+5*flex};
                a=u+(a-u)*w;b=v+(b-v)*w;c=hand+(c-hand)*w;
            }
            P arm=(b-a).normal(),fore=(c-b).normal();
            auto cross=[](P axis){
                // Parallel transport the sleeve seam as the elbow swings.
                P ref{1,0,0};
                return (ref-axis*axis.dot(ref)).normal();
            };
            P left=cross(arm),front=left.cross(arm);
            m.part(PixelArt::Shirt);
            constexpr float sy[]{-32,-28,-21,-11,2,16,26,39,54,60,63,68,70,75,79,82};
            constexpr float sw[]{4,20,33,41,46,45,40,38,38,39,37,40,36,39,38,31};
            auto ring=[&](int j,float x,float z){
                float y=sy[j],w=sw[j];
                float cuff=smooth((y-39)/40);
                // Turn the rolled sleeve away from the forearm so the
                // scar emerges below the folded edge, never inside it.
                float edge=cuff*(-sign*7*x+5*z)+smooth((y-69)/10)*(
                    3.2f*std::sin(11*x+7*z)+5*std::sin(5*z-3*x));
                P raised=a+arm*(y+edge+smooth((y+8)/90)*((b-a).length()-84))
                     +left*(x*w)+front*(z*(w+5));
                return raised+(relaxedSleeve(a,b,j,x,z,sign,held)-raised)*lowered;
            };
            fabric([&](bool side,unsigned material){
                m.surface<24>(int(std::size(sy)),material,[&](int j,float x,float z){
                    P p=ring(j,x,z);
                    if(!side)return sleeveCloth(p,j,x*sign,held);
                    // Row endpoints trace the two sides of the sleeve in
                    // the reference. The band follows the ring, not the screen.
                    constexpr float outerX[]{108,116,120,122,118,109,92,78,64,53,50,43,41,32,26,19};
                    constexpr float outerY[]{33,42,54,64,69,73,78,86,105,112,115,119,120,122,123,123};
                    constexpr float innerX[]{99,88,79,69,56,49,43,36,28,22,19,16,14,10,8,7};
                    constexpr float innerY[]{30,24,20,18,20,25,34,42,48,54,55,58,59,60,62,66};
                    float q=.5f+.48f*z;
                    float u=blend(outerX[j],innerX[j],q),v=blend(outerY[j],innerY[j],q);
                    float lit=j==10||j==12?.77f:j==11||j==13?1.10f:j==15?.65f:1.f;
                    return profile(p,u,v,lit*(frontArm?1.f:.76f));
                });
            });
            for(int j=0;j<24;++j){
                auto hem=[&](int index){
                    float theta=tau*index/24.f;
                    return ring(14,std::sin(theta),std::cos(theta));
                };
                tri(hem(j),hem(j+1),b-arm*21,0x644121);
                line(hem(j),hem(j+1),.80f,j%5==1?0xe1be80:0xb58a49);
            }
            m.part(PixelArt::Skin);
            ball(b-arm*8,{19,19,19},frontArm?0x976e61:0x78594e);
            left=cross(fore);front=left.cross(fore);
            constexpr float length[]{-.37f,-.29f,-.16f,.01f,.19f,.39f,.54f,.77f,1.f,1.1f};
            constexpr float radius[]{4,17,25,30,31,30,27,22,19,15};
            fabric([&](bool side,unsigned material){
                m.surface<24>(int(std::size(length)),material,[&](int j,float x,float z){
                    float u=length[j],r=radius[j],v=std::max(0.f,u);
                    P p=b+(c-b)*u+left*(r*x)+front*((r+2)*z);
                    if(!side)return armSkin(p,std::max(-.16f,u),r,reversed?-x:x,z,held);
                    float s=std::clamp(49-44*u+6*x,5.f,53.f);
                    float lo=std::max(9.f,21-.25f*s);
                    float hi=52+.12f*s;
                    float t=blend(lo,hi,.5f-.48f*z);
                    if(!frontArm){
                        s=25+8*x+7*z;
                        t=64+std::clamp(52-47*v+3*z,4.f,55.f);
                    }
                    return profile(p,256+s,t,(frontArm?1.f:.84f)*(.96f+.08f*z+.09f*x-.26f*smooth((.14f-u)/.36f)));
                });
            });
            P aim=frontArm?family::path(h,{
                {801,{-.14f,1,0}},{817,{-.76f,.62f,.08f}},{827,{-1,.04f,-.08f}},
                {833,{-.96f,-.16f,.28f}},{845,{-.90f,.20f,.25f}},{860,{-1,.17f,.03f}},
                {867,{-.89f,-.21f,-.46f}},{873,{-.18f,-.20f,-1}},{939,{-.17f,-.17f,-1}},{949,{-.74f,.14f,-.79f}},
                {958,{-.68f,.74f,-.18f}},{975,{-.21f,1,.03f}}}):
                family::path(h,{
                {801,{-.08f,1,0}},{818,{-1,.03f,.41f}},{831,{-.82f,-.08f,.65f}},
                {856,{-.88f,.12f,.14f}},{866,{-.92f,-.38f,.32f}},
                {870,{-.59f,-.78f,.57f}},{875,{.29f,-.87f,.55f}},
                {883,{.58f,-.63f,.86f}},{932,{.58f,-.63f,.86f}},{942,{.04f,-.60f,.83f}},
                {949,{-.52f,-.38f,.69f}},{959,{-.93f,.58f,.5f}},{973,{-.10f,1,.11f}}});
            if(!frontArm){
                aim.x+=pat*(.08f*brush-.36f);
                aim.y-=brush*.31f;
                aim.z+=pat*.23f;
            }
            P wide=frontArm?P{aim.y+wrap*.11f,-aim.x+wrap*1.44f,.24f-.36f*wrap-.73f*fan}:
                         P{aim.y+.41f*wrap,-aim.x+1.53f*wrap,.39f-.67f*wrap};
            familyPalm(c,frontArm,aim,wide,fan,.22f+.64f*wrap+.16f*(1-fan));
        }
    }
