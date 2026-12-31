void Model::chuqingProps(const Rig& r) {
    using namespace drizzle;
    float t=rainAge,b=breezeAge,c=chaseAge;
    float weight=actionWeight(t,b,c);
    Rotation undo(-r.yaw);
    auto world=[&](P p){return pivot+undo.yaw(p-pivot);};
    float hands=(1-r.amount)*(1-weight*(t>=0?1-ramp(t,15.98f,16.63f):
        b>=0?window(b,1.74f,2.31f,5.09f,5.77f):0.f));
    float size=r.caseScale*purse(t,c);
    if(size>.005f){
        part(PixelArt::Box);
        P center=lerp(qingPalm[0],lerp(qingPalm[1]-P{9,1,1},(qingPalm[1]+qingPalm[0])*.5f,hands),1-r.amount);
        center=lerp(center,qingPalm[0],freePalm);
        float roll=-4+2*std::sin(stageTime*2.3f)+r.gait.weight*12*r.gait.swing;
        Rotation sway(roll),angle(-63*r.gait.weight);
        auto bag=[&](P p){return center+sway.roll(angle.yaw(p))*size;};
        // Clasp and arched metal handle. The centre of the top edge
        // follows both contacts when the free hand rejoins the grip.
        for(int j=0;j<20;++j){
            auto band=[&](int k){float a=k*tau/40;return bag({-22*std::cos(a),14-15*std::sin(a),0});};
            thread(band(j),band(j+1),1.48f,0xc5a571);
        }
        surface<36>(9,qingSilk,[&](int j,float x,float z){
            constexpr float width[]{0,21,25,27,30,31,28,20,0},y[]{9,10,14,21,33,42,48,51,51};
            float pleat=1.25f*std::sin(14*std::atan2(x,z)+.2f*j);
            float w=width[j];
            return uv(bag({x*w,y[j],z*(.39f*w+pleat)}),235+x*w*.78f,905+.837f*y[j],1.02f);
        });
        part(PixelArt::Filigree);
        for(int j=0;j<18;++j){
            float x=(j-9)*2.72f;
            auto trim=[&](float u,float v){return bag({u,11+v-3*u*u/676,12-.008f*u*u});};
            facet(trim(x,0),trim(x+2.8f,0),trim(x,9),0x86a88a);
            facet(trim(x+2.8f,0),trim(x+2.8f,9),trim(x,9),0x7f9976);
            thread(trim(x,1),trim(x+2.8f,1),.86f,0xf7e4bb);
        }
        for(int j=-2;j<=2;++j) {
            P a=bag({j*9.f,12,13});
            if(j<2)thread(a,bag({j*9.f+9,13,10}),1.33f,0xe6d6a4);
            if(j%2==0)chuqingDaisy(a+P{0,4,0},{0,0,1},3.8f*size);
        }
        chuqingDaisy(bag({-21,19,8}),{-.3f,-.1f,1},11*size);
    }
    if(t>=8.8f && t<16.17f) {
        // A paper parasol with a sliding hub. The ribs keep their length
        // as the paper gathers. The silk changes sides at the actual rim.
        P handle=qingPalm[0];
        auto pose=parasol(r,handle,t);
        P axis=pose.axis;
        P right=undo.yaw(P{0,0,1}).cross(axis).normal(),toward=axis.cross(right);
        float k=pose.scale,spin=pose.spin,open=pose.open,radius=pose.radius,drop=pose.drop;
        P apex=handle+axis*(pose.length*k);
        auto spoke=[&](float a){return right*std::cos(a+spin)+toward*std::sin(a+spin);};
        auto paper=[&](float a,float u,float h=0.f){
            float flute=(1-std::cos(a*24))*(1.02f+2.18f*(1-open));
            return apex+(spoke(a)*(u*(radius-flute))+axis*(h-u*drop+u*(1-u)*14))*k;
        };
        part(PixelArt::Stage);
        capsule(handle-axis*(19*k),apex,2.05f*k,1.84f*k,0x644435);
        capsule(handle-axis*(12*k),handle+axis*(21*k),3.33f*k,2.84f*k,0xb49166);
        capsule(apex-axis*(3*k),apex+axis*(17*k),8*k,5.1f*k,0x90663a);
        capsule(apex,apex+axis*(5*k),14*k,11*k,0xfff5db);
        P slide=apex-axis*(k*(88-29*open));
        capsule(slide-axis*(5*k),slide+axis*(8*k),6*k,6*k,0x51372a);
        for(int i=0;i<24;++i){
            float a=i*tau/24,beta=(i+1)*tau/24;
            for(int j=0;j<2;++j){
                float lo=blend(a,beta,j*.5f),hi=blend(a,beta,(j+1)*.5f);
                P n=(paper(hi,.6f)-paper(lo,.6f)).cross(paper(lo,.8f)-paper(lo,.6f)).normal();
                bool outside=turn.yaw(n).z<0;
                for(int s=0;s<6;++s){
                    float u=s/6.f,v=(s+1)/6.f;
                    unsigned color=outside?mixRGB(0xfffaf2,0xbfb7ad,u*u):0x645e63;
                    float light=(.97f+.045f*j+.065f*std::sin(a+spin))*(outside?1:.94f);
                    facet(paper(lo,u),paper(hi,u),paper(lo,v),color,light);
                    facet(paper(hi,u),paper(lo,v),paper(hi,v),color,light);
                }
                thread(paper(lo,1),paper(hi,1),2.27f*k,0xf7edd8);
            }
            for(int j=0;j<6;++j)thread(paper(a,j/6.f,-2),paper(a,(j+1)/6.f,-2),1.11f*k,0xddc8a6);
            thread(slide,paper(a,.36f,-2),.95f*k,0x46332e);
            capsule(paper(a,.983f,-1),paper(a,1.044f,-1),1.8f*k,1.8f*k,0xf7edd7);
        }
        // Ink leaves and fine stems follow the folds of the canopy.
        part(PixelArt::Filigree);
        for(int j=0;j<7;++j){
            float a=-.92f+j*.138f;
            for(int l=0;l<13;++l){
                auto stem=[&](int m){float u=m/12.f;return paper(a+.21f*u*u+.053f*j*u,.18f+u*.66f,2.15f);};
                thread(stem(l),stem(l+1),.57f*k,0x67605b);
            }
            P base=paper(a+.14f,.57f,3.65f);
            for(int l=0;l<8;++l){
                float v=l/8.f,u=(l+1)/8.f;
                auto edge=[&](float s,float d){
                    return paper(a+.14f+(.68f-.15f*j)*s+.118f*std::sin(3.14f*s)*d,
                            .57f+.31f*s+.032f*j*std::sin(3.14f*s),3.65f);
                };
                unsigned ink=mixRGB(0x928981,0x342f2a,smooth(v+.14f*std::sin(j*3.68f)));
                facet(edge(v,-1),edge(v,1),edge(u,-1),ink);
                facet(edge(v,1),edge(u,-1),edge(u,1),ink);
            }
            if(j%2==0)chuqingDaisy(base+(apex-base)*.44f+axis*3,axis,8*k,true);
        }
    }
    if(!r.amount || r.gait.weight>0 || weight>0) {
        part(PixelArt::Filigree);
        float time=stageTime;
        int count=c>=1 && c<12?8:3;
        P face=rotate(drizzle::head(r,{0,-42,14}));
        for(int j=0;j<count;++j){
            auto path=[&](float a){
                float phase=a*(1.26f+.09f*j)+j*2.49f;
                float h=208+145*std::sin(.73f*phase+j*2)+18*std::cos(phase*2.14f);
                P drift=world({95+103*std::cos(phase),h,97*std::sin(phase)});
                if(j==0 && t>=0){
                    float hover=window(t,8.8f,9.38f,10.52f,11.41f);
                    drift=lerp(drift,qingPalm[1]+P{0,-17-12*std::sin(a*4),9},hover);
                }
                // Pass behind the head, including the trailing motes, so
                // no specular points appear on the eyes or nose.
                P q=rotate(drift);
                float hide=smooth((77-std::abs(q.x-face.x))/24)*smooth((93-std::abs(q.y-face.y))/27);
                q.z=blend(q.z,std::min(q.z,face.z-89),hide);
                return world(q);
            };
            P p=path(time);
            float k=(1-.49f*r.amount)*(.86f+.25f*std::sin(3*time+4*j))*(j>=3?window(c,1,2.56f,10.47f,12):1);
            if(k<.05f)continue;
            chuqingDaisy(p,undo.yaw({.6f*std::sin(time*5+j),.89f*std::cos(4*time+j),.74f}),8.6f*k,true);
            for(int m=0;m<12;++m){
                P q=path(time-m*.043f)+P{2*std::sin(12*time+m*8),1.6f*std::cos(8*time+m*5),0};
                float s=k*(1.64f-.087f*m);
                oval(q,{s,s,s},m%3?0xfbc46d:0xfff6cf);
            }
        }
    }
}
