// UV origin and frame rectangles are defined in tools/classic_atlas.ps1.
// The front and profile meet on the two braids, leaving the face free
// to turn independently of the shirt and halter.
namespace {
Mapped original(P p,float u,float v,float light=1) {
    return {p,texX+u-.5f,texY+v-.5f,light};
}
constexpr unsigned steel=0xc9d9e4,teal=0x3f636b;
}

// The reference only shows the lower apron in perspective. Lay out the
// pocket and the two mended areas once in the unrolled cloth coordinates.
// They subsequently deform with the same panel as the knees and hem.
void Model::prepareClassicMap(std::vector<unsigned>& pixels) {
    pixels.resize(classicWidth*(classicHeight+288));
    unsigned seed=871;
    for(int y=0;y<288;++y)for(int i=0;i<256;++i) {
        float x=i-128.f,v=float(y);
        seed=seed*1664525u+1013904223u;
        float noise=float(seed>>24)/255.f-.5f;
        float crease=std::sin(.103f*x+.014f*v)+.56f*std::sin(.18f*x-.035f*v);
        float light=.98f+.038f*crease-.13f*smooth((39-v)/37)-.1f*smooth((v-178)/100);
        unsigned rgb=wardrobe::light(0x395e65,light+.062f*noise);
        // The sloping lip and irregular bottom edge follow the visible
        // pocket in the New half of the 13.15 s frame.
        float u=x-3+.024f*(v-140);
        float w=v-132+.22f*u;
        float px=218+1.34f*u,py=923+.97f*(v-132);
        float rim=std::max(std::abs(u)-34,std::abs(w)-51);
        if(rim<5) {
            auto swatch=pixels[int(py)*classicWidth+int(px)];
            float sat=float(int((swatch>>8)&255)-int((swatch>>16)&255));
            // Exclude the red flask and the overlapping leather pouch.
            float weight=smooth((sat+9)/16)*smooth((5-rim)/6);
            rgb=mixRGB(rgb,swatch,weight);
        }
        auto mend=[&](float dx,float dy,float width,float height,float tilt) {
            float a=dx+dy*tilt,b=dy-dx*tilt;
            float du=std::abs(a)-width,dv=std::abs(b)-height;
            float d=std::max(du,dv),s=du>dv?b:a;
            if(d>6)return;
            float wear=.82f*std::sin(.49f*s)+.52f*std::sin(1.63f*s);
            rgb=mixRGB(rgb,0x162c3e,.77f*smooth((5-d)/4));
            rgb=mixRGB(rgb,wardrobe::light(0x859fab,.96f+.11f*noise+.08f*crease),
                       smooth((1.6f-d+wear)*.65f));
            float stitch=std::abs(std::remainder(s+.25f*d,12.6f));
            float sewn=smooth((5.7f-std::abs(d))/1.6f)*smooth((2.2f-stitch)/1.4f);
            rgb=mixRGB(rgb,0xc6dce3,sewn);
        };
        mend(x+61,v-166,15,34,.14f);
        mend(x-26,v-239,15,39,-.06f);
        if(y>273)rgb=wardrobe::light(rgb,.67f);
        pixels[(classicHeight+y)*classicWidth+i]=rgb;
    }
}

auto Model::classicPose(const Rig& r) const {
    auto g=r.gait;
    P neck=local(r.chin,4-21*r.leanBack+g.weight*g.chest*1.13f);
    float rest=1-r.amount;
    float look=r.look+rest*(13.6f+std::sin(stageTime*1.18f)*1.6f);
    look-=g.weight*(std::clamp(r.yaw/30.f,-1.f,1.f)*(g.run?13.f:5.f)+.1f*g.turn);
    Rotation yaw(look),pitch(-r.nod*(33-25*g.weight-13*r.liftCase)),roll(.8f*r.tilt+rest);
    return [=](P p){return neck+roll.roll(pitch.pitch(yaw.yaw(p)));};
}

void Model::classicHead(const Rig& r) {
    auto pose=classicPose(r);
    auto g=r.gait;
    classicSmile=std::max(g.run?smooth(g.weight):0.f,playSmile);
    // Keep the welcoming smile in profile, then relax it before the
    // glove reaches her cheek. The release uses the resting portrait.
    if(familyPose)classicSmile*=1-familyPose->ease(855,865);
    P facing=turn.yaw(pose({0,0,1})-pose({0,0,0}));
    classicProfile=smooth((.84f-std::abs(facing.z))/.64f);
    classicLookUp=smooth((-facing.y-.07f)/.21f);
    constexpr float sx=.373f,sy=.354f;
    auto face=[&](float u,float v,float z) {
        return pose({(u-220)*sx,(v-351)*sy+1,z});
    };
    // Keep the 38 s portrait landmarks. In the 32.84 and 34.68 s views
    // the bridge curves out from a recessed root, then turns sharply
    // under the tip. Shape this ridge separately from the cheek arc.
    // Front is the depth at the midline before adding the relief.
    struct Slice {float v,left,right,axis,front,relief=0,widen=0,lift=0;};
    static constexpr Slice rows[]{
        {107,207,231,0,19},{127,151,287,0,32},{145,128,307,1,40},
        {161,116,319,1,44},{179,117,320,2,46.8f},{191,123,316,3,47.4f},
        {204,126,313,3,46.9f},{218,128,311,4,45.5f,.2f},{225,130,309,4,45.2f,.6f},
        {237,131,308,5,45.3f,1.5f},{247,132,307,5,45.1f,2.8f},
        {258,134,305,6,45.1f,4.6f},{267,136,303,8,45.1f,6.4f},
        {273,137,301,9,45,7.6f},{275,138,300,9,45,7.7f},
        {278,139,299,10,44.9f,6.7f},{283,140,298,10,44.7f,3.4f},
        {288,143,295,11,44.3f,1.2f},{292,146,292,12,44,1.2f},
        {301,152,286,14,43.4f,2.1f,1},{306,156,282,15,43,2.78f,1.5f},
        {309,159,279,16,42.7f,1.8f,2},{313,163,275,17,42.3f,2.05f,2.5f},
        {316,167,271,18,41.8f,1.6f,3,.3f},{322,174,265,19,40.25f,.8f,4,.8f},
        {326,179,261,20,39.8f,.4f,4,1.3f},{332,186,253,21,39.7f,.4f,5,2},
        {338,195,245,23,39.3f,.2f,6,2.5f},{343,202,238,25,38.35f,0,6,3},
        {347,208,232,27,36.9f,0,5,3.4f},{350,214,226,28,34.7f,0,3,4.1f},
        {351,220,220,29,29,0,0,4.6f}
    };
    // Keep the portrait contour through small idle turns. A downward
    // tilt during the hug also reduces facing.x, so keep its authored
    // jaw throughout contact and blend with the same pose on entry/exit.
    const float contact=familyPose?(meeting?meeting->pose:1.f):0.f;
    const float jawTurn=blend(smooth((std::abs(facing.x)-.16f)/.42f),1.f,contact);
    const float tucked=familyPose?smooth((facing.y-.07f)/.32f):0.f;
    auto cheek=[&](Slice h,float u,float x,float depth) {
        float offset=h.widen*x*blend(x*x,1.f,smooth((h.v-308)/24));
        float jaw=jawTurn*14*smooth((h.v-275)/70)*smooth((34-depth)/19);
        // With the chin tucked, the rising underside of the profile
        // cuts into the near cheek. Carry the cheek pad into the jaw
        // and taper it out before the centre of the chin.
        float pad=tucked*smooth((h.v-285)/45)*smooth((351-h.v)/14);
        offset+=8*x*pad;
        jaw-=pad*(.38f*jaw+2.f*x*x);
        // Both sides of the rim follow the original three-pixel lift
        // from just below the lip to the bottom of the 38 s portrait.
        float portraitLift=3.f*std::clamp((h.v-312)/39,0.f,1.f);
        float lift=blend(portraitLift,h.lift,jawTurn);
        return face(u+offset,h.v-lift-jaw,depth);
    };
    part(PixelArt::Face);
    surface<96>(int(std::size(rows)),classicVideo,[&](int j,float x,float z) {
        auto h=rows[j];
        float u=blend(h.left,h.right,(x+1)*.5f),v=h.v;
        float dx=u-220;
        auto dome=[](float a,float b){return std::max(0.f,1-a*a-b*b);};
        // Set the buttons into the orbit. The upper cheek comes forward
        // below the stitches, then recedes toward the corners of the lips.
        float fullness=.18f+.32f*smooth((204-v)/37)-.35f*smooth((v-265)/55);
        float depth=h.axis+(h.front-h.axis)*z*(1+fullness*(1-z));
        float eyeX=std::abs(dx)-50;
        float button=dome(eyeX/32,(v-223)/33);
        depth=blend(depth,36.25f-.187f*eyeX+1.2f*button,smooth(button*3.8f));
        float malar=dome((std::abs(dx)-48)/37,(v-266)/38);
        depth+=1.4f*malar*malar;
        float radius=blend(21.f,39.f,smooth((v-282)/16));
        float midline=dome(dx/radius,0);
        depth+=h.relief*midline*midline;
        depth+=1.25f*dome((std::abs(dx)-12)/9,(v-281)/8);
        float shadeJaw=smooth((v-284)/48)*smooth((.85f-z)/.79f);
        // Toward the chin the UV rows get narrower. Use physical depth
        // for the turning shadow so it cannot curl back up into a stripe.
        float under=classicProfile*(.51f*smooth((v-295)/46)*smooth((40-depth)/15)
                                    +.21f*smooth((v-341)/10));
        float bounce=classicProfile*.62f*smooth((depth-33)/7)*smooth((v-320)/10)*smooth((346-v)/8);
        float chin=smooth((v-319)/31);
        under+=tucked*(.115f*smooth((v-315)/35)+.10f*shadeJaw);
        return original(cheek(h,u,x,depth),u-.016f*dx,v-2*smooth((v-294)/51),
                        1.01f-.32f*shadeJaw-.14f*chin*z-under+bounce);
    },24);
    // The underside turns away from the light. Giving it its own
    // material keeps the portrait's cheek highlight off the jaw line.
    surface<32>(int(std::size(rows))-9,0xc49c9d,[&](int j,float x,float z) {
        auto h=rows[9+j];
        float u=blend(h.right,h.left,(1+x)*.5f);
        float dz=std::min(18.f,(351-h.v)*.88f);
        return Mapped{cheek(h,u,-x,h.axis-z*dz),0,0,.84f-.2f*z};
    },8);

    // Woven cap at the nape. The section of plait below the ear in the
    // 34 s view supplies the colour between the raised diagonal locks.
    part(PixelArt::Hair);
    lathe<56>({{-86,0,19,22},{-76,0,34,32},{-61,0,42,39},{-48,0,42,38},
               {-35,0,39,36},{-23,0,34,31},{-15,0,26,24},{-11,0,15,17},{-10,0,0,0}},
               classicVideo,[&](P p,float x,float z) {
        float phase=std::atan2(x,-z)+.012f*(p.y+42);
        float relief=1.2f*std::cos(16*phase);
        p.x+=x*relief;
        p.z+=z*relief-5;
        return original(pose(p),85+31*std::sin(3*phase),457+(p.y+86)*1.58f,.78f+.13f*x+.085f*relief);
    });
    for(float d:{-1.f,1.f}) {
        auto at=[&](float x,float y,float z){return pose({x*d,y,z});};
        // In the 32.84 s view three sweeps of plait project past the
        // forehead. Meet just left of centre and roll under the brim,
        // following the part in the portrait down to each side lock.
        for(int k=0;k<3;++k) {
            surface<16>(19,classicVideo,[&](int j,float a,float b) {
                float t=j/18.f;
                float x=blend(-9.f-1.4f*d,36*d,t);
                float sweep=1-(1-t)*(1-t);
                float h=blend(-76.f,-54.3f,sweep)-5.9f*k;
                h=std::max(h,-76.f+2.2f*sweep);
                float z=47+(3.3f+1.85f*k)*smooth(t/.31f)-.0165f*x*x;
                if(d<0)z+=2.1f*smooth((t+.1f)/.3f)*smooth((.78f-t)/.44f);
                float weight=smooth((t+.19f)/.28f)*smooth((1.12f-t)/.24f);
                float radius=weight*(3.6f+.18f*k);
                P p{x+.02f*x*radius*b,h-d*radius*a,z+radius*b};
                return original(pose(p),68+9*a*d+4*b+1.4f*k,458+107*t+6*k,
                                .77f+.19f*b+.08f*d*a-.03f*k);
            });
        }
        // Rolled outer ear and helix from the side crop.
        surface<20>(13,classicVideo,[&](int j,float x,float z) {
            float y=j/6.f-1,k=std::sqrt(std::max(0.f,1-y*y));
            float a=k*x;
            return original(at(40+5*z*k,-40+11.8f*y,-4+8.4f*a+3*y),
                            148-19*a,493+31*y,1);
        },10,true);
        // Three individually tapered locks pass in front of the ear.
        // The ends lag the stride. The roots stay on the skull.
        for(int k=0;k<3;++k) {
            float endY=k==0?15.f:k==1?8.f:-3.f;
            surface<12>(17,classicVideo,[&](int i,float x,float z){
                float t=i/16.f,t2=t*t;
                float wave=t2*(g.weight*(g.swing*2.3f+d)+.67f*std::sin(stageTime*2.3f+d));
                float radius=(5.08f-.19f*k)*(1-.39f*t2)*(.15f+.85f*smooth((1.01f-t)*9));
                float h=blend(-72.f,endY,t);
                float lateral=34+3.f*k-10*t2+2.7f*std::sin(3.4f*t);
                // The three locks sweep back past the cheek, opening a
                // gap from the lip to the ear during the toolbox lift.
                float swept=g.weight*(5+2.2f*g.trail)+9*r.liftCase;
                float forward=31-13*t-(8.6f-2*t)*k-t2*swept+1.6f*std::sin(4.8f*t);
                if(!k)forward-=2.3f*std::sin(.5f*tau*t);
                // Mirroring a strand must also preserve triangle winding.
                P p=at(lateral+radius*x*d+d*wave,h,forward+radius*z);
                // Stay inside the diagonal weave. The gaps between the
                // locks in the profile crop contain the cheek and ear.
                float braidU=(k==2?103.f:68.f)+4*t+9.5f*x*d-6.5f*z;
                return original(p,braidU,443+125*t+4*k,.89f+.13f*z-.08f*x*d);
            });
        }
    }

    // Hat crown, dark ribbon and a continuous two-sided straw brim.
    // The camera sees the underside in front and the weave on the back.
    part(PixelArt::Hat);
    lathe<56>({{-118,0,0,0},{-117,0,9,8},{-115,0,17,16},{-112,0,23,22},
               {-108,0,28,27},{-103,0,31,30},{-97,0,34,32},{-89,0,36,33},{-82,0,37,34}},
               classicVideo,[&](P p,float x,float z) {
        float t=(p.y+118)/36;
        float wave=.43f*std::sin(13*x+8*z)*smooth(7*t);
        p.y+=wave;
        return original(pose(p),217+2.25f*p.x,20+71*t,1+.08f*z-.07f*x);
    });
    part(PixelArt::Band);
    auto ribbon=[&](P p,float x,float z){
        p.y+=.8f*x*x+.45f*z;
        return Mapped{pose(p),0,0,.90f+.17f*z-.12f*x};
    };
    lathe<56>({{-97,0,34,32},{-96,0,35.6f,33.4f},{-93,0,36.7f,34.3f},
               {-84,0,38.4f,35.4f},{-82,0,38.4f,35.5f}},0x50373e,ribbon);
    lathe<56>({{-96,0,35.8f,33.7f},{-94.7f,0,36.4f,34.3f}},0x87605a,ribbon);
    part(PixelArt::Hat);
    auto brim=[](float x,float z,float t) {
        float a=std::atan2(x,z);
        float f=.55f*std::sin(7*a)+.52f*std::cos(17*a)+.42f*std::sin(28*a);
        float fringe=t*t*t*f;
        float y=-82+t*(18-22*z)-7*t*std::max(0.f,z*z*z);
        return P{x*(36+43*t+2.3f*fringe),y+2.f*fringe,z*(34+37*t+fringe)};
    };
    // Duplicate the rim vertices so no triangle interpolates from the
    // upper weave across unrelated atlas rows to the dark underside.
    for(int sideIndex=0;sideIndex<2;++sideIndex)
    surface<96>(5,classicVideo,[&](int j,float x,float z){
        float t=sideIndex?1-j*.25f:j*.25f;
        P p=brim(x,z,t);
        if(sideIndex) {
            p.y+=2.1f*(1-t);
            float v=blend(132.f,106.f,t)+70*x*x*t;
            return original(pose(p),221+2.22f*p.x,v,.92f-.25f*(1-t));
        }
        return original(pose(p),336+x*(64+25*t),492+std::abs(z)*(18+13*t));
    },96,true);
    for(int j=0;j<96;++j) {
        float a=tau*j/96,b=a+tau/96;
        P p=brim(std::sin(a),std::cos(a),1),q=brim(std::sin(b),std::cos(b),1);
        float loose=j%13==0?4.2f:float((j*7)%5)*.86f;
        auto tip=[&](P base,float k) {
            return pose({base.x*(1+k*.012f),base.y+1.15f+.68f*k,base.z*(1+k*.014f)});
        };
        unsigned c=j%3==0?0xddba87:0xffe9b6;
        facet(pose(p),pose(q),tip(p,loose),c);
        facet(tip(p,loose),pose(q),tip(q,.9f),0xdabc8c);
        if(j%7==1)thread(tip(p,0),tip(q,3),.8f,0xffefbd);
        if(j%2==0) {
            P inner=brim(std::sin(a),std::cos(a),.84f);
            inner.y+=1.3f;
            facet(tip(p,loose),tip(q,.9f),pose(inner),j%4?0x78583f:0x936c49);
        }
        if(j%3==0)thread(tip(p,.6f),pose(brim(std::sin(a),std::cos(a),.76f)),.49f,0x6e5342);
    }
    for(float d:{-1.f,1.f}) {
        thread(pose({d*1.5f,-117,3}),pose({d*3,-120,3}),.68f,0xffefb4);
        thread(pose({d*29,-105,1}),pose({d*31,-109,2}),.65f,0xe1c18b);
    }
}

template<class Top> void Model::classicShirt(Top top,const Rig& r) {
    auto pose=classicPose(r);
    part(PixelArt::Skin);
    // Fade the head rotation into the two shoulders along the exposed
    // neck. The open collar ends at the stitched edge of the bib.
    surface<32>(10,classicVideo,[&](int i,float x,float z) {
        constexpr float heights[]{92,100,106,109,112,116,121,126,134,143};
        constexpr float radii[]{11,10,9.5f,9.2f,9.1f,9.2f,10,12,16,18};
        float y=heights[i],w=radii[i],t=smooth((y-97)/28);
        P head=pose({x*w,y-110.25f,1+w*z});
        P body=top({95+x*w,y,3+w*z});
        // A short contact shadow follows the jaw as it turns and fades
        // before the open collar. Keep the back of the neck unshaded.
        float shadow=.56f*smooth((116-y)/7)*smooth((z+.4f)/.9f);
        return original(head+(body-head)*t,223+16*x,359+36*smooth((y-108)/24),.76f+.25f*t-shadow);
    });
    part(PixelArt::Shirt);
    lathe<40>({{112,95,12,11},{120,95,21,15},{126,95,31,16},{132,95,37,17},
               {141,95,38,18},{155,95,35,21},{170,95,30,20},{181,95,28,19},
               {192,95,28,20},{203,95,31,21},{212,95,31,21}},0xeaf2fa,
              [&](P p,float x,float z) {
        float fold=std::sin(12*x+6*z+p.y*.23f)*smooth((p.y-162)/31);
        float opening=std::max(0.f,z)*smooth((.87f-std::abs(x))/.7f);
        p.y+=opening*std::max(0.f,140-p.y);
        p.z+=z*fold;
        return Mapped{top(p),0,0,.94f-.06f*x+.08f*fold};
    });
    for(float d:{-1.f,1.f}) {
        auto at=[&](float x,float y,float z){return top({95+d*x,y,z});};
        // Back tie, front straps and the brushed metal slider.
        P knot=at(0,120,-16);
        capsule(knot,at(14,116,-8),2.16f,2.3f,teal);
        capsule(knot,at(4,126,-18),2.8f,1.7f,0x577e82);
        capsule(at(0,194,-22),at(6,190,-24),1.5f,2.4f,teal);
        capsule(at(6,190,-24),at(2,198,-22),2.1f,1.2f,teal);
        thread(at(0,194,-24),at(3,201,-25),1.08f,0x6b9eaa);
        capsule(at(14,116,-8),at(20,124,11),2.4f,2.1f,teal);
        P root=at(12,108,-2),peak=at(11,120,13),tip=at(0,141,21);
        P fold=at(19,127,16),edge=at(21,119,4);
        facet(root,peak,fold,0xf9fbff);
        facet(root,fold,edge,0xeeeff7);
        facet(peak,fold,tip,0xe1ebf6);
        facet(at(8,126,17),tip,at(15,140,20),0xf3f8ff);
        thread(peak,fold,.58f,0x8c9bac);
        thread(peak,tip,.47f,0x8799ae);
        capsule(at(20,124,11),at(18,142,23),2.15f,2.47f,teal);
        thread(at(20,125,14),at(16.6f,141,24),.57f,0x92bcc3);
        for(float w:{-1.f,1.f}) {
            thread(at(19+3*w,129,17),at(19+3*w,135,21),.74f,steel);
            thread(at(16,132+3*w,19+w*2),at(22,132+3*w,19+w*2),.8f,steel);
        }
    }

    // The New panel at 13.15 s contains the hand-sewn X, square and
    // circle label, narrow topstitching and the small armhole repair.
    part(PixelArt::Apron);
    lathe<44>({{140,95,21,5,16},{144,95,22,7,16},{155,95,24,11,16},
               {164,95,25,12,15},{171,95,24,13,13},{182,95,25,17,7},
               {193,95,28,22,3},{201,95,31,23,2},{210,95,32,24}},classicVideo,
              [&](P p,float x,float z) {
        float t=(p.y-140)/70;
        float v=705+std::min(87.f,t*113);
        float u=222+36*x-4*t;
        p.z+=.68f*std::sin(10*x+8*t)*smooth(t);
        return original(top(p),u,v,.83f+.25f*z-.12f*x);
    });
    for(int i=-6;i<6;++i) {
        auto edge=[&](float x){return top({95+21*x,140,16+5*std::sqrt(std::max(0.f,1-x*x))});};
        thread(edge(i/6.f),edge((i+1)/6.f),1,0x273e4a);
    }
}
