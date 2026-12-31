// The 42, 44 and 46 second close-ups have different camera angles. Fit
// separate islands for the bodice, sash and back to the same dress form.
namespace tulipCloth {
constexpr unsigned porcelain=0xf9f7f4,copper=0xad4e26,orange=0xf58a40,brassDrop=0xfac165;
inline Mapped silk(P p,float u,float v,float light) {
    return {p,texX+u,texY+v,light};
}
struct Row {
    float y,rx,rz,z,neck;
    float inner,outer,u0,u1,v;
    float back,u2,u3,bv;
};
// Angular pattern edges run from the centre seam towards the armhole.
// The underarm seam closes below the raised shoulder.
constexpr Row form[]{
    {146,18,10,0, .66f, .99f,1.29f,466,504,918, .99f,181,207,476},
    {149,24,12,0, .45f, .61f,1.06f,435,503,943, .64f,178,218,496},
    {153,28,14,0, .33f, .44f,.86f,409,495,970, .51f,178,231,521},
    {157,29,15,1, .25f, .34f,.80f,382,488,997, .43f,178,244,547},
    {161,29,16,2, .18f, .29f,.79f,356,486,1022,.36f,178,254,569},
    {165,28,17,3, .09f, .22f,.84f,332,487,1048,.31f,178,262,593},
    {169,27,18,4, .01f, .17f,.93f,309,488,1073,.26f,176,256,615},
    {173,27,19,4, 0,    .13f,1.12f,296,493,1102,.21f,173,247,639},
    {177,27,19,4, 0,    .10f,1.37f,290,503,1130,.15f,171,245,664},
    {180,26,18,4, 0,    .08f,1.57f,287,515,1150,.12f,170,239,682},
    {184,25,17,3, 0,    .04f,1.57f,284,509,1182,.07f,170,238,710},
    {188,24,16,2, 0,    0,   1.57f,284,506,1208,.01f,170,235,735},
    {190,23,16,1, 0,    0,   1.57f,284,505,1218,0,   174,229,742}
};
inline P panel(int j,float a,float depth,float h=0) {
    auto q=form[j];
    return {95+(q.rx+h)*std::sin(a),q.y,q.z+depth*(q.rz+h)*std::cos(a)};
}
}

template<class Top,class Skirt>
void Model::tulipDress(Top top,Skirt skirt,const Rig& r) {
    using namespace tulipCloth;
    const float run=r.gait.weight;
    const float breeze=std::sin(stageTime*2.3f);
    const bool fine=scale*ratio>1.18f;
    auto cloth=[&](int j,float a,float d,float h=0){return top(panel(j,a,d,h));};
    auto strip=[&](int rows,int cols,auto point,unsigned material){
        Vertex line[2][25];
        for(int j=0;j<rows;++j){
            auto& prev=line[1-j%2];auto& now=line[j%2];
            for(int k=0;k<=cols;++k){
                now[k]=project(point(j,k));
                if(k && j){
                    triangle(prev[k-1],prev[k],now[k-1],material,true);
                    triangle(now[k-1],prev[k],now[k],material,true);
                }
            }
        }
    };
    part(PixelArt::Skin);
    // Round the shoulders up towards the base of the neck.
    tulipNeck(top,r);
    for(int i=0;i<2;++i){
        float s=i?1.f:-1.f;
        armhole[i].center=top({95+27*s,154,0});
        armhole[i].front=(top({95,154,10})-top({95,154,0})).normal();
    }
    part(PixelArt::Shirt);
    for(float d:{1.f,-1.f})for(float s:{-1.f,1.f}){
        auto at=[&](int j,float a,float lift){return cloth(j,a*s,d,lift);};
        auto seam=[&](int j){return d>0?form[j].inner:form[j].back;};
        auto opening=[&](int j){return d>0?form[j].neck:std::max(0.f,form[j].back-.11f);};
        // The ivory chemise shows through both openings. Its folded edge
        // sits just outside the low neckline under the binding.
        strip(13,7,[&](int j,int k){
            float a=blend(opening(j),form[j].outer,k/7.f);
            float selvedge=.17f*smooth((2.f-k)/1.7f);
            float gather=std::cos(2.18f*k+.83f*j);
            return Mapped{at(j,a,.57f+.25f*gather),0,0,.83f+selvedge+.042f*gather+.064f*std::cos(a)};
        },0xf5f5e8);
        strip(13,16,[&](int j,int k){
            auto q=form[j];
            float t=k/16.f,a=blend(seam(j),q.outer,t);
            float u=d>0?blend(q.u0,q.u1,t):blend(q.u3,q.u2,t)-154;
            auto n=turn.yaw({s*std::sin(a),0,d*std::cos(a)});
            // Stretched panels are brightest over the breast. The cord
            // casts a narrow shadow that softens towards the armhole.
            float drape=std::sin(3.14159f*t);
            float crest=std::cos(12*t+.32f*j);
            float arc=std::max(0.f,.98f*n.z-.19f*n.x+.06f*crest);
            float sheen=.12f*arc*arc*arc*arc*smooth((j-1.f)/4)*smooth((12.f-j)/6);
            float light=.98f+.054f*n.z-.074f*n.x+sheen+.034f*crest*drape
                        -.134f*smooth((.24f-t)/.19f)-.092f*smooth((t-.76f)/.24f)
                        -.076f*smooth((j-9.f)/3);
            return silk(at(j,a,1.02f+drape*(.47f+.32f*crest)),u,d>0?q.v:q.bv,light);
        },tulipSilk);
        part(PixelArt::Filigree);
        for(int j=0;j<12;++j){
            auto line=[&](int n){return at(n,seam(n),1.39f);};
            if(j<(d>0?6:9))thread(at(j,opening(j),1),at(j+1,opening(j+1),1),.82f,0xfffdeb);
            if(j<9)thread(at(j,form[j].outer,1.28f),at(j+1,form[j+1].outer,1.28f),.84f,0xcf642e);
            thread(line(j),line(j+1),1.2f,copper);
            thread(at(j,seam(j),2.05f),at(j+1,seam(j+1),2.05f),.84f,0xff9b4d);
        }
        if(d>0){
            P a=at(4,seam(4)-.048f,2.6f),b=at(4,seam(4)+.11f,2.6f);
            capsule(a,b,1.36f,1.33f,0x947444);
            thread(a+P{0,-.56f,.89f},b+P{0,-.56f,.89f},.57f,0xffedb2);
            P stud=at(0,1.18f,1.1f);
            oval(stud,{2.87f,2.29f,3.1f},0x826038);
            oval(stud+P{0,-.98f,1.4f},{1.65f,1.43f,1.75f},0xffdb83);
        }
        part(PixelArt::Shirt);
    }
    thread(cloth(4,-form[4].back,-1,1.6f),cloth(4,form[4].back,-1,1.6f),1,orange);
    // The narrow burnt-orange belt is visible between the fluted blouse
    // hem and the two crossed layers of the satin sash.
    part(PixelArt::Belt);
    auto waist=[&](P p,float x,float z){
        P a=top(p),b=skirt(p);
        return Mapped{a+(b-a)*smooth((p.y-195)/17),0,0,1-.06f*x+.03f*z};
    };
    // Ruffle above the orange strip. Its scallops follow the lower binding.
    surface<64,false>(7,porcelain,[&](int j,float x,float z){
        float a=std::atan2(x,z),t=j/6.f,fold=std::sin(11*a+.55f*t);
        float rim=std::sin(3.14159f*t);
        float radius=22.4f+1.12f*rim+1.12f*fold*rim;
        P p{95+radius*x,187.5f+5.55f*t+.78f*fold*t+1.7f*x*x,(radius-4)*z+1.25f};
        auto q=waist(p,x,z);
        q.light=.74f+.165f*rim+.051f*fold-.05f*x+.045f*z;
        return q;
    },64,true);
    surface<48,false>(5,0xd5682a,[&](int j,float x,float z){
        float a=std::atan2(x,z),t=j*.25f;
        float ridge=std::cos(10*a+.62f*t);
        P p{95+(22+.56f*ridge)*x,191+14*t+1.5f*x*x,(17.55f+.39f*ridge)*z+.44f};
        auto q=waist(p,x,z);
        q.light=.76f+.17f*std::sin(3.14f*t)-.083f*x+.084f*ridge;
        return q;
    });
    // The satin is tied to the right of centre. Pull the folds into
    // that knot, leaving the tails separated across the back.
    surface<64,false>(15,tulipSilk,[&](int j,float x,float z){
        float t=j/14.f,a=std::atan2(x,z),spread=std::abs(x-.47f);
        float wave=t+.09f*std::sin(4*a+t)*spread;
        float roll=std::sin(3.14159f*t);
        float fan=std::sin(11*wave+1.25f*x);
        float crease=std::sin(19*wave-2*a);
        float width=23.19f+1.03f*t+roll*(1.07f+.54f*fan+.29f*crease);
        float edge=(1-t)*(.58f-2.83f*x)+t*(1.82f*x+1.57f*std::cos(3*a));
        P p{95+x*width,196.1f+15.6f*t+edge,z*(width-3.18f)};
        float l=.94f+.072f*roll-.065f*x+.057f*z+.081f*fan+.049f*crease;
        return silk(waist(p,x,z).p,396+std::abs(69*x),1295+78*t,l);
    },64,true);
    for(int j=0;j<48;++j){
        auto trim=[&](float a){
            float x=std::sin(a),z=std::cos(a);
            return waist({95+24.28f*x,211.4f+1.82f*x+1.57f*std::cos(3*a),21.1f*z},x,z).p;
        };
        thread(trim(j*tau/48),trim((j+1)*tau/48),.48f,0xffedc5);
    }
    // The orange petticoat and translucent overskirt share an envelope.
    // Lift the leading panel with its knee, then let the trailing edge
    // fan out in the spin. Sitting applies its own fold during projection.
    struct Pleat {float forward,back,rise,fold;};
    Pleat bend[2]{};
    for(int i=0;i<2;++i){
        const auto& leg=tulipLegs[i];
        P q=leg.knee-leg.hip;
        float w=1-r.seat;
        bend[i]={w*std::max(0.f,q.z-15),w*std::max(0.f,-q.z-3),
                 w*std::max(0.f,98-q.y)*smooth((std::abs(q.z)-15)/39),
                 w*smooth((93-q.y)/83)*smooth((q.z-9)/46)};
    }
    const float kneel=std::min(bend[0].fold,bend[1].fold);
    const float current=run*r.gait.trail;
    // The picking pose is asymmetrical. The right side of the screen
    // bears the weight, the trailing knee sinks behind the left panel.
    const float pick=tulips::span(tulipAge,tulips::atFrame(104),tulips::atFrame(113),
                                   tulips::atFrame(208),tulips::atFrame(218));
    const float descent=(r.belt.y-453)/ratio;
    const float gathered=smooth((descent-3)/144);
    const float settling=smooth((descent-93)/90);
    const Rotation apron(-r.yaw),hipsRoll(r.skirt);
    const P leftKnee=turn.yaw(tulipLegs[0].knee-local(r.belt));
    const P rightKnee=turn.yaw(tulipLegs[1].knee-local(r.belt));
    const float fallIn=tulips::span(tulipAge,tulips::atFrame(108),tulips::atFrame(118),
                                     tulips::atFrame(120),tulips::atFrame(127));
    const float riseOut=tulips::span(tulipAge,tulips::atFrame(192),tulips::atFrame(202),
                                     tulips::atFrame(204),tulips::atFrame(211));
    auto fold=[&](float a,float t){
        float phase=a+.105f*std::sin(1.9f*stageTime-2.6f*t)+.34f*t*t*tulipSpin+.09f*current*t;
        return .79f*std::cos(8*phase+t)+.40f*std::sin(13*phase-1.2f*t)+.3f*std::sin(5*phase+4*t);
    };
    auto hem=[&](float a,float t,bool veil,float extra=0){
        const float x=std::sin(a),z=std::cos(a),wave=fold(a,t),q=t*t;
        float edge=veil?97-9*x+5.8f*std::cos(3*a+1.04f)+3.5f*wave+2.4f*std::cos(5*a+.4f*breeze):
                        110+3.2f*x+2.8f*wave-9*std::max(z,0.f);
        float flare=(tulipSpin*27+run*4.8f)*q;
        float width=21.2f+22*t+6.2f*std::sin(3.14f*t)+flare+
                    (veil?2.72f+7.4f*q+5*q*q:0)+wave*(veil?4.56f:2.64f)*t+extra;
        // Clearance for both hip sockets. The side of the first layer
        // must cover the top of the thigh before the pleats open.
        width+=4.1f*smooth(t/.22f)*smooth((.66f-t)/.45f);
        if(veil)width+=1.3f*smooth((.34f-t)/.31f)*smooth(t/.15f);
        // Tuck both layers beneath the crossed sash on a turn.
        width-=(veil?3.2f:2.4f)*smooth((.17f-t)/.13f);
        float depth=width-4-5*t+run*5*q;
        width+=kneel*14*smooth(t/.52f);
        float y=207.5f+edge*t-flare*.69f-(8*run+2*breeze)*q*(1-z);
        float push=0,lift=0;
        for(int i=0;i<2;++i){
            float same=smooth(.81f+(i?x:-x));
            float span=std::abs(z)*(.56f+.53f*same);
            auto b=bend[i];
            push=std::max(push,(z>0?b.forward:b.back)*span);
            lift=std::max(lift,b.rise*span);
        }
        float open=smooth((t-.06f)/.94f);
        float forward=z*depth-12*run*q+open*push*(z>0?1.f:-1.f);
        y-=lift*open*.91f;
        if(kneel>0){
            // At the flower bed both thighs are nearly horizontal. Lay
            // the front flat over the knees, then let it fall beyond them.
            // The centre is tucked in to leave the picking wrist in front.
            float reach=std::sin(std::min(1.57f,t*2.68f));
            float tuck=34*smooth((.69f-std::abs(x))/.42f);
            float drape=20*t+(veil?24.f:31.f)*q*q+(1-std::max(0.f,z))*17*t;
            float spread=89+12*x+15*x*x-tuck;
            float k=smooth((z+.62f)/1.17f);
            y=blend(y,207.5f+drape+wave*2*t+(1-k)*23*t,kneel);
            forward=blend(forward,depth*z+reach*spread*k,kneel);
        }
        P base=skirt({95+x*width+q*(1.86f*breeze+3*current),y,forward});
        if(pick<=0)return base;
        // Knees keep facing the flower bed as the shoulders turn. Carry
        // the folds from the moving sash over each knee, then let the free
        // hem hang beyond it. The lifted panels settle after the hips do.
        float front=smooth((z+.44f)/.98f);
        float travel=smooth((t-.025f)/.56f);
        float face=smooth((x+.41f)/.82f);
        P knee=tulips::mix(leftKnee,rightKnee,face);
        float full=width-kneel*14*smooth(t/.52f);
        full+=(4+10*t+wave*2)*gathered*travel+q*(10*fallIn+5*riseOut+9*settling);
        float lateral=x*full+q*1.86f*breeze;
        float wrap=std::max(0.f,1-x*x*x*x);
        float pushOut=std::max(depth,knee.z+15+extra+(veil?6:0));
        float cover=front*travel*smooth((knee.z-12)/37);
        float here=blend(depth*z,pushOut*std::sqrt(wrap)+wave*2.7f,cover);
        float openEdge=std::min(edge,460-descent-208+4*wave+3*x);
        float freeEdge=blend(edge,openEdge,settling);
        freeEdge-=fallIn*(29-9*x)+riseOut*(21-7*x);
        float arch=std::clamp(knee.y-16,9.f,freeEdge*.71f);
        float fall=smooth((t-.42f)/.58f);
        float level=207.5f+arch*travel+(freeEdge-arch)*fall;
        float folded=blend(207.5f+freeEdge*t,level,front*smooth((knee.z-15)/32));
        folded+=gathered*t*(wave*3.4f+1.7f*std::cos(7*a-2*t)-5*x);
        folded-=veil?settling*t*(2.5f+1.5f*x):0;
        P raw{lateral,folded-208,here};
        P root=hipsRoll.roll(raw);
        P shaped=tulips::mix(root,apron.yaw(raw),smooth(t/.37f));
        return tulips::mix(base,local(r.belt)+shaped,pick);
    };
    part(PixelArt::Apron);
    // Vary the tension along each fold. The shadow of the gauze is
    // warmer over the orange skirt than it is at the knotted waist.
    auto lining=[&](int j,float x,float z){
        float a=std::atan2(x,z),t=.51f+.49f*j/11;
        auto n=turn.yaw({x,0,z});
        float stripe=std::sin(6*a+.055f*breeze+.25f*(1-t));
        float light=.988f+.158f*fold(a,t)-.057f*std::cos(16*a)
                   -.085f*n.x+.048f*n.z+.087f*smooth((t-.89f)/.11f);
        return Mapped{hem(a,t,false),texX+stripe,texY+t,light};
    };
    surface<96,false>(12,tulipSatin,lining,96,true);
    surface<80,false>(20,tulipSilk,[&](int j,float x,float z){
        float a=std::atan2(x,z),t=j/19.f*(.826f-.049f*x+.024f*std::sin(5*a+1.7f));
        float u=212+(32+74*t)*std::sin(2*a+.44f*t);
        auto n=turn.yaw({x,0,z});
        float lum=.998f+.113f*fold(a,t)-.069f*n.x+.025f*n.z-.16f*smooth((.21f-t)/.18f);
        lum+=pick*gathered*(.105f*fold(a,t)-.049f*std::cos(15*a-2*t));
        return silk(hem(a,t,false,.62f),u,1451+469*t,lum);
    },80,true);
    part(PixelArt::Filigree);
    // Brass garlands finish at the low points between the kick pleats.
    for(int j=0;j<12;++j){
        auto loop=[&](float f){
            float a=(j+f)*tau/12;
            P p=hem(a,1,false,.4f);
            return p+P{0,5.1f*std::sin(f*tau*.5f),0};
        };
        for(int k=0;k<4;++k)thread(loop(.25f*k),loop(.25f*(k+1)),.73f,0xeeb148);
        P link=loop(.5f),tip=link+P{breeze*.53f,5.4f,-current*2.9f};
        thread(link,tip,.53f,0xe4a142);
        oval(tip,{1.15f,1.53f,1.15f},brassDrop);
        if(fine)oval(tip+P{-.34f,-.65f,.68f},{.6f,.62f,.55f},0xfff4b4);
    }
    // Sheer overskirt. The same cross-section is used for its rolled
    // edge so the fine hem never separates on a wide spin.
    auto gauze=[&](int j,float x,float z){
        float a=std::atan2(x,z),t=j/18.f;
        float crease=fold(a,t);
        P n=turn.yaw({x,0,z});
        float ridge=smooth((std::cos(8*a+1.3f*t+.71f*breeze)-.43f)/.57f);
        float edge=1-std::abs(n.z);
        float glint=.63f*ridge+.37f*edge;
        float lum=.899f+.065f*crease+.193f*glint+.067f*edge-.064f*n.x;
        lum+=pick*gathered*(.084f*crease+.061f*ridge-.04f*std::sin(3.14f*t));
        return Mapped{hem(a,t,true),texX+glint,texY+t,lum};
    };
    surface<80,false>(19,tulipVeil,gauze);
    for(int j=0;j<80;++j)
        thread(hem(j*tau/80,1,true),hem((j+1)*tau/80,1,true),.48f,0xd9edf1);

    // The little pinwheel stands proud of the sash. Twist each blade
    // about its radial rib so its dark blue reverse shows on a turn.
    P hub=waist({105,204.6f,20.2f},0,1).p;
    const P tangent=(top({105,205,15})-top({95,205,20})).normal();
    const P down=(top({95,208,0})-top({95,192,0})).normal();
    const P out=tangent.cross(down);
    for(int j=0;j<4;++j){
        float a=tau*(j+.45f)/4+.063f*breeze;
        P ray=tangent*std::cos(a)+down*std::sin(a);
        P curlAxis=down*std::cos(a)-tangent*std::sin(a);
        auto blade=[&](float u,float v){
            float width=std::sin(tau*.5f*u);
            return hub+ray*(11.95f*u)+curlAxis*(width*(v*4.7f-1)+2*u*u)+
                   out*(2.5f+width*(2.9f-2.36f*v*v)+v*1.29f);
        };
        for(float s:{-1.f,1.f}){
            strip(8,3,[&](int m,int n){
                float u=m/7.f,v=n/3.f;
                return Mapped{blade(u,s*v),0,0,.63f+.31f*u+.33f*v+.11f*std::sin(u*3.14f)};
            },s>0?0x5278a1:0xb9e1de);
        }
    }
    oval(hub+out*5.1f,{1.91f,1.98f,1.95f},0xd9f4ff);

    // The two ties at the back end at gold beads. In front they carry
    // separate flared porcelain bells, glazed with the little blue vines.
    for(float d:{-1.f,1.f}){
        P clasp=d>0?top({95,188,22}):top({95,168,-19});
        oval(clasp,{1.64f,2.08f,1.6f},brassDrop);
        for(float s:{-1.f,1.f}){
            auto loop=[&](float t){
                float q=std::sin(t*3.14159f);
                return clasp+P{s*(5.9f*q+1.2f*t),q*(1.85f+2.8f*std::sin(6.28f*t)),1.3f*q*d};
            };
            for(int j=0;j<8;++j)thread(loop(j/8.f),loop((j+1)/8.f),.89f,orange);
            P drop=clasp+P{4.1f*s+.76f*breeze-1.12f,11+s,2.4f*d};
            thread(clasp,drop,1,0xd97338);
            oval(drop,{1.38f,1.64f,1.38f},brassDrop);
            if(d<0)continue;
            surface<14,false>(7,tulipSilk,[&](int j,float x,float z){
                constexpr float w[]{.6f,2.75f,3.4f,3.62f,4.45f,5,4.7f};
                constexpr float h[]{.8f,1.7f,4.4f,6.1f,8.15f,9.1f,9.53f};
                float t=h[j]/9.53f;
                P p=drop+P{w[j]*x+1.4f*s*t,h[j],w[j]*z+1.2f*t};
                return silk(p,196-24*t+26*x,960+377+75*t,1.04f+.16f*z-.095f*x);
            },14,true);
        }
    }
    // Two buds hang along the left hip. Keep the flat face of the mint
    // leaf purse tangent to the skirt when she crouches and stands back up.
    P leafBase=hem(.91f,.209f,true,4.8f);
    P across=(hem(1.07f,.209f,true)-hem(.75f,.209f,true)).normal();
    P hang=(hem(.91f,.38f,true)-hem(.91f,.19f,true)).normal();
    P normal=across.cross(hang).normal();
    auto leafAt=[&](float x,float y,float h){return leafBase+across*x+hang*y+normal*h;};
    for(float d:{-1.f,1.f}){
        P end=leafAt(4*d,-1.5f,0),bud=leafAt(7*d,-6+d,1.4f);
        P stem=hub+out*1.3f;
        for(int j=1;j<=8;++j){
            P next=cubic(hub+out*1.3f,hub+down*12,leafAt(d*4,-6,3),bud,j/8.f);
            thread(stem,next,1,0x75c8a1);stem=next;
        }
        thread(bud,end,.8f,0x428563);
        P tip=bud+across*(d<0?4.86f:8.2f)+hang*(d<0?2.68f:.58f)+normal*1.6f;
        tulipBud(bud,tip,d<0?2.24f:3.8f);
    }
    surface<20,false>(8,tulipSilk,[&](int j,float x,float z){
        constexpr float widths[]{0,6.5f,7.4f,7.7f,6.4f,4.96f,3.2f,0};
        constexpr float ys[]{-2,-1,2.8f,6.62f,10.8f,13.2f,15,16.9f};
        float t=(ys[j]+2)/18.9f;
        P p=leafAt(widths[j]*x+3*t,ys[j],z*widths[j]*.39f);
        return silk(p,466+43*t+widths[j]*6.34f*x,960+637+138*t-11*x,1.06f-.09f*x);
    });
    thread(leafAt(-6,-1,0),leafAt(6,-1,0),1.02f,0x437759);
    oval(leafAt(0,3.5f,3),{1.05f,1.14f,1.16f},0xe1ffdb);

    // The rear close-up shows a pair of unequal wings. Only the
    // character's right wing has a scalloped, star-speckled trailing edge.
    for(float s:{-1.f,1.f}){
        // Frame 657 of the short recording. The pale leaf and the
        // starry dark edge hinge on opposite sides of the lacing.
        const bool ink=s<0;
        float beat=std::sin(14.2f*stageTime+.14f*s);
        float sweep=.765f+.117f*beat+.036f*breeze+.084f*tulipSpin;
        P root=top({95+7.8f*s,161.6f,-15.7f});
        P lateral=(top({95+17.8f*s,161.6f,-15.7f})-root).normal();
        P back=(top({95+7.8f*s,161.6f,-25.7f})-root).normal();
        P drop=(top({95+7.8f*s,171.6f,-15.7f})-root).normal();
        auto wing=[&](float t,float f){
            // Lag the tip behind the root. Cup the membrane between
            // its leading vein and the notched trailing edge.
            float late=std::sin(14.2f*stageTime+.14f*s-.74f*t);
            float bow=std::sin(t*3.14159f);
            float a=sweep+.066f*(late-beat)-.06f*bow;
            float reach=((ink?68.6f:70.5f)+.4f*late)*t;
            float dip=(ink?40.5f:40.f)-4.95f*late-3.8f*tulipSpin-15.2f*run;
            float blade=std::sqrt(std::max(0.f,bow))*(.19f+.81f*smooth(t/.64f))
                         *(1-.24f*smooth((t-.8f)/.2f));
            float w=(ink?13.45f:11.93f)*blade;
            float ripple=ink?1.28f*smooth((f-.47f)/.53f)*std::sin(28*t)*blade:0;
            float arch=dip*t+bow*(4.6f-3.4f*t)+2.14f*smooth((t-.86f)/.14f);
            float cup=blade*(3.6f*(1-f*f)+3.35f*f*(.48f-t));
            return root+lateral*(reach*std::sin(a)-.27f*f*w-3.9f*bow+cup)
                       +back*(reach*std::cos(a)-w*.31f*f-cup)
                       +drop*(arch+w*f+ripple);
        };
        part(PixelArt::Filigree);
        oval(root,{1.86f,2.08f,1.75f},0xffedbc);
        constexpr int slices=28;
        strip(slices+1,14,[&](int j,int k){
            float t=float(j)/slices,f=k/7.f-1;
            float l=.97f+.128f*std::cos(t*12-4*f+.7f*beat)
                     +.076f*std::sin(7*t+5*f)+.056f*std::cos(sweep*2+turn.s*s);
            return Mapped{wing(t,f),texX+t,texY+f,l};
        },tulipWing);
        for(int j=0;j<slices;++j){
            float t=float(j)/slices,u=float(j+1)/slices;
            thread(wing(t,-1),wing(u,-1),.72f,0x6ba4a4);
            thread(wing(t,-.935f),wing(u,-.935f),.54f,0xfffee1);
            if(ink){
                float width=1.19f+.74f*smooth((t-.15f)/.36f)+.51f*std::sin(28*t);
                capsule(wing(t,1),wing(u,1),width,width,0x170f38);
                thread(wing(t,.89f),wing(u,.89f),.65f,j%7<4?0x323078:0x4c4f8c);
                if(j%3==1 || j%7==0){
                    // Pin the glints to the visible side of the raised seam.
                    P star=wing(t,1)+drop*(width*.28f)+P{-turn.s,0,turn.c}*width;
                    float rStar=j%3==1?.57f:.74f;
                    oval(star,{rStar,rStar,rStar},j%2?0xb4abff:0xf5faff);
                }
            }else{
                thread(wing(t,1),wing(u,1),.8f,0x699697);
                thread(wing(t,.924f),wing(u,.924f),.62f,0xfff5ce);
            }
            if(j>2){
                float f=-.27f+.42f*t;
                thread(wing(t,f),wing(u,f+.42f/slices),.41f,0xe0faf0);
                if(fine)thread(wing(t,f+.063f),wing(u,f+.063f+.42f/slices),.28f,0x98d4cb);
            }
            if(j>4 && j%4==2)oval(wing(t,-.61f),{.46f,.47f,.44f},0xfff9d8);
        }
        if(fine)for(int j=0;j<3;++j)for(float sideSign:{-1.f,1.f}){
            float base=.17f+.18f*j;
            auto rib=[&](float q){
                float t=base+q*(.33f-.051f*j);
                float f=blend(-.27f+.42f*t,sideSign*.92f,q*(1.64f-.64f*q));
                return wing(t,f);
            };
            for(int k=0;k<6;++k)
                thread(rib(k/6.f),rib((k+1)/6.f),.22f,k<2?0x92caca:0xc9e3d9);
        }
        // Loose gauze ribbons bridge the back and the sides of the sash.
        strip(20,3,[&](int j,int k){
            float t=j/19.f,f=k/1.5f-1,q=std::sin(t*7.1f+1.3f*breeze);
            P p=cubic(root,top({95+58*s,180,-35}),skirt({95+29*s,225,14}),
                      skirt({95+33*s,254,-6+7*breeze}),t);
            float width=(1.2f+3*q*q)*std::sin(t*3.14159f);
            p=p+P{f*width+q*s*5*t,width*q*f,-12*run*t};
            return Mapped{p,0,0,.93f-.16f*q+.11f*f};
        },tulipGlass|0xc2e2dc);
    }
}

void Model::tulipSleeve(int i,P shoulder,P elbow,P wrist) {
    using namespace tulipCloth;
    const auto& socket=armhole[i];
    float sign=i?1.f:-1.f;
    P root=socket.center+(shoulder-socket.center)*.21f;
    P axis=(elbow-root).normal();
    P right=axis.cross(socket.front);
    if(right.dot(right)<.04f)right=axis.cross({0,1,0});
    right=right.normal();
    P front=right.cross(axis);
    auto upper=[&](float t,float a,float w){
        return root+(elbow-root)*t+(right*std::sin(a)+front*std::cos(a))*w;
    };
    part(PixelArt::Skin);
    // From shoulder to cuff the arm is visible through the petals.
    P fore=(wrist-elbow).normal();
    // Parallel transport about the elbow so both halves have the same
    // ring at the joint, including a fully extended or bent wrist.
    auto transport=[&](P n){
        return (right-(axis+n)*(right.dot(n)/std::max(.001f,1+axis.dot(n)))).normal();
    };
    P u=transport(fore),v=u.cross(fore);
    surface<20,false>(20,0xffe1d0,[&](int j,float x,float z){
        constexpr float t[]{-.156f,-.128f,-.085f,-.02f,.09f,.22f,.53f,.8f,.901f,.957f,
                             1,1.044f,1.11f,1.24f,1.42f,1.65f,1.83f,1.975f,2.037f,2.063f};
        constexpr float w[]{0,5.7f,8.16f,9.59f,9.82f,8.66f,6.4f,5.92f,5.61f,5.63f,
                            5.68f,5.72f,5.77f,5.83f,5.74f,5.12f,4.42f,4.08f,3.55f,0};
        float f=t[j],k=smooth((f-.88f)/.24f);
        P center=j<10?root+(elbow-root)*f:elbow+(wrist-elbow)*(f-1);
        P a=(axis*(1-k)+fore*k).normal(),b=transport(a);
        P n=b*x+b.cross(a)*z,q=turn.yaw(n);
        float soft=.937f+.083f*q.z-.051f*q.x-.035f*q.y-.05f*smooth((.26f-f)/.34f);
        return Mapped{center+n*w[j],0,0,soft};
    },20,true);
    part(PixelArt::Filigree);
    auto cuff=[&](float a,float t,float w){
        return upper(.452f+.023f*std::sin(a)+t,a,w);
    };
    // Gather the see-through puff above the double orange band. Each
    // petal has a different height, with a second flounce below the armlet.
    surface<40,false>(6,tulipGlass|0xfff9ee,[&](int j,float x,float z){
        float a=std::atan2(x,z),wave=std::cos(7*a);
        constexpr float t[]{-.31f,-.259f,-.18f,-.105f,-.036f,0};
        constexpr float w[]{9.2f,11.9f,13.2f,12.5f,10.7f,9.2f};
        return Mapped{cuff(a,t[j]-.056f*wave*(1-j*.2f),w[j]+.73f*wave),0,0,
                      1.01f+.104f*wave-.064f*x};
    });
    surface<32,false>(5,tulipGlass|0xd9f1ea,[&](int j,float x,float z){
        float a=std::atan2(x,z),fold=std::cos(5*a-.54f);
        float t=j*.25f;
        return Mapped{cuff(a,t*(.18f+.026f*fold+.06f*x*sign),9.43f+t*(3.84f+1.63f*fold)),
                      0,0,.96f+.14f*fold-.1f*x};
    },32,true);
    for(int p=0;p<6;++p){
        float a=(p-.23f)*tau/6;
        P base=cuff(a,-.03f,10);
        P middle=cuff(a+.07f,-.21f,12.51f);
        P tip=cuff(a-.17f,-.28f-.116f*(p%2),14.1f);
        P width=(right*std::cos(a)-front*std::sin(a));
        auto petal=[&](float t,float s){
            return cubic(base,middle,tip,tip,t)+width*(s*3.2f*std::sin(t*tau*.5f));
        };
        for(int k=0;k<5;++k)for(float d:{-1.f,1.f}){
            float t=k*.2f;
            unsigned hue=d>0?0xfff9ea:0xd9edee;
            if(scale*ratio>1.18f)thread(petal(t,d),petal(t+.2f,d),.26f,0xf8fff5);
            facet(petal(t,0),petal(t+.2f,0),petal(t,d),tulipGlass|hue,.8f+.3f*t);
            facet(petal(t,d),petal(t+.2f,d),petal(t+.2f,0),tulipGlass|hue,.84f+.27f*t);
        }
        thread(base,middle,.48f,0x8499ad);
        if(p==1 || p==5){
            P dew=cuff(a+.18f,-.38f,17.91f);
            thread(middle,dew,.65f,0xc4dfdc);
            oval(dew,{2.64f,2.58f,2.61f},tulipGlass|0xeafff4);
        }
    }
    surface<20>(2,0x968048,[&](int j,float x,float z){
        return Mapped{cuff(std::atan2(x,z),j?.037f:-.037f,10.37f)};
    });
    for(int p=0;p<20;++p){
        float a=p*tau/20,b=(p+1)*tau/20;
        for(float d:{-1.f,1.f})thread(cuff(a,.037f*d,10.5f),cuff(b,.037f*d,10.5f),1.27f,orange);
        if(p%4==0){
            P link=cuff(a,.033f,10.6f),drop=cuff(a,.14f,12.64f);
            thread(link,drop,.53f,0x744936);
            capsule(drop,drop+axis*3.19f,1.01f,1.73f,0xc0e5cf);
        }else if(p%2==0){
            oval(cuff(a,0,10.54f),{.83f,.91f,.89f},0xffecb9);
        }
    }
    // Etched brass wrist guards, orange cord and a second diagonal wrap.
    auto guard=[&](float a,float h,float radius){
        return wrist-fore*h+(u*std::sin(a)+v*std::cos(a))*radius;
    };
    surface<20>(5,0xd4b787,[&](int j,float x,float z){
        return Mapped{guard(std::atan2(x,z),10-j*2.f,5.17f),0,0,.83f+.14f*(j%2)};
    });
    for(int p=0;p<20;++p){
        float a=p*tau/20,b=(p+1)*tau/20;
        for(float h:{2.f,10.f})thread(guard(a,h,5.08f),guard(b,h,5.08f),.97f,orange);
        thread(guard(a,12+2.3f*std::sin(a),5.3f),guard(b,12+2.3f*std::sin(b),5.3f),.67f,0xd36a36);
        if(scale*ratio>1.16f){
            thread(guard(a,6+1.5f*std::sin(5*a),5.31f),guard(b,6+1.5f*std::sin(5*b),5.31f),.49f,0x6c6143);
            if(p%4==3)oval(guard(a,6,5.23f),{.73f,.82f,.83f},0xe4f4cd);
        }
    }
}

template<class Boot>
void Model::tulipLeg(Boot boot,int i,P hip,P knee,P ankle) {
    using namespace tulipCloth;
    part(PixelArt::Skin);
    const float d=i?1.f:-1.f;
    P thigh=knee-hip,shin=ankle-knee;
    P upper=thigh.normal(),lower=shin.normal();
    // Blend the swept sections into the moving shoe several rings above
    // the ankle. The rotating instep cannot open a crack in the stocking.
    surface<20,false>(21,0xffdfc9,[&](int j,float x,float z){
        constexpr float t[]{0,.21f,.54f,.79f,.93f,1,1.085f,1.19f,1.33f,1.47f,1.64f,
                            1.87f,2,2.08f,2.16f,2.3f,2.36f,2.4f,2.47f,2.53f,2.59f};
        constexpr float w[]{13,13.68f,11.8f,10.7f,9.6f,8.52f,8.1f,8.36f,8.84f,8.43f,
                            7.24f,5.52f,5.11f,5.1f,5.03f,5.46f,5.95f,6.13f,6.71f,6.82f,6.34f};
        float u=t[j],bend=smooth((u-.78f)/.42f);
        P axis=(upper*(1-bend)+lower*bend).normal();
        P right=(P{1,0,0}-axis*axis.x).normal(),front=right.cross(axis);
        float calf=smooth((u-1)/.27f)*smooth((1.96f-u)/.51f);
        P center=j<5?hip+thigh*u:knee+shin*(u-1);
        P n=right*x+front*z;
        P p=center+n*w[j]+front*(calf*(1.51f*z-1.08f))+right*(d*calf*.52f);
        if(j>=11){
            constexpr float h[]{-11,0,8,16,29,36,40,47,53,59};
            constexpr float mid[]{0,0,0,0,0,0,1.8f,5.6f,9.4f,12.4f};
            constexpr float depthY[]{5.5f,5.2f,5.2f,5.3f,5.65f,6.35f,8,12,14.42f,13.7f};
            P foot=boot({x*w[j],h[j-11],mid[j-11]+z*depthY[j-11]});
            p=p+(foot-p)*smooth((u-1.87f)/.29f);
        }
        P lit=turn.yaw(n);
        float light=.939f+.087f*lit.z-.046f*lit.x-.17f*smooth((1.25f-u)/.48f);
        return Mapped{p,0,0,light};
    },20,true);
    part(PixelArt::Boot);
    auto shoe=[&](P p,float x,float z){
        return Mapped{boot(p),0,0,.988f+.021f*z-.053f*x};
    };
    // The two ankle wraps differ. On the supporting foot a single
    // diagonally wound cord lies over the turned-back organza cuff.
    surface<20>(6,porcelain,[&](int j,float x,float z){
        constexpr float y[]{6,7.3f,10.6f,15,20,22.5f};
        constexpr float w[]{8.5f,8.6f,7.13f,6.84f,7.3f,8.14f};
        return shoe({x*w[j],y[j]+(j<2?1.43f:0.f)*z,z*w[j]},x,z);
    },20,true);
    part(PixelArt::Filigree);
    auto loop=[&](float a,float h,float w){
        return boot({w*std::sin(a),h+1.88f*std::sin(a)*d,w*std::cos(a)});
    };
    for(int j=0;j<18;++j){
        float a=j*tau/18,b=(j+1)*tau/18;
        thread(loop(a,14,7.28f),loop(b,14,7.28f),1.46f,orange);
        if(i)thread(loop(a,18,7.46f),loop(b,18,7.46f),1.38f,0xe16d28);
        thread(loop(a,22,8.39f),loop(b,22,8.39f),.58f,0xbadad8);
    }
    part(PixelArt::Boot);
    // Cut away the front of the upper to expose the instep. A narrow
    // heel and a separate swept sole leave air under the arch in profile.
    auto upperShoe=[&](int j,float x,float z){
        constexpr float w[]{6.26f,7.56f,8.51f,9.05f,8.96f,8.65f,8.43f,0};
        constexpr float topY[]{54.4f,54.3f,54.7f,56.32f,59.9f,64.9f,66.1f,66.1f};
        constexpr float rearY[]{40.2f,40.2f,42.34f,45.46f,50.3f,54.5f,55.9f,56};
        constexpr float a[]{14.5f,14.5f,16.7f,19.77f,21.54f,21.54f,21.4f,0};
        constexpr float c[]{8.46f,8.46f,9.63f,12.4f,13.1f,13.1f,13.2f,13};
        float t=z*.5f+.5f;
        float y=blend(rearY[j],topY[j],smooth(t));
        float rise=smooth((j-2.f)/3)*std::sin(3.14f*t);
        return P{x*w[j]*(.99f+.046f*z),y-2.66f*rise,c[j]+z*a[j]};
    };
    surface<32>(6,porcelain,[&](int j,float x,float z){
        return shoe(upperShoe(j,x,z),x,z);
    },32,true);
    surface<32>(3,0x9c5732,[&](int j,float x,float z){
        return shoe(upperShoe(j+5,x,z),x,z);
    },32,true);
    lathe<16>({{51,0,5.46f,5.73f,-.69f},{56,0,5.16f,5.05f,-1.09f},
               {63.9f,0,4.42f,4.27f,-1.47f},{66,0,4.48f,4.31f,-1.52f},
               {66,0,0,0,-1.52f}},0xb56737,shoe);
    // An orange enamel petal points up from the gold toe cap.
    part(PixelArt::Filigree);
    auto toe=[&](int j,float x){
        constexpr float span[]{.26f,.46f,.38f,.29f,.44f,.77f,.67f};
        float a=x*span[j];
        P p=upperShoe(j,std::sin(a),std::cos(a));
        return boot(p+P{0,-.27f,.48f});
    };
    for(int j=0;j<6;++j)for(int k=-3;k<3;++k){
        float x=k/3.f,y=(k+1)/3.f;
        float lum=.95f+.2f*std::cos(x*3.14f)-.16f*x;
        facet(toe(j,x),toe(j,y),toe(j+1,x),0xf59439,lum);
        facet(toe(j+1,x),toe(j,y),toe(j+1,y),0xec8a30,lum);
    }
    for(int j=0;j<24;++j){
        auto trim=[&](int k){float a=k*tau/24;return boot(upperShoe(0,std::sin(a),std::cos(a)));};
        thread(trim(j),trim(j+1),.39f,0xb39b86);
    }
}
