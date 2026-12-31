// The two sprites cross in *world* space while the dress revolves. The
// airborne hoop uses the same hand centres as the finger solver.
namespace summer {
struct Pair { float t; P first,second; };
constexpr Pair flight[]{
    {5.20f,{-51, 10,-72},{-82, 63, 85}},
    {5.57f,{-35,-36, 90},{ 53,-12,-82}},
    {5.98f,{-48,-77,101},{108,-73, 82}},
    {6.35f,{-128,-106,15},{147,-119,14}},
    {6.67f,{-163,-142,-14},{8,-135, 79}},
    {6.85f,{-138,-172,-37},{-91,-103,94}},
    {7.10f,{-87,-169,4},{-165,-102,69}},
    {7.27f,{-8,-143,62},{-202,-79,12}},
    {7.60f,{108,-54,6},{-195,-24,-61}},
    {8.18f,{128,-2,-31},{-124,-29,10}},
    {8.68f,{111,-27,4},{-90, 22,-78}},
    {9.12f,{138,-67,28},{-114,-16,-22}},
    {9.50f,{92,-117,73},{-99,-69,-18}},
    {9.77f,{77,-34,65},{-53,-52,-76}},
    {10.07f,{-22, 83,82},{-87,144,-41}},
    {10.33f,{-65,214,29},{50,223,7}},
    {10.82f,{37,231,21},{-6,219,-53}},
    {11.43f,{-91,208,24},{63,223, 7}},
    {11.96f,{-52,194,84},{-8,221,68}},
    {12.31f,{0,238, 54},{77,208,-53}},
    {12.53f,{-68,121,73},{-13,233,53}},
    {12.75f,{-126,-75,65},{50,182,43}},
    {13.20f,{-136,-74,22},{117, 5,-18}},
    {13.8f,{-122,-63,8},{124,-33,13}}
};
constexpr Pair visitors[]{
    {12.5f,{-122,-49,1},{124,-41,-6}},
    {13.1f,{-164,-102,-31},{153,-129,-36}},
    {14.4f,{-178,-45,-21},{149,-9,-7}},
    {16,{-157,-24,22},{182,-101,-27}},
    {17.5f,{143,-102,-53},{199,-37,7}},
    {18.7f,{111,-88,75},{156,-81,58}},
    {19.7f,{72,-83,76},{124,-94,79}},
    {20.3f,{-129,-62,35},{78,-142,19}},
    {20.8f,{-99,-92,51},{90,-102,76}},
    {21.56f,{-142,-37,21},{110,-98,60}},
    {22.3f,{-99,-29,36},{79,-99,74}},
    {23.3f,{-95,-25,50},{78,-103,22}},
    {24.1f,{-121,-41,23},{97,-12,111}},
    {24.7f,{-105,-39,43},{134,-41,60}},
    {25.48f,{-112,-25,14},{90,-132,63}},
    {26.1f,{-103,-43,26},{125,-154,29}},
    {26.92f,{-116,-73,18},{106,-146,35}},
    {27.58f,{-109,-48,54},{172,-112,18}},
    {28.06f,{33,22,128},{100,6,125}},
    {28.55f,{78,-62,47},{151,-130,41}},
    {28.97f,{109,-188,3},{9,-181,-93}},
    {29.4f,{-121,-68,81},{-69,-92,71}},
    {30.01f,{-151,-49,-4},{115,-24,72}},
    {30.62f,{-95,-66,45},{135,-45,-12}},
    {31.3f,{-121,-26,21},{121,-57,19}}
};
}

void Model::nymphStage(const Rig& r) {
    using namespace summer;
    const auto& s=summerPose;
    float t=s.t,w=s.weight;
    bool seat=s.scene==Scene::NymphSwing,protect=s.scene==Scene::NymphWard;
    P waist=local(r.belt);
    Rotation view(-r.yaw);
    if(seat)nymphVines(waist);
    float passage=seat?ramp(t,18.1f,18.9f):0;
    P ring{};
    if(passage>0){
        // The fairies carry the ring by its crown. One hand catches it
        // at three o'clock, the other takes its top just before landing.
        float catchUp=ramp(t,18.92f,19.57f);
        P start=waist+view.yaw({194-45*ramp(t,18.1f,18.91f),-113+12*std::sin(5*t),72});
        float handoff=ramp(t,30.02f,30.38f);
        float land=ramp(t,30.34f,31.22f);
        Rotation yaw(blend(-.58f*r.yaw,-10,land));
        Rotation roll(blend(4*std::sin(4*t),2.1f*std::sin(stageTime*2.06f)-4,land));
        Rotation pitch(w*(6+6*std::sin(4*t)));
        auto orient=[&](P p){return roll.roll(pitch.pitch(yaw.yaw(p)));};
        ring=lerp(lerp(start,summerGrip[1]-orient({29,27,-3}),catchUp),summerGrip[0],handoff);
        part(PixelArt::Stage);
        garland([&](P p){return ring+orient(p*passage);},passage);
    }
    part(PixelArt::Filigree);
    auto pair=seat?Track<Pair>(visitors,t):Track<Pair>(summer::flight,t);
    for(int i=0;i<2;++i) {
        float d=i?1.f:-1.f;
        P target=pair(i?&Pair::second:&Pair::first);
        float size=1;
        if(protect) {
            float a=6.2831853f*ramp(t,.26f,2.22f)+.44f*std::sin(t*2.7f);
            target={d*132*std::cos(a),-44-38*d+19*std::sin(t*3+d),d*121*std::sin(a)};
        } else if(seat){
            size=1-.96f*window(t,12.94f,13.57f,18.06f,18.81f);
            target=lerp(target,turn.yaw(ring-waist)+P{d*13,-5,0},window(t,18.12f,18.9f,19.45f,20.21f));
            if(!i)target=lerp(target,turn.yaw(summerGrip[0]-waist)+P{-15,-16,0},
                             window(t,22.99f,23.74f,23.95f,24.58f));
        }
        float drift=window(t,seat?18.03f:7.35f,seat?18.9f:8.05f,seat?29.8f:11.48f,seat?30.7f:11.9f);
        target.y+=drift*5*std::sin(t*5.1f+d);
        P pos=lerp(hover[i],waist+view.yaw(target),w);
        if(size>.1f){
            float bank=w*(d*13+16*std::sin(3.7f*t+d));
            float beat=stageTime+d+w*.21f*std::sin(5*t+d);
            fairy(pos,(1.03f+.35f*w)*size,beat,bank);
            glow(rotate(pos),19,18,w*.17f*size,0xfffffbc1);
        }
    }
    if(protect)nymphShield(t);
    else nymphLights(t);
}

// A curved flowering bough carries the seat. Each growing vine passes
// through the palm until that hand reaches for the visiting fairy.
void Model::nymphVines(P waist) {
    using summer::lerp;
    using summer::window;
    const auto& s=summerPose;
    const float t=s.t,open=window(t,12.52f,13.36f,29.33f,30.78f);
    if(open<.014f)return;
    Rotation view=turn;view.s=-view.s;
    float trail=summer::ramp(t,28.55f,29.7f);
    P origin=waist+view.yaw({-109*trail,17*trail,-107*trail});
    auto blossom=[&](P p,float rad,float phase) {
        P normal=view.yaw({.25f*std::sin(phase),-.3f,1});
        for(int i=0;i<5;++i) {
            float a=i*tau*.2f+phase;
            P v=view.yaw({std::sin(a),std::cos(a),.2f});
            P across=normal.cross(v).normal();
            P tip=p+v*rad;
            P mid=p+v*(rad*.63f)+normal*(rad*.15f);
            for(float sign:{-1.f,1.f}){
                P sidePoint=p+v*(rad*.56f)+across*(sign*.39f*rad);
                P corner=p+v*(rad*.9f)+across*(sign*.24f*rad);
                facet(p,sidePoint,mid,0xf7c8ba,1+sign*.1f);
                facet(mid,sidePoint,corner,0xffe1cf);
                facet(mid,corner,tip,0xfffcf0);
            }
        }
        oval(p+normal*2,P{.24f,.24f,.24f}*rad,0xffcb57);
    };
    part(PixelArt::Filigree);
    for(int j=0;j<2;++j) {
        const float d=j?1.f:-1.f;
        auto seat=[&](float u){
            return origin+P{d*82*u,47-18*u*u+1.6f*std::sin(u*13),-5+9*u};
        };
        for(int i=1;i<=13;++i) {
            float u=i/13.f*open;
            P a=seat((i-1)/13.f*open),b=seat(u);
            thread(a,b,(7-3*u)*open,0x624437);
            thread(a+P{0,-3,3},b+P{0,-3,3},2.2f*open,0xb38445);
            if(i<6)continue;
            float f=std::sin(i*13.7f+d);
            leaf(b,b+P{22*d,17*f,13}*open,{3,6*open,1},i%2?0x2c8552:0x90c94b);
            leaf(b,b+P{12*d*f,19,-12}*open,{6*open,1,4},i%2?0x468237:0x76ae5b);
            if(i%3==0)blossom(b+P{3*d,3,12},open*(15+2*f),u);
        }
        P root=seat(open);
        float hold=j?window(t,12.78f,13.2f,18.65f,19.13f):
            window(t,12.86f,13.29f,14.31f,15.12f)+window(t,16.51f,17.06f,18.06f,18.69f)
            +window(t,28.04f,28.5f,28.94f,29.28f);
        P gripPoint=lerp(root+P{d*3,-52,-11},summerGrip[j],hold);
        P top=root+P{d*76,-290,14-124*s.pendulum}*open;
        float arc=std::clamp((root.y-gripPoint.y)/286,.05f,.54f);
        auto vine=[&](float u) {
            float k=std::abs(u-arc);
            float ripple=std::sin(16*u+3*t+d)*summer::ramp(k,0,.2f);
            P normal=lerp(root,top,u);
            P offset=gripPoint-lerp(root,top,arc);
            float pull=u<arc?smooth(u/arc):smooth((1-u)/(1-arc));
            return normal+offset*pull+P{4*ripple,0,5*ripple};
        };
        P old=root,oldTwist=root;
        for(int i=1;i<=46;++i) {
            float u=i/46.f,a=54*u+d+.27f*t;
            P p=vine(u);
            float size=open*(1-smooth((u-.79f)*4.8f));
            if(size<.085f)break;
            P wrap=p+P{5*std::sin(a),0,5*std::cos(a)}*size;
            thread(old,p,3.1f*size,i%5?0x765137:0x87643b);
            thread(oldTwist,wrap,1.68f*size,i%7?0x428748:0xb5d365);
            if(i%3==2 && size>.14f){
                float h=i%2?d:-d;
                P v=wrap+P{h*(10+6*std::cos(a)),14*std::sin(a),12}*size;
                leaf(wrap,v,view.yaw({2,6,2})*size,i%2?0x418950:0x7dac40);
                if(i%9==5)blossom(wrap,7*size,a);
                if(i%12==2)thread(wrap,wrap+P{-2,19,4}*size,.8f,0xffca67);
            }
            old=p;oldTwist=wrap;
        }
    }
}
void Model::nymphLights(float t){
    using summer::ramp;
    using summer::window;
    const auto& s=summerPose;
    const bool entry=s.scene==Scene::NymphEntry;
    const float w=s.weight;
    // The landing ring is almost flat on the ground. Two asymmetrical
    // wisps coil from there around the waist, trailing the turn by 0.14 s.
    float age=entry?t-9.86f:t-29.19f;
    float pool=window(age,0,.47f,entry?1.59f:.97f,entry?2.58f:1.76f);
    float time=age-(entry?1.52f:0);
    float coil=window(time,0,.51f,1.13f,1.67f);
    if(pool>0){
        glow({95,470,0},140,22,.42f*pool,0xffbff780);
        glow({95,468,85},67,11,.78f*pool,0xffffffe1);
        for(int i=0;i<67;++i){
            float a=i*tau/67+age*4;
            float stretch=30+73*ramp(age,.03f,.86f)+6*std::sin(3*a+age);
            float depthHere=std::cos(a);
            P p={95+stretch*std::sin(a),467+9*depthHere,stretch*depthHere};
            float light=pool*(.7f+.27f*std::sin(2*a+age*6));
            glow(p,12,4,.52f*light,0xffe1ff9a);
            if(i%3==1)glow(p,5,3,.68f*light,0xfffffeee);
        }
    }
    for(int band=0;band<2;++band){
        float strength=band?coil:window(age,.11f,.48f,.75f,1.36f);
        if(strength<.005f)continue;
        for(int i=0;i<86;++i){
            float u=i/86.f,head=band?time:age-.11f;
            float progress=head-.71f*u;
            if(progress<=0)break;
            float a=progress*(band?6.28f:7.2f)+(band?.33f:1.12f);
            float r=36+(band?142:75)*ramp(progress,0,.56f);
            float h=band?272*ramp(progress,0,1.13f):102*ramp(progress,0,1.08f);
            float light=strength*(1-u)*(1-u*.66f);
            P p={95+r*std::sin(a),462-h+10*std::cos(a+3*u),r*std::cos(a)};
            glow(p,23,11,.19f*light,0xff9aff5a);
            glow(p,14,4,.60f*light,0xfffdffb3);
            if(i%2==0)glow(p+P{0,6+6*std::sin(4*u),0},10,3,.34f*light,0xffffdc5c);
        }
    }
    // Petals and gold pollen pass behind the head. Phase offsets keep
    // their motion deterministic on replay, independent of render rate.
    Rotation view=turn;view.s=-view.s;
    float speed=entry?1.28f:.69f;
    for(int j=0;j<29;++j){
        float a=2.4f*j+t*speed,cycle=std::fmod(.618034f*j+t*(.149f+.021f*(j%4)),1.f);
        float alpha=w*window(cycle,0,.19f,.78f,1);
        if(alpha<.04f)continue;
        // The incoming dancer travels through the pollen, which stays
        // in the scene instead of crossing the edge along with her.
        float x=((j+j/4)%2?-1.f:1.f)*(125+51*std::sin(a*.51f))+(j%3?28:6)*std::cos(a);
        x-=.88f*s.slide/s.zoom;
        P p={95+x,455-388*cycle,79*std::cos(a)};
        float glint=alpha*(.64f+.36f*std::cos(a*4));
        glow(p,14,13,glint*.29f,0xffffdd84);
        glow(p,4,4,glint,0xfffff6c3);
        if(j%4==0){
            float size=(entry?11.8f:7.9f)*alpha;
            P pos=pivot+view.yaw(p-pivot);
            if(size>1.2f) {
                for(int k=0;k<5;++k){
                    float q=a+k*tau*.2f;
                    P petal=pos+view.yaw({std::sin(q),std::cos(q),0})*(size*.52f);
                    oval(petal,P{.53f,.49f,.35f}*size,j%8?0xffeae6:0xfffcde);
                }
                oval(pos+view.yaw({0,0,2}),P{.32f,.31f,.37f}*size,0xffba4d);
            }
        } else if(j%5==0){
            P v=pivot+view.yaw(p-pivot);
            leaf(v,v+view.yaw({8*std::cos(a),11*std::sin(a),5})*alpha,
                 view.yaw({4*std::sin(a),-3*std::cos(a),1})*alpha,j%2?0xc6e969:0x86cf52);
        }
    }
    // A fairy alights in the wreath, then darts away (23.7–24.8 s).
    if(!entry){
        float charge=window(t,23.41f,23.78f,23.97f,24.57f);
        glow(rotate(summerGrip[0])+P{0,-9,18},47,37,.88f*charge,0xffdcff99);
        if(t>23.64f && t<25.05f)for(int j=0;j<43;++j){
            float u=j/43.f,v=t-23.64f-.65f*u;
            float a=7.4f*v;
            P p={95+133*std::sin(a),201+52*v,112*std::cos(a)};
            float strength=(1-u)*window(v,0,.2f,.66f,1);
            glow(p,17,6,strength*.38f,0xffccff8b);
            glow(p,12,3,strength*.59f,0xfffff9b3);
        }
    }
}

// Refracted arcs around a mostly clear centre, like the shield at 35.5 s.
// Compose premultiplied coverage directly on the sprite. Pixels outside
// the rim remain transparent even when several companions are on screen.
void Model::nymphShield(float t) {
    using summer::ramp;
    using summer::window;
    const float birth=ramp(t,.52f,1.86f),release=ramp(t,4.27f,5.38f);
    if(birth<=0 || release>=1)return;
    const float radius=257+7*release+2.5f*std::sin(4*t);
    float k=scale*ratio,px=radius*k;
    auto center=project({{95,230,0}});
    const float cx=center.x,cy=center.y;
    float edge=1.023f*px;
    int left=std::max(1,int(cx-edge)),right=std::min(side-2,int(cx+edge));
    float a=std::sin(t*2.5f),b=std::cos(t*2.5f);
    const float opacity=window(t,.52f,1.03f,4.6f,5.38f);
    for(int y=std::max(1,int(cy-edge));y<=std::min(side-2,int(cy+edge));++y) {
        float v=(y+.5f-cy)/px;
        float front=smooth(5*(v-1.08f+birth*2.36f))*smooth(6*(1.27f-v-release*2.32f));
        if(front<.005f)continue;
        for(int x=left;x<=right;++x){
            float u=(x+.5f-cx)/px,d=u*u+v*v;
            if(d>1.034f)continue;
            int i=y*side+x;
            float rim=smooth((d-.57f)/.43f);
            float ray=u*a+v*b;
            float line=1-std::min(1.f,std::abs(d-.99f)*38);
            float arc=1-std::min(1.f,std::abs(d+.28f*ray-.79f)*19);
            float gleam=(line*.5f+.14f)*rim+.34f*arc*rim+.22f*rim*ray*ray;
            float alpha=opacity*front*(gleam+.057f*d)*smooth((1.034f-d)*24);
            if(rgba[i]>>24)alpha*=.25f;
            unsigned cover=unsigned(std::clamp(alpha,0.f,1.f)*255);
            if(!cover)continue;
            unsigned old=rgba[i],c=ray>0?0xffffe1bd:0xfffff0de;
            auto ch=[&](int j){return ((((old>>j)&255)*(255-cover)+((c>>j)&255)*cover)/255)<<j;};
            rgba[i]=ch(24)|ch(16)|ch(8)|ch(0);
            pixel->samples[i]=PixelArt::Filigree;
        }
    }
    // A single bright leading point draws the orbit as it closes.
    for(int j=0;j<46;++j){
        float u=j/46.f,phase=(birth-.29f*u)*8.8f+release*3.6f;
        float h=-1+2*birth+.34f*u;
        float strength=opacity*(1-u)*(1-ramp(t,1.6f,2.2f));
        if(strength<=.02f)break;
        float span=radius*std::sqrt(std::max(0.f,1-h*h));
        P point={95+span*std::sin(phase),230-radius*std::min(1.f,h),span*std::cos(phase)};
        glow(point,19-9*u,14-7*u,.44f*strength,0xffffcf91);
        glow(point,8-3*u,6-2*u,.84f*strength,0xfffff6db);
    }
    for(int j=0;j<8;++j){
        float arc=t*.76f+j*2.4f;
        P spark={95+radius*.978f*std::cos(arc),230+radius*.978f*std::sin(arc),4};
        float strength=opacity*(.5f+.5f*std::cos(t*6+j))*ramp(t,1.49f,2.07f);
        glow(spark,5,13,strength,0xfffff7da);
        glow(spark,14,4,strength,0xffffdd9c);
    }
}
