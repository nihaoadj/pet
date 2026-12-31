// Coordinates are relative to the 320-wide swatches in tools/kitty_atlas.ps1.
// The 6.38 s portrait and 10 s front/back view share a warm key light.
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
        if(j<label) {
            // Register the 6.38s portrait to the socket centres. Keep the
            // gradient across the bridge, not a uniform tint over the face.
            float ax=std::abs(x),u=ax-43.8f,v=y-204.8f;
            float r=std::sqrt(u*u+v*v);
            if(y>143) {
                float mx=158.35f+x*1.009f,my=206.8f+v*.97f+x*.016f;
                float limit=71-.07f*std::max(0.f,y-226)-.52f*std::max(0.f,y-243)
                            -.38f*std::max(0.f,y-268)-.69f*std::max(0.f,y-289);
                limit=std::max(4.f,limit);
                // Fill the UV gutter with a soft reflected pink before it
                // wraps to the ear. Never extrude the curls or the brooches.
                float edge=smooth((ax-limit+14)/18);
                float lower=smooth((y-242)/54);
                float contour=lower*smooth((ax-10)/25);
                // The portrait is turned a few degrees. Pull in the far
                // cheek before the photographed jaw reaches the face UVs.
                mx-=(.18f*x+4.8f)*contour+2.8f*lower;
                mx=std::clamp(mx,158.35f-limit,158.35f+limit);
                int ix=int(mx),iy=int(my);
                auto row=[&](int yy){
                    auto p=&src[yy*kittyWidth+ix];
                    return mixRGB(p[0],p[1],mx-ix);
                };
                c=mixRGB(row(iy),row(iy+1),my-iy);
                float cheek=smooth((y-199)/42)*(1-smooth((y-250)/47));
                unsigned edgeColor=mixRGB(0xc48991,0xf3b3a6,cheek);
                c=mixRGB(c,edgeColor,edge);
                float jaw=smooth((y-251)/30)*smooth((ax-7)/27);
                unsigned warm=mixRGB(0xf2c7be,0xc78484,smooth((ax-16+lower*11)/37));
                c=mixRGB(c,warm,.79f*jaw);
                // A narrow reflected shadow separates the curved underside
                // of the chin from the neck even against a pale background.
                c=mixRGB(c,0xb56b69,.29f*smooth((y-296)/6));
                c=mixRGB(c,0xfd9793,.10f*cheek*smooth((ax-15)/33));
                c=mixRGB(c,0xffe5d0,.083f*smooth((y-178)/37));
                // The lash marks and cheek decorations are separate meshes.
                float patch=smooth((y-224)/8)*(1-smooth((y-244)/7))*smooth((ax-22)/10);
                c=mixRGB(c,mixRGB(0xffdfcf,0xe6908c,smooth((ax-20)/40)),.84f*patch);
                c=mixRGB(c,0x9b5053,.34f*smooth((ax-55)/14)*smooth((260-y)/19));
                // Only the roots touch the temples. The jaw falls away
                // below the pins and catches reflected light on its edge.
                float shade=smooth((ax-51)/20)*smooth((y-199)/28)*(1-smooth((y-233)/21));
                c=mixRGB(c,0x914d4a,.30f*shade);
                float lip=smooth((y-258)/9)*(1-smooth((y-276)/6))*(1-smooth((ax-13)/13));
                c=mixRGB(c,0xc22b4a,.30f*lip*smooth((float((c>>16)&255)-float((c>>8)&255)-48)/41));
                float nose=smooth((y-241)/9)*(1-smooth((y-253)/4))*(1-smooth((ax-3)/9));
                c=mixRGB(c,0xb4585b,.34f*nose);
            }
            if(r<25.5f) {
                // Navy enamel, four recessed holes and ivory yarn. Each
                // stitch runs at the opposite angle on the other button.
                float a=.907f*u-.421f*v,b=.421f*u+.907f*v;
                float seam=std::min(std::abs(a),std::abs(b));
                float outer=std::max(std::abs(a),std::abs(b));
                float shine=smooth((17-r)/5)*smooth((-v+7)/19);
                unsigned field=mixRGB(0x191633,0x474477,shine);
                field=mixRGB(field,0x7378a3,.48f*smooth((r-13)/5));
                field=mixRGB(field,0x070c25,smooth((5.2f-seam)/2)*smooth((16-r)/2));
                float end=smooth((13.7f-outer)/2.4f);
                field=mixRGB(field,0xadb4ce,smooth((3.2f-seam)/1.5f)*end);
                field=mixRGB(field,0xfffaff,smooth((2.36f-seam)/1.31f)*end);
                unsigned rim=mixRGB(0xe6d5d5,0x716e84,smooth((v+.35f*u+19)/29));
                field=mixRGB(field,rim,smooth((r-17.1f)/1.9f));
                field=mixRGB(field,0x512b48,smooth((r-20.8f)/2.5f));
                c=mixRGB(c,field,smooth((25.5f-r)/2.7f));
            }
        }
        // Only the shadowed scalp shows between the sculpted braids.
        if(j>=plaits && j<sailor)c=mixRGB(c,0x5c3229,.68f);
        map[pos]=c;
    }
    // The narrow margin to the left of the portrait is unused. Store a
    // yarn ramp here once. U is the light on the curved fibre, V is
    // distance along the twisted cord. No extra texture or frame cache.
    for(int y=0;y<184;++y)for(int x=0;x<48;++x) {
        float u=x/47.f,cycle=tau*y/16;
        float high=smooth((u-.52f)/.47f);
        float crease=smooth((std::cos(cycle)-.58f)/.42f);
        float silk=smooth((std::cos(cycle-1.26f)-.32f)/.68f);
        unsigned dye=mixRGB(0x643839,0xc38c72,smooth(u/.72f));
        dye=mixRGB(dye,0xf0ccb1,high);
        dye=mixRGB(dye,0x663124,crease*(.12f+.126f*u));
        map[y*kittyWidth+x]=mixRGB(dye,0xfbf3dd,silk*u*.25f);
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
    // 6.38 s frontal landmarks, with the 53 s seated profile for depth.
    struct Section {float v,half,axis,depth,back,bridge=0;};
    // The 10 s portrait stays full beside the mouth, then rounds
    // underneath it. Keep the bridge and lip depths of the 53 s profile.
    constexpr Section rows[]{
        {99,54,1,27,29},{125,71,0,32,35},{149,76,0,34,36},
        {165,76,1,38,36},{177,75,2,37.3f,36},{187,75,2,36.4f,36},
        {196,75,3,34.8f,35,.5f},{205,75,3,33.6f,35,.3f},{217,75,3,33,35,1.27f},
        {226,74.5f,2.5f,34,34,2.68f},{232,73.6f,2.5f,34.3f,33,4.19f},{238,71.8f,2.5f,34.7f,32,6.28f},
        {242,70.6f,3,34.8f,32,7.7f},{244,70,3,34.9f,32,8.52f},{246,69.4f,3,35,31,8.42f},
        {249,68.4f,3.5f,34.7f,31,6.52f},{251,67.7f,4,34.2f,30,5.12f},
        {253,67,4,34.1f,30,3.77f},{255,66.2f,4.5f,33,30,2.66f},
        {258,65,4.5f,32.3f,30,.85f},{262,63.1f,5,31.3f,29,.55f},{267,60.3f,6,30.35f,28},
        {271,57.6f,6,29.6f,27},{274,55.2f,6,29.2f,27},{277,52.5f,7,28,26},{284,45.1f,9,25.4f,25},
        {291,35.8f,12,21.45f,24},{295,29.6f,15,17.65f,22},{298,24.2f,17,14.4f,19},
        {301,17.7f,19,10.9f,16},{303,12.4f,21,7.6f,13},{304,8.6f,22,4.85f,7},
        {304.6f,4.5f,23,2.45f,4},{304.9f,0,24,0,0}};
    float smile=entryAge<0?.58f*r.shine:welcome::delight(entryAge);
    // One closed surface from the mouth around the angle of the jaw to
    // the nape. The rear of each ring rises towards the ear. Keep the
    // portrait UVs on the front and continue the cheek tones around it.
    float front=std::abs(turn.yaw(at({0,0,1})-at({})).z);
    kittyProfile=smooth((.961f-front)/.71f);
    surface<64,false>(int(std::size(rows)),kittySkin,[&](int j,float x,float z){
        auto q=rows[j];
        float u=x*q.half,v=q.v,ax=std::abs(u);
        auto bell=[](float a,float b){float t=std::max(0.f,1-a*a-b*b);return t*t;};
        float d=q.axis+(z<0?q.back:q.depth)*z*(1+.32f*(1-std::abs(z)));
        if(z>0) {
            float socket=bell((ax-44)/35,(v-205)/31);
            d=blend(d,27.6f-.123f*(ax-44),smooth(3.45f*socket));
            d+=q.bridge*bell(u/17,0)
                +1.21f*bell(u/23,(v-267)/6)+1.16f*bell(u/20,(v-276)/6)
                +2.64f*bell((ax-41)/27,(v-245)/24);
        }
        float rear=std::max(0.f,24-d);
        float lift=rear*(.14f+.29f*smooth(rear/35))*smooth((v-240)/55)
                   +1.13f*smooth((v-279)/26);
        float edge=smooth((.29f-z)/.45f);
        float sideU=blend(u,std::copysign(90.f,x),edge);
        // Lift the corners and cheeks together and relax the lower lip.
        // Keep the embroidery on the moving cheek, away from the lens.
        float grin=smile*smooth((z-.48f)/.4f);
        float corner=bell((ax-20)/17,(v-268)/17);
        float cheek=bell((ax-43)/21,(v-249)/20);
        float lip=bell(u/19,(v-277)/14);
        float dy=grin*(1.24f*lip-1.21f*corner-.81f*cheek);
        float dx=grin*corner*u*.05f;
        return sample(at({u*.408f+dx,(v-306)*.408f-lift+dy,d+.81f*grin*cheek}),
                      160+sideU,v-.78f*std::max(0.f,v-301),d);
    });
    float blink=welcome::blink(entryAge);
    for(float s:{-1.f,1.f}) {
        // A rolled silver rim, a recessed enamel centre and a button
        // edge visible in profile. All rings share the same stitch UVs.
        constexpr float radius[]{0,8,15.5f,18.7f,20.4f,22.4f,22.6f,20};
        constexpr float relief[]{1.68f,1.49f,1.24f,1.92f,2.48f,1.42f,-.8f,-4.4f};
        auto button=[&](float x,float y,float z){
            return at({s*17.87f+x*.408f,(y*(1-.48f*blink)-101.2f)*.408f,29.16f-.103f*x*s+z});
        };
        // Keep the white stitch visible through the last downsampling
        // pass at desktop size, leaving the metal rim untouched.
        float boost=smooth((252.f-pixel->displaySize)/84.f);
        surface<32>(int(std::size(radius)),kittyFabric,[&](int j,float x,float z) {
            float u=x*radius[j],v=z*radius[j];
            float uv=1-boost*(j==1?.396f:j==2?.097f:0);
            return sample(button(u,v,relief[j]),160+s*43.8f+u*uv,204.8f+v*uv,
                          1.025f-.25f*smooth((j-4.f)/2));
        },32,true);
        for(int j=0;j<3;++j) {
            float a=.14f+.26f*j;
            auto lash=[&](float d,float z){return button(s*d*std::cos(a),d*std::sin(a),z);};
            thread(lash(20,1.6f),lash(25,.3f),.92f,0xa098b2);
            float y=j*6.f-1;
            float x=s*std::sqrt(22.8f*22.8f-y*y);
            thread(button(x,y,1),button(x,y,-4.9f),.84f,0xbeb5cc);
        }
        // Tiny asymmetric cheek pins, set into the cheekbone instead of
        // being painted on the UV gutter. Follow the smile and head turn.
        auto pin=[&](float x,float y,float z){
            float u=x/.408f/74;
            float q=std::sqrt(1-u*u);
            float depth=2.5f+34.5f*q*(1+.32f*(1-q));
            float lift=std::max(0.f,1-(x-16)*(x-16)/115);
            return at({s*x,y-.55f*smile,depth+z+lift*(1.3f+.6f*smile)});
        };
        auto gem=[&](float x,float y,float size,unsigned dye){
            oval(pin(x,y,1.2f),{size,size,size},dye);
            oval(pin(x-.31f,y-.46f,1.2f+size),{.49f,.45f,.42f},0xfff9ef);
        };
        gem(s<0?24.3f:13.2f,-29.1f,s<0?2.02f:1.23f,0xc32b50);
        if(s<0)gem(21,-27.7f,1.05f,0xfff5de);
        else gem(25.2f,-30.8f,1.54f,0xe0385f);
        float x=s<0?15.8f:19.2f;
        P center=pin(x,-27.5f,1.98f);
        P guide=(pin(x+1,-27.62f,1.98f)-center).normal()*s;
        P down=(pin(x+.12f,-26.5f,1.98f)-center).normal();
        ribbon(center,guide,down,s<0?4.34f:4.59f,s<0?0xb32243:0xaaaaba,s<0?0xff8d9b:0xfff7ed,false);
        oval(center+guide.cross(down)*1.06f,{1.19f,1.67f,1.05f},s<0?0xd14660:0xfff4ed);
        // The ear sits below the last diamond. Its bowl opens forward,
        // with a continuous raised rim that softens into the lobe.
        auto ear=[&](float y,float z,float depth){
            return at({s*(35.7f+depth-.54f*z),-30.3f+y,-8.7f+z+.30f*y+.41f*depth});
        };
        surface<28,false>(12,0xf5b4b4,[&](int j,float x,float z){
            constexpr float radius[]{0,.17f,.3f,.41f,.5f,.59f,.67f,.79f,.91f,1,.82f,0};
            constexpr float depth[]{.1f,.18f,.74f,1.6f,2.3f,2.8f,3.6f,4.49f,4.41f,2,-1,-8.4f};
            constexpr float lum[]{.63f,.66f,.71f,.77f,.8f,.82f,.94f,1,1,.83f,.74f,.73f};
            float r=radius[j],y=x*r,h=s*z*r;
            float bowl=(1-smooth((y-.06f)/.49f))*(1-.9f*smooth((h-.1f)/.51f));
            float fold=smooth((h+.43f)/.23f)*smooth((.1f-h-.52f*y)/.22f)*smooth((.7f-r)/.25f);
            float relief=j>=9?depth[j]:blend(2.8f-.83f*r,depth[j],bowl)+1.7f*fold;
            float light=blend(1-.15f*r,lum[j],bowl)-.061f*y+.24f*fold-.14f*smooth((r-.82f)/.18f);
            float sweep=h*(1-.1f*y)+(.12f-.12f*y)*(1-r);
            return Mapped{ear(9.84f*y-.82f*(1-r),8.7f*sweep,relief),0,0,light};
        },28,true);
    }
    kittyHair(r);
}

#include "kitty_hair.inl"
#include "kitty_dress.inl"
#include "kitty_toy.inl"
