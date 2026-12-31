// Local coordinates follow the 81.000 s close-up, in a 384 x 320 region
// at (448,32). The included texture is its central 208 x 208 square.
void Model::prepareIdolMap(std::vector<unsigned>& pixels,const std::vector<unsigned>& expression) {
    constexpr int n=idolSize;
    auto base=pixels;
    // Register the standing expression to the two button centres. Bake
    // only the lower face, once, so every head turn uses the same UVs.
    auto sample=[&](float x,float y) {
        float u=std::clamp(x-.5f,0.f,expressionWidth-1.01f);
        float v=std::clamp(y-.5f,0.f,expressionHeight-1.01f);
        const auto* p=expression.data()+int(v)*expressionWidth+int(u);
        return mixRGB(mixRGB(p[0],p[1],u-int(u)),
                      mixRGB(p[expressionWidth],p[expressionWidth+1],u-int(u)),v-int(v));
    };
    for(int i=0;i<n*n;++i) {
        int x=i%n+96,y=i/n+64;
        if(!expression.empty() && y>=198 && x>=150 && x<252) {
            float dx=x+.5f-202.4f,dy=y+.5f-199.5f;
            float u=124.5f+1.427f*(.994f*dx+.106f*dy);
            float v=18.5f+1.427f*(.994f*dy-.106f*dx);
            // Leave the fringe, buttons and curls on the video atlas.
            float bridge=smooth((16-std::abs(dx))/7);
            float mask=smooth((dy-15+15*bridge)/8)*smooth((50-std::abs(dx))/9);
            // Stop at the jaw. Fill the area behind the separately
            // modelled microphone from the unobstructed cheek.
            float edge=std::max(0.f,v-77);
            float left=65+.76f*edge+.017f*edge*edge;
            float mid=124.5f+.08f*(v-18.5f);
            float right=2*mid-left;
            u=std::clamp(u,left,std::max(left,right));
            v=std::min(v,116.f);
            float mic=smooth((u-143)/6)*smooth((v-78)/5);
            unsigned cheek=mixRGB(sample(u,v),sample(2*mid-u,v),mic);
            base[i]=mixRGB(base[i],cheek,mask);
        } else if(x>=211 && y>=246 && x<245) {
            base[i]=pixels[(y-64)*n+std::max(403-x,175)-96];
        }
        // Replace the two cast shadows of the original thorn arcs with
        // nearby braid colours before projecting the separate headdress.
        if(x>=139 && x<270 && y<139) {
            unsigned p=pixels[i];
            int r=(p>>16)&255,b=p&255;
            if(r<143 && b>r-20 && y>76) {
                for(int dy=1;dy<=15;++dy) {
                    unsigned q=pixels[i+n*dy];
                    if(((q>>16)&255)>164 && (q&255)>122){base[i]=q;break;}
                }
            }
        }
    }
    // Enhance contrast along the twisted yarn only. The original cheek
    // gradients must remain soft. Bake the small filter once per process.
    for(int y=3;y<n-3;++y)for(int x=3;x<n-3;++x) {
        int i=y*n+x;
        bool hair=y<118 || x<51 || x>155;
        auto channel=[&](int shift) {
            auto v=[&](int k){return int((base[i+k]>>shift)&255);};
            int local=(4*v(0)+v(1)+v(-1)+v(n)+v(-n)+4)/8;
            int mean=(v(-3)+v(3)+v(-3*n)+v(3*n)+v(-2*n-2)+v(2*n+2)+v(-2*n+2)+v(2*n-2)+4)/8;
            int gain=hair?std::clamp((local-mean)*4/5,-30,18)-7:std::clamp((local-mean)/2,-13,10);
            return unsigned(std::clamp(local+gain,0,255))<<shift;
        };
        pixels[i]=channel(16)|channel(8)|channel(0);
    }
}

auto Model::idolPose(const Rig& r) const {
    const float rest=1-r.amount;
    P chin=local(r.chin,4-21*r.leanBack+r.gait.weight*r.gait.chest*1.13f);
    Rotation roll(r.tilt-1.65f-2.6f*rest),pitch(-r.nod*35),
             yaw(r.look+(r.tilt-r.twist)*.28f+14.4f*rest);
    return [=](P p) {
        return chin+roll.roll(pitch.pitch(yaw.yaw(p-P{201,268,0})))*.518f;
    };
}

void Model::idolHead(const Rig& r) {
    auto at=idolPose(r);
    auto uv=[&](float x,float y,float z) {
        return Mapped{at({x,y-4,z}),texX+x-96.5f,texY+y-64.5f,1};
    };
    // Cross sections through the fringe, eye sockets, cheekbones and
    // mandible. Keep the chin in front of the neck in a three-quarter view.
    struct Section {float y,left,right,front,back,axis;};
    static constexpr Section face[]{
        {73,194,202,9,8,0},{77,177,215,24,20,0},{84,158,231,40,36,0},
        {95,144,250,55,47,0},{107,135,262,66,59,0},{121,129,270,74,67,0},
        {137,125,274,80,73,0},{150,125,278,81,76,0},{164,127,276,80,77,0},
        {174,132,271,77,75,0},{182,137,266,74,71,0},{188,139,263,73,67,0},
        {194,141,261,72,65,1},{199,141,260,71,63,1},{205,141,259,70,60,2},
        {211,142,258,69,56,3},{217,143,256,68,53,4},{222,145,254,67,49,5},
        {226,147,253,66,45,6},{230,149,252,65,40,7},{233,151,251,64,36,8},
        {236,153,250,63,33,9},{240,156,248,61,30,10},{244,159,246,58,27,12},
        {248,163,243,55,24,14},{252,168,239,51,22,16},{256,174,233,46,21,19},
        {260,181,225,39,19,24},{264,188,216,29,18,31},{266,193,210,21,15,38},
        {267.5f,197,205,12,12,44},{268.5f,201,201,0,0,53}
    };
    part(PixelArt::Face);
    surface<64>(int(std::size(face)),idolFace,[&](int j,float x,float z){
        auto row=face[j];
        float u=blend(row.left,row.right,(1+x)*.5f),v=row.y;
        float depth=row.axis+z*row.front;
        auto bell=[](float a,float b){return std::max(0.f,1-a*a-b*b);};
        float dx=u-202;
        // Round enamel buttons with separate relief on a shallow plane.
        float socket=smooth((v-169)/21)*smooth((233-v)/19)*smooth((1-std::abs(x))/.11f);
        depth=blend(depth,71-15*x*x,socket);
        depth+=3.6f*bell((std::abs(dx)-32)/18,(v-200)/18);
        depth+=5*bell(dx/9,(v-219)/19)+4*bell((dx+1)/7,(v-226)/5);
        depth+=2.3f*bell(dx/20,(v-241)/6)+3*bell(dx/17,(v-256)/10);
        depth+=6*bell((u-169)/37,(v-151)/38)+5*bell((u-233)/28,(v-154)/40);
        return uv(u,v,depth);
    },16);
    for(int k=0;k<2;++k) {
        int begin=k?17:0;
        part(k?PixelArt::Face:PixelArt::Yarn);
        surface<32>(k?int(std::size(face))-begin:18,k?idolSkin:0xe695bf,
            [&](int j,float x,float z) {
                auto row=face[begin+j];
                return Mapped{at({blend(row.right,row.left,(x+1)*.5f),
                    row.y-4,row.axis-z*row.back})};
            },8);
    }

    // The temple locks use separate closed volumes, in front of the ears.
    // Their outer tips have a small amount of follow-through on a run.
    auto curl=[&](float cx,float cy,float rx,float ry,float depth,float rz) {
        surface<16>(11,idolFace,[&](int j,float x,float z){
            float t=j*.2f-1,k=std::sqrt(std::max(0.f,1-t*t));
            float drift=r.gait.weight*(1+t)*(2+r.gait.trail);
            return uv(cx+rx*k*x,cy+ry*t,depth+rz*z*k-drift);
        });
    };
    part(PixelArt::Face);
    curl(140,195,12,39,47,11);
    curl(136,219,12,21,51,10);
    curl(146,230,10,12,56,9);
    curl(260,188,13,41,46,11);
    curl(265,208,9,29,49,10);
    curl(258,231,10,16,48,9);
    auto lock=strand(at);
    // Swept, overlapping braids at the back, as seen at 57-60 seconds.
    part(PixelArt::Yarn);
    for(float s:{-1.f,1.f}) {
        for(int j=0;j<6;++j) {
            float t=float(j);
            lock({201+s*4,87+7*t,9-10*t},{201+s*58,76+16*t,-24-8*t},
                 {201+s*98,129+16*t,-82},{201-s*16,175+11*t,-76+9*t},
                 5.4f,j%3==1?0xffbdda:0xe99abe);
            lock({201+s*48,113+14*t,-42},{201+s*32,84+14*t,-80},
                 {201-s*6,103+14*t,-91},{201-s*38,129+14*t,-66},
                 4.7f,j%2?0xffbdda:0xe794bf);
        }
        for(int j=0;j<4;++j) {
            float t=float(j);
            lock({201+s*(40+3*t),103+3*t,28-10*t},{201+s*(84+2*t),124+3*t,31-13*t},
                 {201+s*(84-4*t),174+10*t,-7-13*t},{201+s*47,207+5*t,-45},
                 5,j%2?0xfda5cb:0xffc1e1);
        }
        // Continue the plaits around the temples. In profile these sit
        // between the ear and the camera, with a distinct hooked tip.
        for(int j=0;j<3;++j) {
            float t=float(j);
            lock({201+s*(61+4*t),131+5*t,34-10*t},
                 {201+s*(78+2*t),159,26-7*t},{201+s*(78+2*t),214+13*t,25-9*t},
                 {201+s*(60+2*t),217+9*t,46-9*t},3.14f,j==1?0xffc2e2:0xf497c9);
        }
        // A small upturned hook at the end of each side curl.
        lock({201+s*66,189,28},{201+s*80,235,38},{201+s*53,251,53},
             {201+s*44,230,65},3.25f,0xffadd7);
        lock({201+s*57,176,40},{201+s*71,212,51},{201+s*56,236,63},
             {201+s*46,220,68},2.45f,0xffb7dc);
        part(PixelArt::Stage);
        lock({201+s*66,219,45},{201+s*64,239,54},{201+s*51,251,58},
             {201+s*43,236,60},2.3f,0xffdfaa);
        oval(at({201+s*71,188,3}),{4.8f,9,6},0xffc5c8);
        oval(at({201+s*74,187,4}),{4.35f,6,4.4f},0xdf889b);
        part(PixelArt::Yarn);
    }

    // The photograph and the close-up have different scales. Use points
    // measured on the 534 x 728 standing reference, relative to the eyes,
    // for the independent foreground and rear layers of the headdress.
    auto ref=[](P p) {
        float x=(p.x-256.8f)*1.64f,y=(p.y-149.5f)*1.64f;
        return P{202.4f+.994f*x-.106f*y,199.5f+.106f*x+.994f*y+.024f*(p.z-70),p.z};
    };
    auto pin=[&](P p){return at(ref(p));};
    auto tendril=strand(pin);
    part(PixelArt::Stage);
    tendril({269,78,21},{289,46,12},{247,53,4},{247,70,11},2.66f,0xffabce);
    auto blossom=[&](P p,float size) {
        for(int j=0;j<5;++j) {
            float a=tau*j/5-.17f;
            P q=pin(p+P{std::sin(a),std::cos(a),0}*(size*.62f));
            oval(q,P{.326f,.36f,.32f}*size,j%2?0xff87a5:0xffaac2);
        }
        oval(pin(p+P{0,-1,6}),P{.39f,.395f,.4f}*size,0xffdebe);
        oval(pin(p+P{0,-1,9}),P{.313f,.29f,.31f}*size,0x79ddd3);
        oval(pin(p+P{0,-1,12}),P{.196f,.173f,.195f}*size,0x2b2038);
        oval(pin(p+P{-1.05f,-2,15}),P{.086f,.096f,.08f}*size,0xfff7dd);
    };
    auto arc=[&](P a,P b,P c,P d,float radius,int taper=0,unsigned tone=0) {
        P p=pin(a);
        for(int j=1;j<=12;++j) {
            float t=j/12.f;
            P q=pin(cubic(a,b,c,d,t));
            float k=taper>0?t:taper<0?1-t:0;
            thread(p,q,radius*(1-.8f*k*k),tone?tone:j%6<3?0x252439:0x322e49);
            p=q;
        }
    };
    auto spike=[&](P a,P b) {capsule(pin(a),pin(b),1.95f,.2f,0x24253f);};
    part(PixelArt::Filigree);
    // Two open tips, an outer arc to the right, then the inner fork.
    arc({196,64,22},{217,61,24},{243,69,41},{265,79,60},1.73f,-1);
    spike({233,67,39},{235,62,43});
    arc({265,79,60},{283,86,60},{294,92,55},{303,101,46},2.12f);
    arc({303,101,46},{324,117,31},{336,128,7},{337,139,-3},1.8f);
    arc({337,139,-3},{336,152,-13},{323,155,-26},{299,154,-48},1.78f);
    arc({299,154,-48},{274,150,-102},{234,198,-125},{202,142,-74},1.7f);
    arc({303,101,46},{312,121,35},{337,142,-16},{304,150,-48},1.73f);
    arc({303,101,46},{314,117,27},{318,132,30},{302,143,-1},2.05f);
    arc({283,104,81},{290,103,74},{296,104,62},{303,101,46},1.53f,-1);
    spike({324,117,25},{325,112,27});
    spike({330,151,-22},{333,156,-22});
    // The left loop has two lower stems, a crossing at the flower
    // and a free tip over the forehead instead of a complete ellipse.
    arc({204,143,-38},{190,116,-18},{209,74,12},{226,82,42},1.85f);
    arc({226,82,42},{239,82,64},{254,90,83},{264,98,93},1.8f,1);
    arc({226,82,42},{195,81,32},{176,103,11},{170,114,-2},1.69f);
    arc({170,114,-2},{167,131,-26},{188,136,-37},{204,143,-38},1.65f);
    arc({187,112,10},{187,105,27},{196,94,39},{213,98,64},1.34f,1);
    arc({187,112,10},{184,125,9},{188,138,9},{204,143,-38},1.28f);
    arc({187,112,10},{193,121,14},{196,132,12},{204,143,-38},1.74f);
    arc({207,80,-53},{227,79,-82},{251,92,-105},{273,102,-77},1.38f,-1);
    spike({174,128,-20},{169,130,-20});
    spike({191,94,27},{189,88,26});
    spike({185,100,19},{183,95,20});
    spike({223,82,44},{225,77,47});
    spike({194,137,-29},{193,132,-27});
    spike({181,133,-29},{178,139,-32});
    spike({307,154,-45},{306,160,-44});
    spike({316,136,10},{321,134,14});
    part(PixelArt::Stage);
    blossom({169,114,-2},6.65f);blossom({187,112,10},8.45f);
    blossom({265,79,61},10.6f);blossom({303,101,53},11.1f);
    for(float s:{-1.f,1.f}) {
        auto pos=[&](float x,float y,float z){return P{257+s*x,y,z};};
        // Two small iridescent points tucked behind each ear.
        P base=pin(pos(47,166,-9));
        P corner=pin(pos(48,143,0));
        P tip=pin(pos(64,152,-18));
        facet(base,tip,corner,0x3f335c);
        facet(pin(pos(49,162,-4)),tip,pin(pos(52,151,-1)),0x5996c2);
        facet(pin(pos(51,155,-6)),tip,pin(pos(54,149,-4)),0xe275af);
        facet(corner,pin(pos(48,134,9)),pin(pos(53,139,15)),0x222039);
        thread(base,tip,.96f,velvet);
        // Short plaits behind the jaw end in black ties and two tufts.
        float flick=s*1.8f*std::sin(stageTime*2.55f)+3*r.gait.weight*r.gait.trail;
        P a=pos(25,158,-22),b=pos(36,198,-53),c=pos(71,195+flick,-38),d=pos(74,178+flick,-23);
        P p=pin(a);
        for(int j=1;j<=12;++j) {
            P q=pin(cubic(a,b,c,d,j/12.f));
            unsigned col=j==7||j==8||j==11?0x19152f:j==6?0x85c1df:j%2?0xffb7d1:0xe575ab;
            capsule(p,q,3.1f,2.5f,col);
            p=q;
        }
        for(float k:{-1.f,1.f})
            leaf(p,pin(d+P{4*k,-8,1}),{2.2f,1,0},0xff89be);
    }
    // From behind the temple curl to the cheek, then horizontally
    // through the pink clip to the microphone beside the mouth.
    part(PixelArt::Filigree);
    arc({291,158,45},{290,159,59},{289.8f,160,67},{289.6f,162,67},.94f,0,0x281623);
    arc({289.6f,162,67},{288.5f,174.4f,66},{284.6f,179.2f,61},{269.3f,177.2f,74},.94f,0,0x281623);
    // The capsule is only four pixels across on the 504 grid. Rasterise
    // its sphere and the clip's pearls with fractional edge coverage.
    // Their centres turn with the head and share its depth test.
    auto bead=[&](P pos,float radius,unsigned colour,unsigned glint) {
        auto c=project({pin(pos)});
        float extent=radius*scale*ratio;
        for(int y=std::max(0,int(c.y-extent));y<std::min(side,int(c.y+extent)+1);++y)
            for(int x=std::max(0,int(c.x-extent));x<std::min(side,int(c.x+extent)+1);++x) {
                float u=(x+.5f-c.x)/extent,v=(y+.5f-c.y)/extent,d=u*u+v*v;
                float alpha=smooth(.5f+extent*(1-std::sqrt(d)));
                int i=y*side+x;
                float z=c.z+radius*std::sqrt(std::max(0.f,1-d));
                if(alpha==0 || depth[i]>z || (!rgba[i] && alpha<.5f))continue;
                float shine=std::max(0.f,1-1.8f*((u+.12f)*(u+.12f)+(v+.18f)*(v+.18f)));
                unsigned col=mixRGB(colour,glint,shine);
                rgba[i]=0xff000000|mixRGB(rgba[i],col,rgba[i]?alpha:1.f);
                depth[i]=z;
                pixel->samples[i]=PixelArt::Filigree;
            }
    };
    bead({269.4f,177,76},2.39f,0x251423,0x838584);
    bead({275,177.6f,70},2.45f,0xb35a86,0xfbc8db);
    for(float sx:{-1.f,1.f})for(float sy:{-1.f,1.f})
        bead({275+sx*1.47f,177.6f+sy*1.93f,73},1.57f,0xcd749a,0xffedf8);
    bead({275,177.6f,75},.97f,0xc5adcb,0xfff5fb);
    part(PixelArt::Stage);
    const float wave=1.1f*std::sin(stageTime*2.1f);
    auto heart=[&](float u,float v){return pin({365+u,145+v+wave,3-u*.22f-62*r.gait.weight});};
    constexpr V rim[]{{0,-10},{-7,-19},{-15,-21},{-21,-16},{-22,-8},{-15,1},
                       {-6,13},{-9,26},{2,20},{14,10},{21,-4},{21,-17},{16,-22},{9,-22},{0,-10}};
    for(int j=0;j<int(std::size(rim))-1;++j) {
        P p=heart(rim[j].x,rim[j].y),q=heart(rim[j+1].x,rim[j+1].y);
        facet(heart(0,1),p,q,j%3==1?0xff92e7:0xff59ca);
        thread(p,q,.89f,0xffd9ff);
    }
    thread(heart(5,-10),heart(18,-10),1.47f,0xfffaff);
    thread(heart(13,-18),heart(17,-18),1.51f,0xfffaff);
    for(V p:{V{-11,-5},V{-6,5},V{6,6}})oval(heart(p.x,p.y),{1.43f,1.43f,1.43f},0xfffaff);
}
