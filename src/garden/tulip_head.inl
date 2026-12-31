// Frame 1260. Retain the two different irises, aqua enamel, six stones,
// segmented brow and smile. Hair and the far contour have their own meshes.
// Fill only the area formerly occupied by those meshes in the frontal UVs.
void Model::prepareTulipMap(std::vector<unsigned>& map) {
    // The striped, upturned petal overlaps the forehead UVs in the
    // source. Isolate it above the atlas before filling exposed skin.
    for(int j=0;j<135;++j)for(int i=0;i<160;++i)
        map[j*tulipWidth+i]=map[(258+j)*tulipWidth+108+i];
    auto pixel=[&](int x,int y)->unsigned& {return map[y*tulipWidth+x];};
    for(int y=335;y<=880;++y)for(int x=151;x<=557;++x) {
        float u=x-350.f,v=float(y);
        float temple=std::abs(u);
        float crown=u<0?414+139*smooth((-u-58)/107):405+142*smooth((u+64)/177);
        float edge=170-30*smooth((v-688)/66)-99*smooth((v-738)/117);
        float cheek=smooth((temple-49)/102);
        unsigned flesh=mixRGB(0xffe6c8,0xfff2dc,smooth((v-699)/82));
        flesh=mixRGB(flesh,0xee9f7a,cheek*(.46f+.54f*smooth((751-v)/81)));
        flesh=mixRGB(flesh,0xedb598,smooth((498-v)/87));
        flesh=mixRGB(flesh,0xeeb19a,smooth((v-823)/36));
        // Never sample the dark hedge under the left jaw or a light cord
        // over the right cheek as the profile turns through the silhouette.
        float jaw=smooth((v-706)/68);
        float jawShade=smooth((temple-32)/86)*jaw;
        flesh=mixRGB(flesh,0xf2b49b,jawShade*.87f);
        // Follow the hairline up the parting without baking the large
        // forward braid into the forehead. The three brow stitches lie
        // just above the left lid and stay separate from this shadow.
        float parting=std::min(crown+25,496.f+53*smooth((u-5)/83));
        if(u<0)parting=std::min(parting,495+48*smooth((-u-98)/52));
        float keep=smooth((v-parting)/19)*smooth((edge-temple)/(16+21*jaw))*smooth((846-v)/20);
        // The right curl rests over the enamel in the photograph. Mirror
        // the unobstructed corner only, then lay the separate cord over it.
        unsigned c=pixel(x,y);
        if(x>459 && x<513 && y>600 && y<680) {
            float cover=smooth((x-463.f)/12)*smooth((v-603)/25)*smooth((678-v)/19);
            c=mixRGB(c,pixel(700-x,y+5),cover);
        }
        if(v<545 && u>5)keep*=smooth((v-477-65*smooth((u-3)/107))/27);
        if(v<540 && u<-49)keep*=smooth((v-492)/15);
        float border=164-std::max(0.f,v-708)*.88f;
        keep*=smooth((border-temple)/(15+16*jaw));
        keep*=1-smooth((v-709)/51)*smooth((u-24)/50)*
                smooth((x-439+(v-730)*.86f)/29);
        // Soften the underside of the chin and the last row of skin.
        flesh=mixRGB(flesh,0xffe5cd,smooth((v-772)/46)*smooth((92-temple)/56));
        pixel(x,y)=mixRGB(flesh,c,keep);
    }
}

namespace tulips {
// The upper neck, ear and cheek use the same skull pivot, including on
// the deep bow. The mouth and eye texture are attached to this frame.
struct Head {
    P origin;
    Rotation pitch,yaw,roll;
    P orient(P p) const {return yaw.yaw(roll.roll(pitch.pitch(p)));}
    P operator()(P p) const {return origin+orient(p-P{0,13,0});}
};
inline Head skull(const Rig& r,float bend){
    float duck=std::sin(bend*tau/360);
    float y=208+(r.chin.y-453)/modelScale-8.4f*(1-r.nap.fold);
    float z=4-19*r.leanBack+86*duck+r.gait.weight*r.gait.chest*1.1f;
    return {{95+(r.chin.x-399)/modelScale,y+13,z},
            Rotation(-r.nod*(25-14*r.gait.weight)),Rotation(r.look),Rotation(r.tilt)};
}
}

void Model::tulipHead(const Rig& r) {
    const float t=tulipAge;
    const float tip=r.nod*(25-14*r.gait.weight);
    const auto at=tulips::skull(r,tulipBend);
    auto tilt=[&](P p){return at.orient(p);};
    auto uv=[&](P p,float u,float v,float light=1.f){return Mapped{at(p),texX+u,texY+v,light};};
    mouth=at({0,21,31.1f});
    // Section heights are measured in original pixels. The side surface
    // rolls up to the ear behind the chin instead of ending at the lip.
    struct Section {float y,half,base,front,nose;};
    static constexpr Section rows[]{
        {346,1,-4,-1,0},{370,87,-4,15,0},{402,141,-4,22,0},{442,174,-4,27,0},
        {481,189,-3,29,0},{510,192,-3,30,0},{546,191,-2,30.7f,0},
        {563,191,-1,30.8f,0},{578,191,0,30.7f,0},{592,190,0,30.6f,.08f},
        {605,189,0,30.6f,.22f},{619,188,0,30.6f,.43f},{634,187,0,30.6f,.83f},
        {649,186,0,30.6f,1.6f},{666,184,0,30.7f,2.75f},{680,182,0,30.7f,4.15f},
        {691,180,1,30.8f,5.5f},{699,178,1,30.8f,6.4f},{705,176,1,30.8f,6.9f},
        {710,174,1,30.7f,7.f},{715,172,1,30.6f,6.3f},{722,169,1,30.5f,4.1f},
        {729,165,2,30.45f,2.5f},{738,160,2,30.45f,1.15f},{749,154,3,30.6f,.53f},
        {758,148,4,31,.23f},{764,143,5,31.35f,.12f},{770,138,5.5f,31.2f,0},
        {776,133,6,31.4f,0},{785,125,7,30.6f,0},{794,115,8,30.1f,0},
        {805,100,10,29.7f,0},{816,83,12,29.2f,0},{827,64,14,28.45f,0},
        {835,48,16,27,0},{841,32,18,25,0},{845,18,19,23,0},{847,0,21,21,0}
    };
    part(PixelArt::Face);
    const int cuts=side>=720?2:1;
    const int rings=(int(std::size(rows))-1)*cuts+1;
    const float facing=turn.yaw(tilt({0,0,1})).x;
    auto sculpt=[&](int i,float x,float z){
        auto s=rows[i/cuts];
        if(i%cuts){
            const auto& b=rows[i/cuts+1];
            s={(s.y+b.y)*.5f,(s.half+b.half)*.5f,(s.base+b.base)*.5f,
               (s.front+b.front)*.5f,(s.nose+b.nose)*.5f};
        }
        float u=x*s.half,v=s.y,dx=std::abs(u);
        float nz=std::max(0.f,z);
        float d=s.base+(s.front-s.base)*nz*(1+.48f*(1-nz));
        float ex=(dx-95)/53,ey=(v-(u<0?621:617))/(51-31*tulipBlink);
        float eye=ex*ex+ey*ey;
        // Raised polished buttons with a recess where the rim meets skin.
        float rim=smooth((eye-.57f)/.30f)*smooth((1.38f-eye)/.32f);
        float button=28.88f-.066f*(dx-95)+2.36f*std::max(0.f,1-eye)+.64f*rim;
        float socket=smooth((2.47f-eye)/1.04f);
        // The back of the skull must not inherit the relief of the face.
        d=blend(d,button,socket);
        d-=.77f*smooth((eye-1.22f)/.55f)*smooth((3.8f-eye)/1.67f);
        d+=1.14f*smooth((v-661)/43)*smooth((766-v)/43)*smooth((75-std::abs(dx-84))/60);
        float ridge=u/(22+17*smooth((v-674)/37));
        float bell=std::max(0.f,1-ridge*ridge);
        d+=s.nose*.99f*bell*bell;
        float lipY=v-768+8.4f*smooth(dx/53);
        float lip=smooth((50-dx)/37)*(smooth((9-std::abs(lipY+5))/8)+
                                      .92f*smooth((10-std::abs(lipY-6))/8));
        d+=.56f*lip;
        d+=.73f*smooth((v-722)/14)*smooth((797-v)/24)*smooth((44-dx)/36);
        d-=1.23f*smooth((dx-23)/47)*smooth((v-695)/35)*smooth((812-v)/48);
        // Taper the back of the jaw into the upper neck before the bun.
        // The 34.23 s silhouette has a short rounded chin and a continuous
        // rising curve behind the lip, with a shallow hollow at the throat.
        if(z<0)d=s.base+z*(26-15*smooth((v-640)/134))*smooth(s.half/96);
        float under=smooth((v-676)/134);
        float throat=smooth((25-d)/33);
        float y=(v-620)*.143f-under*(8.6f*throat+3.7f*smooth((8-d)/21));
        y-=smooth((6-d)/21)*(6.4f*smooth((v-625)/94)+4.2f*under);
        y-=.47f*bell*bell*smooth((v-675)/31)*smooth((735-v)/19);
        float sideShade=smooth((24-d)/21)*smooth((v-669)/88);
        float light=.92f+.086f*smooth((d+3)/25)-.054f*sideShade;
        // A narrow crease in the enamel, a shadow cast by the coil and
        // a rounded plane below the lower lip. Keep the lit nose short.
        light+=.031f*rim-.037f*socket*smooth((-ey-.4f)/.84f);
        light-=.074f*smooth((v-788)/50)*smooth((27-d)/11);
        light+=.014f*lip+.048f*facing*ridge*bell*smooth((v-618)/57)*smooth((737-v)/25);
        light-=.048f*smooth((dx-117)/55)*smooth((717-v)/86);
        light-=.054f*smooth((551-v)/50)*smooth((dx-10)/65);
        // Finish the cheek inside the outline, leaving no UVs on the ears.
        float uFace=z>=0?350+u:350+(x<0?-1:1)*(s.half+std::min(190-s.half,-z*70));
        return uv({u*.143f,y,d},uFace,v,light);
    };
    if(cuts==2)surface<160,false>(rings,tulipFace,sculpt);
    else surface<96,false>(rings,tulipFace,sculpt);

    for(float sideSign:{-1.f,1.f}){
        part(PixelArt::Skin);
        surface<32,false>(14,0xffc7aa,[&](int j,float x,float z){
            float a=(j-6.5f)*tau/26,ry=std::sin(a),ring=std::cos(a);
            float inner=x*sideSign*ring;
            float concha=smooth((inner-.60f)/.31f)*smooth((.85f-ry)/.56f);
            float fold=smooth((inner-.34f)/.25f)*(1-concha);
            P p{sideSign*(27.15f-1.58f*ry-1.18f*concha)+5.25f*x*ring,
                1.28f+9.56f*ry,-1.8f+6.16f*ring*z+2.5f*ry};
            return Mapped{at(p),0,0,.978f+.091f*fold-.23f*concha-.072f*ry};
        });

    }
    part(PixelArt::Hair);
    // Wound linen. Rings run along a cubic spine with a transported frame.
    // Diameter and the cut end are independent from the light direction.
    auto cord=[&](P a,P b,P c,P end,float width,float finish=1.f,float gain=1.f,int pieces=13){
        float length=((b-a).length()+(c-b).length()+(end-c).length())*.84f;
        P axis=(b-a).normal(),right=axis.cross(std::abs(axis.z)<.9f?P{0,0,1}:P{0,1,0}).normal();
        P across{},forward{},base{};
        float h=0,radius=0;
        auto section=[&](int i,float x,float z){
            if(x==0 && z==1){
                h=std::min(1.f,i/float(pieces));
                float v=1-h;
                base=a*(v*v*v)+b*(3*v*v*h)+c*(3*v*h*h)+end*(h*h*h);
                axis=((b-a)*(v*v)+(c-b)*(2*v*h)+(end-c)*(h*h)).normal();
                right=(right-axis*axis.dot(right)).normal();
                across=right;forward=right.cross(axis);
                radius=width*blend(1,finish,h*h);
                if(i>pieces){base=base+axis*(radius*.17f);radius=.02f;}
            }
            P normal=across*x+forward*z;
            P n=turn.yaw(tilt(normal));
            float sheen=.545f+.396f*n.z-.087f*n.x-.136f*n.y;
            sheen-=.06f*smooth((.43f-n.z)/.33f);
            if(i==pieces)sheen+=.085f;
            if(i>pieces)sheen=.796f+.057f*n.z;
            sheen-=.071f*smooth((-base.y-17)/12);
            float along=h*length;
            return uv(base+normal*radius,along*.685f+1.02f*x+.9f*z,along*.47f+z*.66f,
                      gain*sheen);
        };
        if(side<650)surface<7,false>(pieces+2,tulipTwine,section);
        else surface<12,false>(pieces+2,tulipTwine,section);
    };
    // The crown and nape are continuous under the wavy double brim.
    surface<112,false>(22,tulipTwine,[&](int j,float x,float z){
        float a=std::atan2(x,z);
        float q=j/21.f,theta=q*(1.88f-.73f*z+.21f*smooth((-z-.04f)/.41f));
        float angle=22*a+1.9f*theta+.76f*std::sin(theta*3);
        float rib=1.82f*std::cos(angle)-.42f*std::cos(2*angle);
        float w=std::sin(theta),h=std::cos(theta);
        P p{(32.4f+rib)*w*x,-11-(36.8f+rib)*h,-4+(34+rib)*w*z};
        p.z+=7.f*smooth((q-.78f)/.22f)*smooth((-z-.06f)/.38f);
        P n=turn.yaw(tilt({x*w,-h,z*w}));
        float value=.62f+.216f*n.z-.07f*n.x-.16f*n.y+.114f*std::cos(angle);
        return uv(p,theta*48+angle*.26f,theta*33,value);
    });
    // The low bun converges into a pinched rosette at the back.
    surface<72,false>(17,tulipTwine,[&](int i,float x,float z){
        float a=std::atan2(x,z),p=(i-8)*tau/32;
        float wave=13*a+2.55f*p,bulge=1.17f*std::cos(wave);
        float w=std::cos(p),h=std::sin(p);
        P n{x*w,z*w,h};
        P q=P{0,14.6f,-30.8f}+P{n.x*(16+bulge),n.y*(12.7f+bulge),n.z*(12.4f+bulge-3*smooth((-h-.8f)*5))};
        P lit=turn.yaw(tilt(n));
        return uv(q,p*17+2*std::sin(a),a,.685f+.19f*lit.z-.1f*lit.y-.1f*lit.x+.119f*std::cos(wave));
    },72,true);
    for(float s:{-1.f,1.f}){
        // Sweep the last two cords behind the ear and round the nape
        // into the bun. Their ends stay behind the jaw on both profiles.
        cord({s*29,-12,-6},{s*26,9,-12},{s*17,18,-15},{s*5,19,-26},4.15f,1.05f,.91f);
        cord({s*30,-13,-7},{s*23,2,-9},{s*20,14,-12},{s*7,16,-25},3.97f,1.04f,.98f);
        for(int j=0;j<4;++j) {
            float h=4.9f*j;
            cord({s*28,-23+h,12},{s*(36-j*.82f),-18+h,-19},{s*19,4.f+3*j,-33},
                 {s*(6+2*j),12+2.9f*j,-33},3.96f,.81f,.94f);
        }
    }
    // The part is to her right. Three separate cords on each side wind
    // over the brow, ending just above the teal corners of the buttons.
    cord({-6,-41,20},{-3,-18,25},{3,-11,35},{18,-12,28},3.6f,1.01f);
    cord({-4,-40,24},{1,-20,31},{12,-10.5f,34},{24,-10,22},3.68f,1.04f);
    cord({1,-39,21},{7,-21,30},{18,-10,27},{30,-9,13},3.71f,1.f);
    cord({6,-39,16},{19,-24,31},{26,-9,23},{34,-10,3},3.95f,.91f);
    cord({13,-36,12},{24,-24,26},{30,-9,13},{35,-11,-3},3.86f,.85f);
    cord({-7,-42,17},{-13,-26,34},{-23,-14,32},{-30,-9,16},3.61f,.90f);
    cord({-9,-39,22},{-18,-28,34},{-24,-12,29},{-32,-9,11},3.84f,.96f);
    cord({-14,-37,17},{-23,-26,28},{-26,-10,21},{-35,-7,6},3.64f,.82f);
    cord({-19,-33,14},{-28,-24,19},{-28,-9,18},{-37,-8,3},3.57f,.82f);
    // Two short inward curls. The longer ends hang at different heights.
    float sway=1.1f*std::sin(stageTime*2.1f)+3.8f*r.gait.weight*r.gait.trail;
    if(t>=0)sway+=4.7f*tulipSpin*std::sin(5.5f*t);
    float fall=std::clamp((tulipBend+tip)*.14f,-6.f,12.f);
    for(float s:{-1.f,1.f}){
        cord({s*23,-19,14},{s*24,-6,18},{s*25,6,25},{s*(s>0?20.6f:23.8f),s>0?4.7f:7.2f,28},3.23f,.77f);
        for(int j=0;j<3;++j){
            float length=s<0?(j==0?40.f:j==1?34.f:26.f):(j==0?32.f:j==1?27.f:21.f);
            float x=s*(s<0?25+3.4f*j:14+8.7f*j);
            float z=(s<0?21.9f:25.2f)-6.4f*j;
            P a{s*(24+2*j),-22,15-j*4.6f};
            P b{s*(30+1.8f*j),-6,20-j*4.3f};
            P c{s*(30+2.6f*j),16,z+(j<2?1.5f:-4.5f)};
            P d{x+sway-r.tilt*.23f,length,z+(s>0 && !j?1:0)+fall-4.f*smooth(j*.5f)};
            cord(a,b,c,d,3.12f,.78f,.98f);
        }
    }
    cord({-6,-41,-6},{-25,-66,-4},{-4,-66,-11},{-5,-55,-11},3.25f,.81f);
    cord({-11,-43,5},{11,-60,7},{20,-36,0},{30,-36,-11},2.65f,.7f);
    cord({-7,-44,15},{4,-64,1},{18,-30,-5},{31,-33,-10},2.7f,.72f);
    part(PixelArt::Hat);
    // Two layers of folded petals. The shorter inner flounce has pale
    // sea-glass shadows, with a blue-violet underside on the outer layer.
    for(int k=0;k<2;++k) {
        surface<112,false>(12,k?0xb3d2ec:0xe2e4ff,[&](int j,float x,float z){
            float a=std::atan2(x,z);
            float h=j/11.f;
            float frontFold=smooth((z-.18f)/.79f);
            float wave=std::sin((k?9.f:14.f)*a+.6f)+.61f*std::sin((k?15:22)*a-1.5f);
            float flute=wave*(.42f+2.04f*h);
            float flare=1-(1-h)*(1-h);
            float width=blend(21.f,49.f+2.6f*std::sin(a*7),flare)-k*3.1f;
            float y=blend(-30.f-8*frontFold,-5.f-22*frontFold,h)+flute-7.7f*smooth((h-.7f)*3.34f);
            y+=k?2.65f:-1.35f;
            y-=3.65f*(1-frontFold)*smooth((h-.51f)/.37f)*smooth((1-h)/.22f);
            float brimDepth=blend(24.f,49.8f-3*frontFold-k*2.6f,flare);
            P p{x*width,y,z*brimDepth-1.7f};
            float brightness=.954f+.093f*wave+.09f*h-.087f*k-.058f*x;
            if(j==11)brightness+=.14f;
            if(j==9)brightness-=.117f;
            if(j<5)brightness-=.21f;
            return uv(p,0,0,brightness);
        },112,true);
    }
    // Folded striped petal rising above the left temple.
    surface<36,false>(15,tulipSilk,[&](int j,float x,float z){
        float h=j/14.f,w=1-h*h;
        P p{-21+5*h-3*std::sin(h*3)+11.9f*x*w,-31-20*h+1.1f*x,34-3*h+7.1f*z*w};
        return uv(p,79+44*x*w,90-63*h-8*x,.97f+.09f*z);
    },36,true);
    for(float s:{-1.f,1.f}){
        float wind=.85f*std::sin(3.7f*stageTime+s);
        P stem{s*21,-34,1};
        P bloom{s*(s>0?35.f:33.f)+wind,s>0?-49.f:-42.f,4};
        P end=bloom+P{s*8.9f,s>0?-1.8f:-5.3f,1};
        P old=stem;
        for(int j=1;j<=9;++j) {
            float h=j/9.f;
            P q=stem+(bloom-stem)*h+P{0,-3.6f*std::sin(h*3.14f),0};
            capsule(at(old),at(q),1.32f-.4f*h,1.25f-.36f*h,0xa3c799);
            old=q;
        }
        tulipBud(at(bloom),at(end),4.3f);
        P spark=rotate(at(end+P{s*2.7f,2.1f,3.7f}));
        float shine=.38f+.32f*std::sin(stageTime*4.4f+s);
        glow(spark,10,10,shine*.29f,0xffffe684);
        glow(spark,4,.84f,shine,0xfffff8b7);
        glow(spark,.84f,4,shine,0xfffff8b7);
    }
}
