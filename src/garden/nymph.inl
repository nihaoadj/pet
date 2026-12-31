// Nymph award dress. All anchors are on the same rig as the two other
// costumes. Folded leaves and wings are two-sided, including in profile.
namespace {
constexpr unsigned gilt=0xffcf68,ivory=0xfffef1,fern=0x57a34a,celadon=0xafe36d;
}

void Model::leaf(P base,P tip,P width,unsigned color) {
    P mid=base+(tip-base)*.44f;
    P vein=mid+width.cross(tip-base).normal()*(width.length()*.55f);
    for(float s:{-1.f,1.f}) {
        P corner=mid+width*s;
        facet(base,corner,vein,color,.86f+s*.18f);
        facet(vein,corner,tip,color,1.04f+s*.15f);
    }
}

#include "nymph_face.inl"

// Rolled, overlapping petals. Transport the rose with its supporting
// surface rather than facing the camera during a spin.
void Model::rosette(P center,P normal,float size,unsigned shadow,unsigned light) {
    P z=normal.normal(),x=P{0,1,0}.cross(z).normal(),y=z.cross(x);
    auto petal=[&](float a,float r,float h) {
        return center+(x*(std::cos(a)*r)+y*(std::sin(a)*r)+z*h)*size;
    };
    for(int row=0;row<3;++row) {
        int count=6-row;
        float radius=1-.28f*row;
        for(int i=0;i<count;++i) {
            float a=tau*i/count+.85f*row;
            P inner=petal(a,radius*.32f,.22f*row);
            P prev=petal(a-.83f,radius*.73f,.14f+.23f*row);
            for(int j=1;j<=5;++j) {
                float t=j*.2f,round=4*t*(1-t);
                P edge=petal(a+(t-.5f)*(1.65f+.16f*row),radius*(.7f+.33f*round),.14f+.23f*row+.21f*round);
                facet(inner,prev,edge,mixRGB(shadow,light,.19f+.49f*round+.12f*std::sin(a)));
                thread(prev,edge,std::max(.6f,size*.072f),light);
                prev=edge;
            }
        }
    }
    oval(center+z*(size*.73f),P{.21f,.18f,.2f}*size,shadow);
    oval(center+z*(size*.86f)-x*(.06f*size),P{.12f,.1f,.1f}*size,light);
}

void Model::fairy(P center,float size,float beat,float bank) {
    // Orient the silhouettes toward the camera while orbiting in depth.
    Rotation facing=turn;
    facing.s=-facing.s;
    Rotation banked(bank);
    auto at=[&](float x,float y,float z){return center+facing.yaw(banked.roll({x*size,y*size,z*size}));};
    float span=19+6*std::sin(beat*9);
    for(float s:{-1.f,1.f}) {
        P root=at(0,-3,-2);
        if(summerPose.weight>0 && size>.24f) {
            // Two folded, translucent-looking lobes. The bent tip trails
            // the root as the companion banks on the way around her bun.
            float flap=std::sin(beat*11+s*.24f),trail=std::sin(beat*11+s*.24f-.8f);
            for(int l=0;l<2;++l){
                P tip=l?at(s*(17-3*flap),7+6*trail,-5):
                    at(s*(21+6*trail),-27+8*flap-3*s,-7+6*trail);
                P dir=tip-root;
                P width=dir.cross(facing.yaw({0,0,1})).normal()*size;
                P mid=root+dir*.44f+facing.yaw({0,-3*flap,3*size});
                for(float v:{-1.f,1.f}){
                    P a=mid+width*(v*(l?3.3f:5.7f)),b=mid+dir*.28f+width*(v*(l?1.1f:2.8f));
                    facet(root,mid,a,0xc5e4de,.95f+.09f*v);
                    facet(a,mid,b,0xe2f2e6);
                    facet(b,mid,tip,ivory);
                }
                thread(root,mid,.7f*size,ivory);
                thread(mid,tip,.57f*size,ivory);
            }
        } else {
            leaf(root,at(s*span,-24-3*s,-3),at(s*4,4,0)-center,0xd6ede6);
            leaf(root,at(s*14,6,-4),at(s*2,-3,0)-center,0xc6ddd9);
            thread(root,at(s*span,-24-3*s,-3),size*.83f,ivory);
        }
        thread(at(0,-3,0),at(s*14,1-4*s,2),size*1.25f,ivory);
    }
    oval(at(0,-10,1),P{5.8f,5.5f,5}*size,ivory);
    oval(at(0,-2,1),P{3,6,3}*size,ivory);
    facet(at(0,-1,2),at(-7,11,1),at(6,9,1),ivory);
    thread(at(0,6,1),at(3,18,0),size*1.35f,ivory);
    thread(at(-2,7,1),at(-8,14,0),size*1.2f,ivory);
    for(float s:{-1.f,1.f}) {
        P p=at(s*16,10+7*std::sin(beat*3+s),1);
        thread(p-P{0,3,0}*size,p+P{0,3,0}*size,size,0xffef9b);
        thread(p-P{2,0,0}*size,p+P{2,0,0}*size,size,ivory);
    }
}

template<class Transform> void Model::garland(Transform at,float k) {
    auto stem=[&](int i) {
        float a=tau*i/24;
        return at({29*std::sin(a),27-27*std::cos(a),3*std::sin(3*a)});
    };
    for(int j=0;j<24;++j) {
        thread(stem(j),stem(j+1),k*2.1f,j%3?0x95602a:0xb68d41);
        P front=at({0,0,2})-at({0,0,0});
        thread(stem(j)+front,stem(j+1)+front,k*.98f,j%2?0xd9ac53:0xac7c35);
        if(j>=6 && j<=18) {
            P p=stem(j);
            float d=j<12?1.f:-1.f;
            leaf(p,p+P{14*d,11,3}*k,P{4,-3*d,0}*k,j%2?0x34975f:celadon);
            leaf(p,p+P{-9*d,15,1}*k,P{4,2*d,0}*k,j%2?0x71c044:0x24825a);
            if(j%3==1)flower(p+front,4.9f*k,j==10?0xffb6ae:ivory,gilt);
            if(j==7 || j==15) {
                P q=p+P{-5*d,7,4}*k;
                thread(p,q,k*1.8f,fern);
                for(int n=-1;n<=1;++n)
                    leaf(q,q+P{6*n-5*d,12.f-2*std::abs(n),2}*k,P{2.8f,1,0}*k,n?0x92cafa:0xc3ddff);
            }
        }
    }
    fairy(at({0,36+3*std::sin(stageTime*2),3}),k*.62f,stageTime);
}

template<class Top,class Skirt> void Model::nymphOutfit(Top top,Skirt skirt,const Rig& r) {
    // One continuous surface from inside the jaw to the bodice. Follow
    // the skull at the nape and the moving shoulder plane at the clavicles.
    // Set the nape back from the chin. The near side of the neck then
    // stays behind the jaw as the face turns away from the shoulders.
    const auto pose=nymphPose(r);
    struct Section {float y,rx,rz,center,follow,light;};
    static constexpr Section rows[]{
        { 94,10.2f,11,1,1,.88f},{101,9.8f,11,-1.8f,.93f,.87f},
        {107,9.65f,10.8f,-3.2f,.81f,.82f},{110,9.5f,10.6f,-3.4f,.7f,.80f},
        {113,9.65f,10.9f,-3.3f,.58f,.86f},{116,9.9f,11.5f,-2.6f,.41f,.92f},
        {119,12.5f,12.4f,-1.6f,.19f,.95f},{121,17,13,-.65f,.03f,.97f},
        {123,23,14,0,0,.94f},{126,29,15,0,0,1.03f},
        {132,35,17,0,0,1.05f},{145,31,19,0,0,1.06f},
        {156,29,22,0,0,1.06f},{171,25,18,0,0,1.05f}
    };
    auto contour=[&](int i,float x,float z) {
        auto row=rows[i];
        // Keep the throat under the chin when seen at an angle, without
        // moving the nape or the collar forward with it.
        float throat=smooth((row.y-94)/7)*smooth((120-row.y)/6);
        float reach=5.6f+6.8f*r.gait.weight;
        float dx=row.rx*x,dz=row.center+row.rz*z+reach*throat*smooth((z+.26f)/.9f);
        P shoulder=top({95+dx,row.y,dz});
        P head=pose({dx,row.y-110.25f,dz});
        return shoulder+(head-shoulder)*row.follow;
    };
    part(PixelArt::Neck);
    surface<32>(int(std::size(rows)),nymphSkin,[&](int i,float x,float z){
        float nape=smooth((121-rows[i].y)/6)*smooth((.64f-z)/.88f);
        return Mapped{contour(i,x,z),0,0,rows[i].light+.045f*z-.032f*x-(.25f-.08f*r.gait.weight)*nape};
    });
    part(PixelArt::Stage);
    // Register the V-neck to the embroidery, keeping the bare triangle
    // between the shoulder blades. The texture follows the chest twist.
    lathe<44>({{143,95,31,22},{151,95,32,24},{157,95,32,25},{163,95,31,24},
               {170,95,29,22},{179,95,26,20},{187,95,24,18},{199,95,22,17},
               {206,95,24,20},{214,95,28,23}},nymphCloth,[&](P p,float x,float z){
        float cut=z>0?18.f:27.f;
        p.y+=smooth((173-p.y)/30)*cut*(1-smooth(std::abs(x)/.92f));
        float v=std::clamp(104+(p.y-154)*2.23f,85.f,223.f);
        float u=148+.1f*(v-104)+x*(53-.09f*(v-104));
        if(z<0){u=158+37*x;v=142+(p.y-153)*1.41f;}
        float light=.77f+.22f*std::abs(z)-.10f*x+.06f*std::cos(x*12);
        return Mapped{top(p),texX+u,texY+bodice+v,light};
    });
    // Slide the pearl loop along the same rings. Its front rests below
    // the throat while the clasp follows the nape through a nod.
    auto beadAt=[&](int j) {
        // Even angular steps would leave spaces between the front beads
        // where the clavicle is twice as wide as the nape.
        constexpr float offsets[]{0,.16f,.33f,.535f,.755f,.934f,1,.94f,.805f,.60f,.41f,.21f,0};
        int k=j>12?24-j:j;
        float x=offsets[k]*(j>12?-1:1);
        float z=std::sqrt(1-x*x)*(k>6?-1:1);
        float c=std::cos(tau*k/24);
        float y=119.8f+5.35f*c-.85f*(1-c*c);
        int i=3;
        while(rows[i+1].y<y)++i;
        float t=(y-rows[i].y)/(rows[i+1].y-rows[i].y);
        P lo=contour(i,x,z),hi=contour(i+1,x,z);
        P center=contour(i,0,0);
        return lo+(hi-lo)*t+(lo-center).normal()*1.35f;
    };
    P bead=beadAt(0);
    for(int j=0;j<24;++j) {
        P next=beadAt(j+1);
        thread(bead,next,.95f,0xc4dbca);
        oval(bead+P{0,.65f,0},{2.23f,2.23f,2.23f},0x8f9c95);
        oval(bead+P{0,-.28f,0},{2.16f,2.16f,2.16f},0xf3fff7);
        bead=next;
    }
    for(float s:{-1.f,1.f}) {
        auto at=[&](float x,float y,float z){return top({95+s*x,y,z});};
        P clasp=at(15,125,13);
        thread(beadAt(s<0?19:5),clasp,1.6f,fern);
        thread(at(0,138,21),clasp,1.25f,0xc8a64c);
        leaf(clasp,at(20,130,15),at(2,-1,0)-at(0,0,0),0xa5d354);
        oval(clasp,{2.5f,2.5f,2.5f},ivory);
        thread(at(9,130,18),at(10,134,20),.91f,0xe8ba53);
        oval(at(10,134,20),{1.7f,2.2f,1.7f},0xffebb2);
        // White wildflowers along the neckline and folded cap sleeves.
        for(int j=0;j<5;++j) {
            float t=float(j);
            P p=at(9+5*t,155-6*t,25-2.5f*t);
            leaf(p,at(15+5*t,144-5*t,23-3*t),at(3,2,0)-at(0,0,0),j%2?0x73c440:0xbfe465);
            if(j>=2 && j!=3)flower(p,4.25f,ivory,0xe7b13c);
            P base=at(3,199-7.6f*t,20+1.37f*t);
            P tip=at(11+t*2,189-8*t,18+1.1f*t);
            leaf(base,tip,at(2.7f,2,0)-at(0,0,0),j%2?0x65bc64:0x9cda64);
            thread(base,tip,.69f,0xd1e468);
            P back=at(24-4*t,138+7*t,-12-2.35f*t);
            leaf(back,at(31-4*t,128+7*t,-6-2.5f*t),at(3,3,0)-at(0,0,0),j%2?0x60b055:0xb5df66);
            if(j==1)flower(back,4.7f,s>0?0xff958e:ivory,gilt);
        }
        leaf(at(21,131,9),at(30,117,9),at(4,3,0)-at(0,0,0),0x6eb648);
        leaf(at(24,129,7),at(40,122,5),at(2,4,0)-at(0,0,0),0x91d555);
        flower(at(29,134,17),4.8f,ivory,0xffbf3b);
        if(s<0)rosette(at(24,127,15),at(1,-3,7)-at(0,0,0),6.5f,0xb94f42,0xffb49f);
        thread(at(0,129,-17),at(17,120,-12),1.1f,fern);
        thread(at(0,129,-17),at(0,141,-21),.95f,gilt);
        thread(at(22,131,-15),at(12,149,-22),1.5f,fern);
        thread(at(12,149,-22),at(0,162,-24),1.6f,0xafd754);
        leaf(at(12,149,-22),at(12,134,-20),at(3,2,0)-at(0,0,0),0xa8db6c);
        flower(at(17,142,-21),4,s>0?0xffad8c:0xfff28c,0xe5bd49);
        leaf(at(1,205,22),at(19,194,12),at(1,3,0)-at(0,0,0),gilt);
    }
    leaf(top({95,131,-17}),top({95,144,-22}),P{2.6f,0,0},fern);
    flower(top({95,137,21}),5.4f,0xcb893b,gilt);
    flower(top({95,137,23}),4.1f,ivory,0xffb683);
    thread(top({95,139,22}),top({95,147,25}),1.1f,gilt);
    oval(top({95,147,25}),{2.8f,4.4f,2.7f},0xa14690);
    oval(top({94,146,27}),{1.1f,1.6f,1.2f},0xfdd3fb);
    rosette(top({78,154,22}),top({78,154,24})-top({79,155,18}),12.6f,0xd17817,0xffeb82);
    rosette(top({67,148,19}),top({67,148,23})-top({67,148,18}),4.8f,0xe67b56,0xffd3ac);

    const auto& g=r.gait;
    float lift[2]{};
    if(g.weight>0)for(int i=0;i<2;++i) {
        float z=g.run?runLeg(r,i).knee.z:g.foot[i].kneeZ;
        lift[i]=g.weight*std::max(0.f,z-4);
    }
    // Three increasingly long tiers. The lowest has a short front and
    // a split, trailing back. Lift only the panel above the forward knee.
    const float wind=g.weight*(g.run?1.f:.36f);
    const auto& show=summerPose;
    const summer::SwingDrape drape(show,stageTime);
    Rotation drag[11];
    if(show.lag)for(int i=0;i<=10;++i)drag[i]=Rotation(show.lag*i*i*.01f);
    auto panel=[&](int layer,float a,float t,float offset=0.f){
        if(show.seat==1)return skirt(drape.point(layer,a,t,offset));
        float x=std::sin(a),z=std::cos(a),fold=std::cos(12*a+layer*.9f+t*.42f);
        float back=1-smooth((z+.08f)*1.21f);
        float flutter=std::sin(stageTime*2.6f-3*t+3*a);
        float kick=blend(lift[0],lift[1],smooth(.5f+x))*.38f+.62f*std::max(lift[0],lift[1]);
        kick=std::min(kick,80.f)*smooth(z+.23f);
        float train=back+(1-back)*smooth((-x+.28f)*2.32f)*.75f*(1-wind);
        float fall=layer==0?50.f:layer==1?84.f:90+112*train;
        float start=200.f,waist=23.4f;
        float flare=layer==0?33.f:layer==1?43.f:44+13*back;
        float swing=t*t*(layer==2?1.f:layer==1?.24f:.10f);
        float rad=waist+(flare+5.7f*fold)*std::sin(t*1.43f)+offset+swing*(3*flutter+wind*9);
        float drop=fall+fold*(layer==2?5.f:3.f)+6*std::sin(3*a)+flutter*3;
        float y=start+drop*t-(t*t*(.22f*kick+wind*5)+swing*wind*back*(84+8*g.trail));
        float depth=z*rad*.87f+kick*t*t*(layer==0?.3f:.73f)-swing*wind*back*(96+13*g.trail);
        float ripple=swing*back*wind*std::sin(stageTime*4+4*a-6*t);
        // The three tiers flare by different amounts. Keep the waist weld
        // fixed and let the twist propagate down to the ribbon tips.
        P p{95+x*rad+5*ripple,y+9*ripple,depth};
        if(show.flare>0){
            float k=show.flare*swing;
            p=p+P{x*50,-34-30*back+6*flutter,z*42-23*back}*k;
        }
        if(show.lag)p=pivot+drag[int(t*10+.5f)].yaw(p-pivot);
        if(show.seat>0)p=summer::lerp(p,drape.point(layer,a,t,offset),show.seat);
        return skirt(p);
    };
    for(int layer=2;layer>=0;--layer) {
        const int intervals=show.seat>0 && layer?18:10;
        auto mesh=[&](int i,float x,float z) {
            float a=std::atan2(x,z),t=intervals==10?i*.1f:float(i)/intervals;
            float fold=std::cos(12*a+layer*.9f+t*.42f);
            float glint=std::max(0.f,std::cos(24*a+layer*1.8f+.6f*t));
            // Mirror the unobstructed pleats around the circumference.
            // The UVs stay on the fabric when a knee pushes it forward.
            float along=.63662f*std::asin(std::sin(3*a+.16f*layer));
            float u=120-6*t+along*(18+t*24);
            float v=layer==0?18+46*t:layer==1?39+81*t:64+151*t;
            float light=.63f+.3f*t+.37f*fold+.17f*glint-.13f*x;
            if(show.seat>0){
                float ridge=std::max(0.f,std::cos(12*a+.9f*layer+.42f*t-.68f));
                float under=smooth(1-std::abs(t-(layer==2?.64f:.53f))/.18f);
                light+=show.seat*(.27f*ridge*ridge-.12f-.32f*under+.08f*std::sin(stageTime*2.6f-3*t+3*a));
            }
            return Mapped{panel(layer,a,t),texX+u,texY+skirtUV+v,light};
        };
        surface<72>(intervals+1,nymphCloth,mesh,72,true);
        for(int j=0;j<72;++j) {
            float a=tau*j/72;
            P hem=panel(layer,a,1);
            thread(hem,panel(layer,a+tau/72,1),.93f,layer==2?0x92d793:0xcfed92);
            if(j%4==0) {
                float t=(j%8)?.85f:.65f;
                P p=panel(layer,a,t,2);
                if(layer==0) {
                    P prev=panel(0,a,.06f,2);
                    for(int v=1;v<=4;++v) {
                        P q=panel(0,a,v*t*.25f,2);
                        thread(prev,q,1,gilt);
                        prev=q;
                    }
                    oval(p,{2.5f,3.5f,2.5f},gilt);
                    oval(panel(layer,a,t,4),{1.6f,2.35f,1.6f},0x4783af);
                } else if(j%8==0)flower(p,2.9f,j%12?ivory:0xb8ebff,gilt);
            }
            if(j%3==1) {
                P p=panel(layer,a,.44f+.07f*(j%7),2);
                oval(p,{1.1f,1.55f,1.1f},j%2?ivory:0xbbf8ee);
            }
        }
        // Each ribbon follows the hem tangent before gradually narrowing.
        // Keep its width independent of the change in hem length at the slit.
        if(layer==2)for(int k=0;k<15;++k) {
            float a=1.06f+k*(tau-2.12f)/14;
            float sway=std::sin(2.6f*stageTime+.8f*k);
            P p=panel(2,a,.85f,1),q=panel(2,a,1,1);
            P tip=q+(q-p)*(.39f+.21f*std::cos(2.5f*k))+P{5*sway,2,-wind*(12+4*sway)};
            if(show.seat>0) {
                float flow=std::sin(stageTime*3+1.42f*k);
                tip=tip+P{8*sway,10-14*drape.extension+6*flow,5+9*drape.extension+6*sway}*show.seat;
            }
            P spread=(panel(2,a+.09f,.94f)-panel(2,a-.09f,.94f)).normal();
            Vertex left{},right{};
            for(int i=0;i<=5;++i) {
                float t=.2f*i;
                P path=cubic(p,q,q+spread*((1.3f+11*show.seat)*sway),tip,t);
                float width=(6.8f+show.seat*2.6f)*(1-t*t);
                auto edge=[&](float s) {
                    float u=91.f+float(k%6)*9+s*4;
                    return project({path+spread*(s*width),texX+u,texY+skirtUV+187+t*32,.91f+.09f*s-.23f*t});
                };
                Vertex a1=edge(-1),b1=edge(1);
                if(i) {
                    triangle(left,right,a1,nymphCloth,true);
                    triangle(right,b1,a1,nymphCloth,true);
                }
                left=a1;right=b1;
            }
        }
        // Fine overhanging leaves on the two sides of the opening.
        // Their bases share the knee fold, their tips twist independently.
        if(layer==2 && show.seat>0)for(float d:{-1.f,1.f})for(int k=0;k<4;++k) {
            float a=d*(.74f+.36f*k)+.04f;
            float beat=2.66f*stageTime+1.74f*k+d;
            float flutter=std::sin(beat);
            float flow=drape.extension+drape.delay;
            float weight=show.seat;
            Vertex prev[3]{};
            for(int i=0;i<=9;++i) {
                float u=i/9.f;
                float stream=u*u;
                float t=.43f+.53f*u;
                float angle=a+.09f*std::sin(beat-2.5f*u)*u;
                float width=.15f*weight*(1-stream);
                Vertex current[3];
                for(int j=0;j<3;++j) {
                    float h=j-1.f;
                    P p=panel(2,angle+h*width,t,weight*(j==1?5.f:2.f));
                    p=p+P{d*(9+7*flutter),18-26*flow+7*std::cos(beat-4*u),9+15*flow}
                        *(stream*weight);
                    float shine=(j==1?.31f:0)+.14f*std::sin(beat-4*u);
                    current[j]=project({p,texX+94+12.f*k+6*h,texY+skirtUV+134+86*u,.82f+shine});
                    if(!i || !j)continue;
                    triangle(prev[j-1],prev[j],current[j-1],nymphCloth,true);
                    triangle(prev[j],current[j],current[j-1],nymphCloth,true);
                }
                std::copy_n(current,3,prev);
            }
        }
    }
    for(int j=0;j<24;++j) {
        thread(panel(0,tau*j/24,.055f,2),panel(0,tau*(j+1)/24,.055f,2),2.6f,gilt);
        if(!(j%2)) {
            float a=tau*j/24;
            P root=panel(0,a,.064f,3),tip=panel(0,a+.4f,.01f,4);
            leaf(root,tip,P{0,2.6f,0},j%4?0xebbc43:0xffdf82);
        }
    }
    // Asymmetric brooch below the belt. Anchor the stone and all three
    // pendant drops to one panel so they follow the folds on each step.
    P pin=panel(0,.73f,.36f,5);
    for(float s:{-1.f,1.f}) {
        leaf(pin+P{0,-7,4},pin+P{15*s,-24,0},{4*s,3,0},gilt);
        leaf(pin+P{0,10,4},pin+P{17*s,-2,1},{2*s,4,0},gilt);
    }
    oval(pin,{12.2f,14,8},0xb78038);
    oval(pin+P{0,-1,2},{11.5f,13.2f,8},0xffde7d);
    oval(pin+P{1,0,6},{9.1f,10.9f,6},0x289fb1);
    oval(pin+P{2,3,8},{6,6,4},0x57e3e2);
    for(float s:{-1.f,1.f}) {
        P knot=pin+P{9*s,2,10};
        leaf(knot,pin+P{3*s,-6,12},{2*s,-2,0},gilt);
        leaf(knot,pin+P{6*s,9,11},{2*s,1,0},0xeeb345);
    }
    oval(pin+P{-2,-4,12},{2.1f,2.3f,2.1f},ivory);
    oval(pin+P{3,3,13},{1.2f,1.4f,1.3f},0xb8ffff);
    for(int j=-1;j<=1;++j) {
        P p=pin+P{5.f*j,21.f-4*std::abs(j),8};
        thread(pin+P{0,10,5},p,1.2f,gilt);
        oval(p,{2.4f,3.4f,2.4f},j?0x7ddbcf:0x92bffc);
        oval(p+P{-.75f,-.8f,2},{1,1.28f,1},ivory);
    }
    // Hover at the sides most of the time, then trade places periodically.
    float cycle=std::fmod(stageTime,12.f);
    float arc=tau*(smooth((cycle-6.f)/5.8f)+.045f*std::sin(cycle*tau/12));
    for(float s:{-1.f,1.f}) {
        float a=arc+.12f;
        // During the side run the companions bank out in the direction
        // of travel instead of crossing directly through the shoulders.
        float azimuth=a+wind*r.yaw*radians;
        P center=skirt({95+s*126*std::cos(azimuth),151-26*s+13*std::sin(stageTime*2+s),
                        s*112*std::sin(azimuth)});
        if(wind>0) {
            Rotation view(-r.yaw);
            P anchor=local(r.chin,4-21*r.leanBack+wind*g.chest*1.13f);
            P target=anchor+view.yaw({s*112,38+s*36+9*std::sin(stageTime*3+s),-67});
            center=center+(target-center)*smooth(wind);
        }
        // Keep the wing tips below the chin when a turn takes a fairy
        // across the face. Measure in view space so both sides agree.
        P gap=turn.yaw(center-pose({0,0,32}));
        center.y+=smooth((80.f-std::abs(gap.x))/36.f)*std::max(0.f,38.f-gap.y);
        if(summerPose.weight>0)hover[s>0]=center;
        else fairy(center,1.03f,stageTime+s);
    }
}
