// Keep each costume's resting head angle, breathing and shoulder sockets.
// The hips sink first, then the spine folds over them to reach a low ball.
static void playBody(const play::Pose& p,Rig& r){
    const float w=p.weight,step=p.stride*tau,run=w*(p.chase?smooth(std::abs(p.walk)):std::abs(p.walk));
    const float bend=w*p.bend,fold=bend*(.64f+.36f*bend);
    const float bob=run*(.5f+.5f*std::cos(2*step));
    const float dir=p.side?1.f:-1.f;
    V drift{w*(12*p.gaze+17*p.walk+5*p.tilt)+5*run*std::sin(step),
            modelScale*(136*bend+10*bob-4*run-2*p.smile*w)};
    // Set the hips back as the chest comes over the supporting feet.
    drift.x=blend(drift.x,-dir*18.f,bend);
    const float facing=std::abs(p.approach)*w;
    r.yaw=blend(r.yaw+w*(7*p.gaze+24*p.walk),p.approach<0?-34.f:34.f,facing);
    r.yaw=blend(r.yaw,dir*35.f,smooth(bend*2.8f));
    r.look+=w*(18*p.gaze-12*p.walk)+3*bend*dir;
    r.tilt+=w*(11*p.tilt+2*p.walk)+run*2*std::sin(step-.54f);
    r.nod+=w*(.52f*p.nod-.15f*p.smile)+.54f*fold+.07f*bob;
    r.shine=w*p.smile;
    r.twist+=w*(3*p.tilt+4*p.walk)+2*run*std::cos(step);
    r.skirt-=run*4*std::sin(step-.87f)+w*3*p.walk;
    r.nap.fold=1.035f*fold;
    const float pitch=1.042f*r.nap.fold;
    r.leanBack=-4.52f*std::sin(pitch);
    if(p.chase && run>0 && bend==0){
        r.gait=gait::sample(true,p.stride+.10f,p.jog?gait::jogScale:gait::chaseScale,run);
        auto& g=r.gait;
        g.freeHands=true;
        g.chest*=p.jog?.54f:.80f;g.duck*=p.jog?.48f:.78f;
        const float heading=p.walk>0?1.f:-1.f;
        r.amount=run;
        drift=(V{399+modelScale*g.sway,453+modelScale*g.drop}-r.belt)*run+drift*(1-run);
        r.yaw=blend(r.yaw,heading*g.angle,run);
        r.look=blend(r.look,.22f*g.turn-11*heading,run);
        r.twist=blend(r.twist,g.bank,run);
        r.skirt=blend(r.skirt,-.6f*g.bank,run);
        r.nod=blend(r.nod,(p.jog?.25f:.43f)+.04f*std::sin(2*step),run);
        r.tilt=blend(r.tilt,.3f*g.bank,run);
    }
    r.belt=r.belt+drift;
    r.chin=r.chin+drift+V{w*(8*p.gaze+5*p.walk),175*(1-std::cos(pitch))+4*w*p.nod};
    if(r.gait.freeHands){
        const V neck=r.belt+V{0,-175}.turn(r.twist)+V{0,r.breath+6*r.nod+r.gait.duck*modelScale};
        r.chin=r.chin+(neck-r.chin)*run;
    }
    r.caseScale*=1-smooth(w*2.5f);
    for(auto& arm:r.arm){
        arm.shoulder=arm.shoulder+drift;arm.elbow=arm.elbow+drift;
        arm.wrist=arm.wrist+drift;arm.fingers=arm.fingers+drift;
    }
}

static void sideStep(const play::Pose& p,int i,float yaw,P& knee,P& ankle){
    const float phase=tau*p.stride+(i?0:tau*.5f),run=p.weight*std::abs(p.walk);
    // At mid-stance the foot moves back one cycle's travel per turn.
    // Lift only the returning heel and lead the swing with the knee.
    auto swing=[&](float t){
        // Match velocity under the hip, ease into a shorter lateral reach
        // at toe-off. This leaves the trailing knee under a narrow hem.
        const float s=std::sin(t);
        return -p.weight*p.walk*1.1f*canvas/(tau*modelScale)*s/std::sqrt(1+3*s*s);
    };
    const float lift=run*smooth(.42f-.82f*std::cos(phase));
    const Rotation front(-yaw);
    ankle=ankle+front.yaw({swing(phase),-31*lift,(i?-18.f:18.f)*run-16*lift});
    knee=knee+front.yaw({.33f*swing(phase+.26f),-17*lift,25*lift});
}

// Anchor both soles in screen space. Solve to the shoe hinge, not to
// the top of the sock. The shin tilts while the sole stays horizontal.
static void plantForPlay(const play::Pose& pose,int i,const Rotation& turn,P hip,
                         P& knee,P& ankle,P& axis,float& move){
    const float d=i?1.f:-1.f;
    const P flat{d*31,0,4};
    Footstep f;
    f.hipX=hip.x-95;f.hipZ=hip.z;
    f.jointX=turn.c*flat.x-turn.s*flat.z;
    f.jointY=gait::floorY-gait::ankleHeight;
    f.jointZ=turn.s*flat.x+turn.c*flat.z;
    gait::solveKnee(f,hip.y);
    const float w=smooth(pose.weight*pose.bend*4);
    const P joint{95+f.jointX,f.jointY,f.jointZ};
    knee=knee+(P{95+f.kneeX,f.kneeY,f.kneeZ}-knee)*w;
    axis=(joint-knee).normal();
    ankle=ankle+(joint-axis*44-ankle)*w;
    move=w;
}

// Solve to the same .745 palm point used by touch_arm.inl. Keep the
// camera-space reach independent of shoulder yaw, sleeve and hand size.
void Model::playArm(const play::Pose& p,const Rig& r,int i,P& shoulder,P& elbow,P& wrist,P& fingers){
    const float w=p.weight*(1-r.gait.weight),d=i?1.f:-1.f;
    if(w<=0)return;
    const Rotation unturn(-r.yaw);
    if(!tulip() && r.nap.fold>0){
        const P waist=local(r.belt);
        shoulder=waist+Rotation(-59.7f*r.nap.fold).pitch(shoulder-waist);
    }
    const P start=rotate(shoulder);
    P target=local({p.hand[i].x*canvas-85,p.hand[i].y*canvas});
    const float reach=std::hypot(target.x-start.x,target.y-start.y);
    target.z=blend(std::max(78.f,start.z+37)+22*smooth((100-reach)/60),-58.f,p.behind);
    if(p.bend>0 && i!=p.side)target.z=blend(target.z,126.f,p.bend);
    // Travel around the outside of the skirt when hiding the berry.
    target.x+=d*65*4*p.behind*(1-p.behind);
    const P upper=elbow-shoulder,hand=fingers-wrist;
    const P old=wrist+hand*.745f;
    const P goal=unturn.yaw(target-start);
    const P delta=(old-shoulder)*(1-w)+goal*w+unturn.yaw({d*15,0,21})*(4*w*(1-w));
    const float dist=delta.length();
    // Soften the stop over the last few pixels. Unreachable targets
    // report their actual contact point to the ball simulation.
    constexpr float span=166;
    const float edge=std::max(0.f,12-std::abs(dist-span));
    const float length=std::min(dist,span)-w*edge*edge/48;
    const P axis=delta.normal();
    const float a=blend(upper.length(),63,w),b=blend((old-elbow).length(),77,w);
    const float along=(length*length+a*a-b*b)/std::max(1.f,2*length);
    const P pole=unturn.yaw({d*(.75f+.5f*p.behind),1,-.56f});
    const P out=(pole-axis*axis.dot(pole)).normal();
    const float flex=a*a-along*along;
    const float height=std::sqrt(.5f*(flex+std::hypot(flex,116.f)));
    const P aim=axis*along+out*height;
    const float engage=smooth(w*1.8f);
    const P rest=(old-elbow).normal();
    elbow=shoulder+(upper+(aim-upper)*engage).normal()*blend(upper.length(),aim.length(),engage);
    const P line=(shoulder+axis*length-elbow).normal();
    const float palm=blend(hand.length(),31,w);
    const P direction=(line+(hand.normal()-rest)*(1-engage)).normal();
    wrist=shoulder+axis*length-direction*(palm*.745f);
    fingers=wrist+direction*palm;
}

// The small gifts are cut paper in the same depth buffer as the hands.
// Draw in 168 px units, sampled at the costume's normal supersample rate.
void Model::playProp(const play::Pose& p,const P (&hands)[2]){
    using play::Prop;
    const Prop prop=p.prop;
    const bool pair=prop==Prop::Basket || prop>=Prop::Letter;
    const int i=p.side;
    const P center=pair?(hands[0]+hands[1])*.5f:hands[i];
    const float k=p.weight*p.appear;
    const float unit=side/168.f;
    const auto pos=[&](int n){return V{palms.hand[n].x*side,palms.hand[n].y*side};};
    const bool sketch=prop==Prop::Sketch;
    const V origin=sketch?pos(1)-V{20*unit,0}:pair?(pos(0)+pos(1))*.5f:pos(i);
    part(PixelArt::Grip);
    if(prop==Prop::Ball){
        const float radius=.036f*side*k;
        for(int y=std::max(0,int(origin.y-radius));y<std::min(side,int(origin.y+radius)+1);++y)
            for(int x=std::max(0,int(origin.x-radius));x<std::min(side,int(origin.x+radius)+1);++x){
                const float u=(x+.5f-origin.x)/radius,v=(y+.5f-origin.y)/radius;
                const float r=u*u+v*v;
                if(r>1)continue;
                const float z=std::sqrt(1-r);
                const int at=y*side+x;
                const float front=center.z+14*z*k;
                if(depth[at]>front)continue;
                const float band=std::abs(.86f*v-.5f*u+.23f*z);
                const float shine=(u+.31f)*(u+.31f)+(v+.49f)*(v+.49f);
                unsigned c=r>.77f?0x264154:shine<.039f?0xf7ffeb:
                    band<.16f?0xffc35b:band<.28f?0xfff0b2:
                    v+.4f*u>.39f?0x197380:0x39c6c2;
                rgba[at]=0xff000000|c;depth[at]=front;pixel->samples[at]=PixelArt::Grip;
            }
        return;
    }
    // Tilt the plane through both contact points. During a portrait
    // reveal it turns about the vertical axis between the palms.
    const V line=sketch?V{40*unit,0}:pair?pos(1)-pos(0):V{1,0};
    const float span=std::max(1.f,line.length());
    const bool flip=prop==Prop::Portrait || sketch;
    const float size=unit*(flip?p.weight:k);
    const V right=line*(size/span),down{-right.y,right.x};
    const float slope=pair?(hands[1].z-hands[0].z)*size/span:0;
    const float page=flip?std::sin(p.appear*tau*.25f):1;
    float layer=prop==Prop::Strawberry?4.f:0;
    auto point=[&](float x,float y){
        V v=origin+right*(x*page)+down*y;
        return Vertex{v.x,v.y,center.z+x*slope+layer,0,0,1.01f};
    };
    auto quad=[&](V a,V b,V c,V e,unsigned color){
        auto l=point(a.x,a.y),r=point(b.x,b.y),s=point(c.x,c.y),t=point(e.x,e.y);
        triangle(l,r,s,color,true);triangle(s,t,l,color,true);
        layer+=.002f;
    };
    auto rect=[&](float x,float y,float w,float h,unsigned color){
        quad({x,y},{x+w,y},{x+w,y+h},{x,y+h},color);
    };
    auto stroke=[&](V a,V b,float width,unsigned color){
        const V v=b-a,edge=V{-v.y,v.x}*(width*.5f/std::max(.01f,v.length()));
        quad(a-edge,b-edge,b+edge,a+edge,color);
    };
    auto ellipse=[&](float x,float y,float rx,float ry,unsigned color){
        const auto c=point(x,y);
        auto prev=point(x+rx,y);
        const int count=rx+ry<7?8:24;
        for(int j=1;j<=count;++j){
            float t=tau*j/count;
            auto q=point(x+rx*std::cos(t),y+ry*std::sin(t));
            triangle(c,prev,q,color,true);
            prev=q;
        }
        layer+=.002f;
    };
    constexpr unsigned ink=0x553247,cream=0xfff3ce,crimson=0xe04660,pink=0xff95a0,
                       gold=0xfab042,leaf=0x327262,mint=0x83bd76;
    auto bloom=[&](float x,float y,float r,unsigned color){
        ellipse(x,y,r,r,ink);
        for(int j=0;j<5;++j){
            float t=j*tau/5;
            ellipse(x+.63f*r*std::sin(t),y-.63f*r*std::cos(t),.5f*r,.5f*r,color);
        }
        ellipse(x,y,r*.42f,r*.42f,gold);
        ellipse(x-r*.08f,y-r*.11f,r*.21f,r*.22f,cream);
    };
    auto bow=[&](float x,float y,unsigned fabric,unsigned light){
        for(float d:{-1.f,1.f}){
            stroke({x,y},{x+3*d,y+5},2.3f,fabric);
            ellipse(x+2.5f*d,y-1,3,2,fabric);
            stroke({x+d,y},{x+3.5f*d,y-1.5f},1,light);
        }
        ellipse(x,y,1.6f,1.6f,light);
    };
    auto petal=[&](float x,float y,float t,bool gilded){
        const V a{x,y},b{2.2f*std::cos(t),2.2f*std::sin(t)},c{-b.y*.68f,b.x*.68f};
        quad(a-b,a+c,a+b,a-c,gilded?0xdd822d:0xd94b6a);
        ellipse(x+b.x*.27f,y+b.y*.27f,1.52f,1.42f,gilded?0xffcb40:pink);
        stroke(a,a+b*.8f,.83f,gilded?cream:0xffdcde);
    };
    if(prop==Prop::Strawberry){
        ellipse(0,-6.8f,5.4f,4.8f,ink);
        quad({-5,-5.2f},{5,-5.2f},{1,-.25f},{-1,-.25f},ink);
        ellipse(0,-6.8f,4.65f,4.08f,0xc92948);
        ellipse(-.91f,-6.64f,3.61f,3.8f,0xff4d50);
        ellipse(-1.97f,-7.02f,1.9f,2.4f,0xff7672);
        ellipse(0,-3.1f,1.91f,1.67f,crimson);
        for(int row=0;row<3;++row)for(int j=0;j<3-row;++j)
            ellipse((j-1+row*.5f)*2.8f,-7.4f+2.27f*row,.5f,.72f,cream);
        for(int j=-1;j<=1;++j){
            stroke({0,-10.4f},{4.5f*j,-8.6f},2.14f,leaf);
            stroke({0,-10.6f},{4.f*j,-9.28f},1.06f,mint);
        }
        stroke({0,-10.2f},{1.6f,-13.5f},1.54f,leaf);
        return;
    }
    if(prop==Prop::Petals){
        for(int j=0;j<p.petals;++j)
            petal((j-(p.petals-1)*.5f)*4.1f,-2.5f-2*(j%2),-.8f+j*.7f,j<p.gold);
        return;
    }
    if(prop==Prop::Basket){
        // The dark inside is behind the caught petals. Cover their bottom
        // halves with the near lip of the woven basket.
        ellipse(0,0,22,5,ink);
        ellipse(0,-.3f,21,4.4f,0xf6ba60);
        ellipse(0,0,19.7f,3.8f,0x633937);
        for(int j=0;j<std::min(p.petals,18);++j)
            petal(float(j*13%31-15),1-j%3*.8f,j*1.76f,j<p.gold);
        quad({-21,1},{21,1},{15,14},{-15,14},ink);
        quad({-19,1.6f},{19,1.6f},{14.5f,13},{-14.5f,13},0xa86136);
        for(int j=0;j<4;++j){
            float y=3+2.38f*j;
            for(int m=-3;m<=3;++m){
                float x=4.45f*m+(j%2?1.2f:-1.2f);
                rect(x-1.86f,y-.006f*x*x,3.87f,1.71f,m<1?0xf9be68:0xd89048);
            }
        }
        for(float d:{-1.f,1.f}){
            stroke({d*21,.2f},{d*15,13},2.8f,0x8f4b32);
            stroke({d*21,0},{d*15,13},1.45f,0xffca75);
            for(int j=0;j<8;++j){
                float x=j*2.62f;
                auto lip=[&](float q){return V{d*q,3.3f-.007f*q*q};};
                stroke(lip(x),lip(x+2.8f),2.8f,0x9e5237);
                stroke(lip(x),lip(x+2.8f),1.9f,j%2?0xe99748:0xffdb84);
            }
            ellipse(18.7f*d,0,2.5f,2.7f,0x904329);
            ellipse(18.7f*d,-.44f,1.85f,1.85f,0xffdb84);
        }
        rect(-15,11.77f,30,1,0xe49b4a);
        stroke({-12,5},{-4,5},2.5f,leaf);
        bloom(-8,5,3,cream);
        return;
    }
    if(prop==Prop::Bouquet){
        int count=std::min(11,p.petals);
        for(int j=0;j<count;++j){
            float t=2.4f*j,d=3*std::sqrt(float(j));
            V tip{d*std::cos(t),-14+d*.72f*std::sin(t)};
            stroke({-tip.x*.32f,6},tip,1.6f,j%2?leaf:mint);
            ellipse(tip.x*1.29f,tip.y+2.7f,3,3.2f,leaf);
        }
        for(int j=count-1;j>=0;--j){
            float t=2.4f*j,d=3*std::sqrt(float(j));
            bloom(d*std::cos(t),-14+d*.72f*std::sin(t),3.7f,j<p.gold?gold:j%2?pink:cream);
        }
        bow(0,-4,p.gold?0xd77b2b:crimson,p.gold?0xffdc67:pink);
        return;
    }
    if(prop==Prop::Wreath){
        for(int j=0;j<28;++j){
            const float t=j*tau/28;
            float x=18.5f*std::cos(t),y=12.7f*std::sin(t);
            ellipse(x,y,3.1f,2.8f,leaf);
            ellipse(x,y-1,2.6f,1.43f,mint);
            if(j%2==1)bloom(x,y,3.2f,j%4==1?pink:cream);
        }
        bow(0,12,crimson,pink);
        return;
    }
    // The sheet and book cover fold out from the grip line.
    const bool album=prop==Prop::Album,letter=prop==Prop::Letter;
    const float h=letter?11.f:15.f;
    rect(-21,-h,42,2*h,ink);
    rect(-20,-h+1,40,2*h-2,album?0x347369:0xe7b767);
    rect(-19,-h+2,38,2*h-4,cream);
    auto writing=[&](float x,float y,int count){
        for(int j=0;j<count;++j){
            rect(x,y+j*3,6.f-j%2,1,0x936454);
            rect(x+7,y+j*3,6.f-j%3,1,0xbc8d71);
        }
    };
    if(letter){
        rect(-15,-17,30,18,0xb08356);
        rect(-14,-16,28,16,0xfff9e3);
        writing(-10,-13,4);bloom(9,-11,2.83f,pink);
        quad({-19,-5},{0,2},{19,-5},{19,8},0xe7bd78);
        quad({-19,-5},{0,2},{19,8},{-19,8},0xffdd9c);
        stroke({-19,8},{0,-.35f},1.13f,0xab7254);
        stroke({19,8},{0,-.35f},1.13f,0xab7254);
        ellipse(0,1,4,4,0xa62943);
        ellipse(0,.28f,3.25f,3.25f,crimson);
        bloom(0,.23f,1.8f,cream);
    }else if(album){
        rect(-1,-13,2,26,0xcda777);rect(.8f,-13,1,26,0xfff9e1);
        rect(-17,-10,14,14,0xab7d62);rect(-16,-9,12,12,0x8fc8c5);
        bloom(-10,-3,4.2f,cream);writing(-16,6,2);writing(3,-8,5);
        rect(10,7,5,9,crimson);rect(10,7,1,9,pink);
    }else if(sketch){
        rect(-18,-12,36,24,0xc17847);
        rect(-7,-15,14,4,leaf);rect(-5,-14,10,1,mint);
        const V gripOffset=(pos(0)-origin)*(1/unit);
        const V tip=gripOffset+V{9,-9};
        stroke(gripOffset-V{3,-3},tip,2.4f,ink);
        stroke(gripOffset-V{3,-3},tip,1.3f,gold);
        ellipse(tip.x,tip.y,1.65f,1.95f,crimson);
    }else if(prop==Prop::Drawing && p.detail>=0){
        foodSprite(center+P{0,0,1},25*k*canvas/(168*ratio),line.angle(),
                   feeding::sprite(Food::Cake,false,p.detail));
    }else if(prop==Prop::Portrait){
        // The model's costume is the subject. Use the stable save ID, so
        // a Tulip portrait never falls back to the retired sixth outfit.
        constexpr unsigned hair[]{0x794630,0xe885ac,0xe29946,0x946145,0x4161a6,0x684334,0xdfba76};
        constexpr unsigned cloth[]{leaf,0x49334b,mint,crimson,0x957ddd,0x4a9d85,0xeb7b33};
        const int index=costumeIndex(p.detail);
        const unsigned locks=hair[index],dressColor=cloth[index];
        ellipse(0,10,10,2.7f,dressColor);rect(-7,5,14,6,dressColor);
        ellipse(0,-1,10.3f,10.5f,ink);
        ellipse(0,-1,10,10,locks);
        ellipse(0,.4f,8,7.3f,0xffcca4);
        for(float d:{-1.f,1.f}){
            ellipse(d*3.7f,0,2,2.25f,0x292439);
            ellipse(d*3.7f-.52f,-.54f,.6f,.6f,cream);
            ellipse(d*5.3f,2.7f,1.5f,.8f,pink);
            ellipse(d*4,-5.8f,4.7f,2.11f,locks);
            if(index==1)ellipse(d*8,-8.6f,4.4f,3.8f,locks);
            if(index==3)quad({d*9,-5},{d*9,-12},{d*4,-8},{d*5,-5},cream);
        }
        ellipse(0,4,1.6f,.75f,crimson);
        if(!index || index==5){
            ellipse(0,-9,8,3.6f,0xe1ab65);
            rect(-8,-9,16,1.8f,index?cream:leaf);
            ellipse(0,-6.8f,13,1.61f,0xffce80);
        }
        if(index==2 || index==4 || index==6){
            for(int j=-2;j<=2;++j)bloom(3.6f*j,-10+.62f*j*j,2.46f,index==4?pink:cream);
        }else bloom(7,-7,2.7f,index==3?crimson:cream);
        bow(0,9,dressColor,cream);
    }else{
        for(int j=-1;j<=1;++j){
            V tip{9.f*j,-7.f+4*std::abs(j)};
            stroke({0,10},tip,1.7f,leaf);
            bloom(tip.x,tip.y,4.16f,j?pink:gold);
        }
        bow(0,5,crimson,pink);
    }
}
