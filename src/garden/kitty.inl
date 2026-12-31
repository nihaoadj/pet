// From the two Gardener videos. All coordinates refer to the native
// 320-wide swatches in tools/kitty_atlas.ps1, before any illumination.
namespace confection {
constexpr int label=320,bow=752,plaits=968,sailor=1288,companion=1498;
constexpr unsigned sugar=0xfffbff,lace=0xfff1f9,candy=0xfa8fb5,blush=0xffcee0,
    berry=0xc2517f,trim=0x8b355d,blue=0x879fdd,navy=0x47507b,
    biscuit=0x986047,caramel=0xce936b,gilt=0xffda78,plum=0x452338;
inline Mapped sample(P p,float u,float v,float light=1) {
    return {p,texX+u,texY+v,light};
}
}

void Model::prepareKittyMap(std::vector<unsigned>& map) {
    using namespace confection;
    const auto src=map;
    for(int j=0;j<kittyHeight;++j)for(int i=0;i<kittyWidth;++i) {
        unsigned pos=j*kittyWidth+i;
        unsigned c=src[pos];
        float x=i-160.f,y=float(j);
        // Balance the blue skylight of the snowy stage against the pink
        // wardrobe shot. The eyes keep the cold enamel from the close-up.
        float gain=j<bow?1.36f:j<plaits?1.19f:j<sailor?1.14f:j<companion?1.56f:1.f;
        bool curl=i<24 && j>=label && j<label+108;
        if(curl){
            // Keep a clean copy of the left side lock before extending
            // the skin below it. The far UV gutter is outside the bodice.
            c=src[(183+j-label)*kittyWidth+65+i];
            gain=1.11f;
        }
        float warmth=j<companion?1.f:0.f;
        auto ch=[&](int shift,float correction) {
            float center=126.f;
            float channel=((c>>shift)&255)*gain;
            return unsigned(std::clamp(center+1.1f*(channel-center)+correction*warmth,0.f,255.f))<<shift;
        };
        if(j<label) {
            float ax=std::abs(x);
            c=src[pos]&0xffffff;
            // The left stitch slopes down to the right in the 13.30 s
            // portrait. Mirror its local coordinates for the other eye.
            float u=ax-43.8f,v=y-204.8f;
            float r=std::sqrt(u*u+v*v);
            if(r<25) {
                float a=.907f*u-.421f*v,b=.421f*u+.907f*v;
                float seam=std::min(std::abs(a),std::abs(b));
                unsigned field=mixRGB(0x5162ac,0x171942,smooth((v+20)/38));
                field=mixRGB(field,c,.43f);
                float end=smooth((13.6f-r)/2.3f);
                field=mixRGB(field,0x101334,smooth((4.4f-seam)/1.7f)*smooth((16-r)/2.5f)*.88f);
                field=mixRGB(field,0xf2f8ff,smooth((3.47f-seam)/1.6f)*end);
                field=mixRGB(field,0xffffff,smooth((2.02f-std::abs(b+.55f))/1.2f)*end);
                float rim=smooth((r-17)/1.7f)*smooth((22.9f-r)/1.9f);
                field=mixRGB(field,mixRGB(0xfffaff,0x9297ce,smooth((v+20)/28)),rim*.96f);
                c=mixRGB(c,field,.8f*smooth((24-r)/1.8f));
            }
            // Follow the actual hairline and jaw in the 320px swatch.
            // Continue real neighbouring skin texels through the rim.
            // The broader profile gradient only starts beyond the rim.
            if(y>=168 && y<320) {
                float bound=73.f+.06f*std::clamp(y-210,0.f,30.f)
                    -.53f*std::max(0.f,y-241)-.38f*std::max(0.f,y-268)
                    -.54f*std::max(0.f,y-286)-1.35f*std::max(0.f,y-299);
                bound=std::max(5.f,bound);
                if(ax>bound-5) {
                    int inner=std::max(2,int(bound)-5);
                    int ii=x<0?160-inner:160+inner;
                    int row=std::min(j,302);
                    auto texel=[&](int dy){return src[(row+dy)*kittyWidth+ii]&0xffffff;};
                    unsigned edge=mixRGB(texel(0),mixRGB(texel(-2),texel(2),.5f),.54f);
                    float under=smooth((y-282)/24);
                    unsigned side=mixRGB(mixRGB(0xc8939e,0xe1b0b8,smooth((ax-69)/12)),0xc3939f,under);
                    float cheek=smooth((ax-bound+4)/13);
                    // Avoid smearing the eyeliner and the cheek trinkets
                    // towards the ears as the far eye disappears.
                    cheek=blend(cheek,1.f,smooth((260-y)/22)*smooth((ax-bound+4)/7));
                    c=mixRGB(c,mixRGB(edge,side,cheek),smooth((ax-bound+5)/5));
                }
            }
            // Restore the original warm stage palette. The button
            // enamel has a separate response to preserve the cool blue.
            float eye=1-smooth((u*u+v*v-399)/188);
            float brow=smooth((166-y)/39);
            float cr=float((c>>16)&255),cg=float((c>>8)&255),cb=float(c&255);
            auto scale=[](float value){return unsigned(std::clamp(value+.5f,0.f,255.f));};
            float tint=1-.047f*smooth((y-271)/25);
            c=scale(blend((1.23f*cr-9+9*brow)*tint,cr+3,eye))<<16 |
              scale(blend((1.26f*cg-15+10*brow)*tint,cg+4,eye))<<8 |
              scale(blend((1.23f*cb-36-6*brow)*tint,cb+3,eye));
        } else if(curl || (j>=plaits && j<sailor)) {
            c=ch(16,16)|ch(8,6)|ch(0,-26);
        } else c=ch(16,13)|ch(8,6)|ch(0,-12);
        map[pos]=c;
    }
    // The narrow margin to the left of the portrait is unused. Store a
    // yarn ramp here once. U is the light on the curved fibre, V is
    // distance along the twisted cord. No extra texture or frame cache.
    for(int y=0;y<184;++y)for(int x=0;x<48;++x) {
        float u=x/47.f,cycle=tau*y/16;
        float high=smooth((u-.52f)/.47f);
        float crease=smooth((std::cos(cycle)-.22f)/.77f);
        float silk=smooth((std::cos(cycle-1.26f)-.32f)/.68f);
        unsigned dye=mixRGB(0x6a3d2e,0xcc9b78,smooth(u/.72f));
        dye=mixRGB(dye,0xffdfb7,high);
        dye=mixRGB(dye,0x6d3821,crease*(.085f+.1f*u));
        map[y*kittyWidth+x]=mixRGB(dye,0xfff5d3,silk*u*.22f);
    }
}

// A satin bow has a pleated, bell-shaped loop on each side. Orient all
// pieces in the local plane of the headband, bodice or skirt fold.
void Model::ribbon(P c,P right,P down,float span,unsigned fabric,unsigned light,bool tails) {
    P normal=right.cross(down).normal();
    auto at=[&](float x,float y,float z){return c+(right*x+down*y+normal*z)*span;};
    for(float s:{-1.f,1.f}) {
        surface<12>(7,fabric,[&](int i,float y,float z){
            constexpr float width[]{.05f,.20f,.55f,.85f,.96f,1,.94f};
            constexpr float arc[]{.13f,.21f,.34f,.47f,.42f,.28f,0};
            float u=width[i];
            float fold=.054f*(1-u)*std::cos(7*y);
            return Mapped{at(s*u,-.08f*u+y*arc[i],.09f*u+z*arc[i]*.59f+fold),0,0,
                          .93f+.17f*z-.14f*y+fold*3-.13f*s};
        },12,true);
        thread(at(s*.2f,-.1f,.115f),at(s*.8f,-.27f,.31f),span*.037f,light);
        if(tails) {
            P a=at(.08f*s,.03f,-.12f),b=at(s*.36f,.08f,-.09f);
            P l=at(.15f*s,1.05f,.04f),m=at(.4f*s,.86f,.14f),h=at(.67f*s,.98f,.05f);
            facet(a,b,m,fabric,.88f);
            facet(a,m,l,fabric);
            facet(m,b,h,fabric,.77f);
            thread(b,h,span*.046f,light);
        }
    }
    oval(c+normal*(.10f*span),P{.26f,.235f,.23f}*span,fabric);
}

auto Model::kittyPose(const Rig& r) const {
    float travel=r.gait.weight;
    P base=local(r.chin,4-19*r.leanBack+travel*r.gait.chest*1.12f);
    float glance=entryAge<0?1:1-welcome::weight(entryAge);
    float yaw=r.look+(1-r.amount)*glance*(9.7f+1.4f*std::sin(stageTime*1.62f));
    yaw-=travel*(.14f*r.gait.turn+9*std::clamp(r.yaw/28.f,-1.f,1.f));
    // The atlas joint lies under the ears, behind the mandible. Nodding
    // moves the chin in an arc rather than pivoting the skull on its tip.
    Rotation swivel(yaw),pitch(-r.nod*(28-21*travel-12*r.liftCase)),roll(r.tilt-.74f*(1-r.amount)*glance);
    const P joint{0,-20,-3};
    return [=](P p){return base+joint+roll.roll(swivel.yaw(pitch.pitch(p-joint)));};
}

void Model::kittyHead(const Rig& r) {
    using namespace confection;
    auto at=kittyPose(r);
    part(PixelArt::Face);
    // Frontal landmarks from the 13.30 s close-up. The 9.46 s profile
    // determines the setback from the nose to the lips, chin and throat.
    struct Section {float v,half,axis,depth,back,bridge=0;};
    constexpr Section rows[]{
        {99,54,1,27,29},{125,71,0,32,35},{149,76,0,34,36},
        {165,76,1,38,36},{177,75,2,37.3f,36},{187,75,2,36.4f,36},
        {196,75,3,34.8f,35,.5f},{205,75,3,33.6f,35,.3f},{217,75,3,33,35,.64f},
        {226,76,2.5f,34,34,1},{232,76,2.5f,34.3f,33,1.31f},{238,76,2.5f,34.7f,32,2.04f},
        {242,75,3,34.8f,32,2.7f},{246,74,3,35,31,3.65f},
        {249,73,3.5f,34.7f,31,4.26f},{251,72,4,34.2f,30,4.26f},
        {253,72,4,34.1f,30,3.28f},{255,71,4.5f,33,30,1.81f},
        {258,69,4.5f,32.3f,30,.85f},{262,67,5,31.3f,29,.55f},{267,64,6,30.35f,28},
        {271,62,6,29.6f,27},{274,60,6,29.2f,27},{277,58,7,28,26},{284,51,9,25.4f,25},
        {291,42,12,21.45f,24},{296,35,15,17.65f,22},{300,29,17,14.4f,19},
        {303,22,19,10.9f,16},{305,16,21,7.6f,13},{306.5f,10,22,4.85f,7},
        {307.8f,6,23,2.45f,4},{308,0,24,0,0}};
    float smile=entryAge<0?.58f*r.shine:welcome::weight(entryAge)*
        (welcome::pulse(entryAge,1.62f,2.1f)-welcome::pulse(entryAge,3.03f,3.68f)
        +.83f*welcome::pulse(entryAge,3.7f,4.31f));
    // One closed surface from the mouth around the angle of the jaw to
    // the nape. The rear of each ring rises towards the ear. Keep the
    // portrait UVs on the front and continue the cheek tones around it.
    float front=std::abs(turn.yaw(at({0,0,1})-at({})).z);
    kittyProfile=smooth((.961f-front)/.71f);
    surface<80>(int(std::size(rows)),kittySkin,[&](int j,float x,float z){
        auto q=rows[j];
        float u=x*q.half,v=q.v,ax=std::abs(u);
        auto bell=[](float a,float b){float t=std::max(0.f,1-a*a-b*b);return t*t;};
        float d=q.axis+(z<0?q.back:q.depth)*z*(1+.32f*(1-std::abs(z)));
        if(z>0) {
            float socket=bell((ax-44)/35,(v-205)/31);
            d=blend(d,27.6f-.123f*(ax-44),smooth(3.45f*socket));
            d+=q.bridge*bell(u/16,0)
                +1.21f*bell(u/23,(v-267)/6)+1.16f*bell(u/20,(v-276)/6)
                +2.04f*bell((ax-41)/25,(v-245)/24);
        }
        float rear=std::max(0.f,24-d);
        float lift=rear*(.049f+.161f*smooth(rear/41))*smooth((v-250)/57);
        float edge=smooth((.29f-z)/.45f);
        float sideU=blend(u,std::copysign(90.f,x),edge);
        // Lift the corners and cheeks together and relax the lower lip.
        // Keep the embroidery on the moving cheek, away from the lens.
        float grin=smile*smooth((z-.48f)/.4f);
        float corner=bell((ax-20)/17,(v-268)/17);
        float cheek=bell((ax-43)/21,(v-249)/20);
        float lip=bell(u/19,(v-277)/14);
        float dy=grin*(1.4f*lip-1.55f*corner-.81f*cheek);
        float dx=grin*corner*u*.05f;
        return sample(at({u*.408f+dx,(v-306)*.408f-lift+dy,d+.81f*grin*cheek}),
                      160+sideU,v-.78f*std::max(0.f,v-301),d);
    });
    for(float s:{-1.f,1.f}) {
        // A rolled silver rim, a recessed enamel centre and a button
        // edge visible in profile. All rings share the same stitch UVs.
        constexpr float radius[]{0,8,15.5f,18.7f,20.4f,22.4f,22.6f,20};
        constexpr float relief[]{2.25f,2.1f,1.72f,2.18f,2.55f,1.73f,-.8f,-4.4f};
        auto button=[&](float x,float y,float z){
            return at({s*17.87f+x*.408f,(y-101.2f)*.408f,29.16f-.103f*x*s+z});
        };
        surface<32>(int(std::size(radius)),kittyFabric,[&](int j,float x,float z) {
            float u=x*radius[j],v=z*radius[j];
            return sample(button(u,v,relief[j]),160+s*43.8f+u,204.8f+v,
                          1.025f-.25f*smooth((j-4.f)/2));
        },32,true);
        for(int j=0;j<3;++j) {
            float a=.14f+.26f*j;
            auto lash=[&](float d,float z){return button(s*d*std::cos(a),d*std::sin(a),z);};
            thread(lash(20,1.6f),lash(24,.3f),.88f,0xb5b9db);
            float y=j*6.f-1;
            float x=s*std::sqrt(22.8f*22.8f-y*y);
            thread(button(x,y,1),button(x,y,-4.9f),.89f,0xd3d2ed);
        }
        // Recessed concha, raised helix and a rounded lobe. The local
        // normal tilts towards the face below the last band diamond.
        auto ear=[&](float y,float z,float depth){
            return at({s*(33.5f+depth-.18f*z),-41.2f+y,-9.5f+z+.19f*y+.18f*depth});
        };
        surface<24>(10,0xf9bdba,[&](int j,float x,float z){
            constexpr float radius[]{0,.25f,.44f,.57f,.68f,.8f,.93f,1,.85f,0};
            constexpr float depth[]{.9f,1.5f,2.7f,3.8f,4.9f,5,4.3f,2.3f,-1,-6};
            constexpr float lum[]{.75f,.8f,.86f,.93f,.98f,.99f,.97f,.95f,.92f,.91f};
            float y=11.4f*x*radius[j],w=8.2f*(1-.18f*x);
            return Mapped{ear(y,s*z*w*radius[j],depth[j]),0,0,lum[j]-.07f*x};
        },24,true);
        capsule(ear(-2.4f,1.4f,2.7f),ear(3.3f,2,3.35f),1.53f,1.76f,0xf0a8a8);
    }
    kittyHair(r);
}

#include "kitty_hair.inl"
#include "kitty_dress.inl"
#include "kitty_toy.inl"
