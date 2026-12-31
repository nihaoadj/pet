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
        // The 81 s frontal crop also contains the side curls and their
        // shadows. Extend the skin under those separate volumes to the
        // ear, so a profile does not stretch a curl over the whole cheek.
        float cheekY=y+64.5f,dx=std::abs(x+96.5f-202);
        if(cheekY>171 && dx>22) {
            float edge=47-.62f*std::max(0.f,cheekY-227);
            float mask=smooth((cheekY-171)/15)*smooth((dx-edge)/5);
            unsigned color=mixRGB(0xe2a3aa,0xffdcda,smooth((cheekY-193)/36));
            color=mixRGB(color,0xe6a9ac,smooth((dx-45)/16)*.64f);
            pixels[i]=mixRGB(pixels[i],color,mask);
        }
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
        {248,163,243,52,20,16},{252,168,239,46,17,21},{256,174,233,41,14,26},
        {260,181,225,33,12,32},{264,188,216,23,10,39},{266,193,210,17,9,43},
        {267.5f,197,205,10,7,47},{268.5f,201,201,0,0,52}
    };
    part(PixelArt::Face);
    surface<80>(int(std::size(face)),idolFace,[&](int j,float x,float z){
        auto row=face[j];
        float u=blend(row.left,row.right,(1+x)*.5f),v=row.y;
        float depth=row.axis+z*row.front;
        auto bell=[](float a,float b){return std::max(0.f,1-a*a-b*b);};
        float dx=u-202;
        // At 69.4 s the flower button is foreshortened against the
        // cheek. Follow the entire elliptical section to the temples.
        float socket=smooth((v-169)/21)*smooth((233-v)/19);
        depth+=socket*z*(4*x*x-3)+2.4f*bell((std::abs(dx)-32)/18,(v-200)/18);
        // Sagittal landmarks: recessed bridge, tip, philtrum, upper
        // lip and chin. Keep the sides of the nose clear of the eyes.
        float nose=smooth((v-194)/32)*smooth((232-v)/6);
        depth+=nose*13.7f*smooth(1-std::abs(dx)/13);
        depth+=4.3f*bell(dx/18,(v-240)/5)+2.1f*bell(dx/13,(v-245)/3);
        depth+=1.5f*bell(dx/17,(v-257)/8);
        depth+=6*bell((u-169)/37,(v-151)/38)+5*bell((u-233)/28,(v-154)/40);
        auto p=uv(u,v,depth);
        p.light-=.095f*smooth((v-241)/25)*smooth((56-depth)/30);
        return p;
    },20);
    for(int k=0;k<2;++k) {
        int begin=k?14:0;
        part(k?PixelArt::Face:PixelArt::Yarn);
        surface<32>(k?int(std::size(face))-begin:15,k?idolSkin:0xe695bf,
            [&](int j,float x,float z) {
                auto row=face[begin+j];
                return Mapped{at({blend(row.right,row.left,(x+1)*.5f),
                    row.y-4,row.axis-z*row.back})};
            },8);
    }

    // The part at 57–60 s and the two profiles at 69.37 / 71.20 s
    // describe a fan of yarn running from the crown to each ear. Sweep
    // one continuous scalp per side instead of stretching a frontal UV
    // over the pole, or layering disconnected horizontal bands.
    part(PixelArt::Face);
    const P origin=at({201,150,0});
    auto normal=[&](P n){return turn.yaw(at(P{201,150,0}+n*32)-origin)*(1/(32*.518f));};
    for(float s:{-1.f,1.f}) {
        constexpr int strands=16,steps=16;
        Vertex last[steps+1]{};
        for(int b=0;b<=strands*6;++b) {
            float lane=b/6.f;
            float angle=-.84f+lane*.231f;
            float ridge=std::sin(tau*.5f*(lane-int(lane)));
            // The off-centre part runs diagonally down the back. Spread
            // the ends into the nape instead of pinching them at a point.
            float seam=.21f*std::sin(angle*2.1f-.3f);
            P parting=P{seam,-std::cos(angle),-std::sin(angle)}.normal();
            float end=lane/strands;
            P ear=P{s*(.82f-.37f*end),.53f+.34f*end,-.12f-.31f*end}.normal();
            float sweep=std::acos(parting.dot(ear));
            P outward=(ear-parting*parting.dot(ear)).normal();
            float hue=0;
            if(s>0) {
                if(b/6==6)hue=.88f;
                if(b/6==8 || b/6==10)hue=-.91f;
            }
            Vertex prev{},corner{};
            for(int j=0;j<=steps;++j) {
                float t=j/float(steps);
                float a=t*sweep;
                P radial=parting*std::cos(a)+outward*std::sin(a);
                float curve=std::sin(t*3.14159265f);
                radial=(radial+P{0,-.115f*curve,-.12f*curve}).normal();
                float radius=1+.055f*ridge*(1-.58f*t*t);
                P p{201+radial.x*77*radius,149+radial.y*79*radius,radial.z*83*radius};
                P n=normal(radial);
                float key=.65f*n.z-.36f*n.x-.71f*n.y;
                float shade=.19f+.46f*ridge+.25f*key+.055f*std::sin(a*4);
                float path=76*a+9*lane+1.6f*std::sin(lane*1.4f);
                Vertex here=project({at(p),texX+path,texY+ridge*hue,shade});
                if(b && j) {
                    triangle(corner,prev,last[j],idolFibre,true);
                    triangle(here,last[j],prev,idolFibre,true);
                }
                corner=last[j];last[j]=prev=here;
            }
        }

        // One transported frame for the entire lock, including the
        // hooked tip. The knot tangent is shared by both cubic spans.
        auto curl=[&](P root,P c1,P c2,P knot,P c3,P tip,float radius,float hue,float offset) {
            constexpr int count=23;
            P points[count],u[count],v[count];
            float length[count]{},size[count];
            for(int i=0;i<count;++i) {
                float t=i/14.f;
                P p=i<=14?cubic(root,c1,c2,knot,t):
                    cubic(knot,knot+(knot-c2)*(8.f/14),c3,tip,(i-14)/8.f);
                p.x=201+s*p.x;
                p.z-=r.gait.weight*(3+2*r.gait.trail)*smooth((i-13)/9.f);
                points[i]=at(p);
                size[i]=radius*.518f*(.24f+.76f*smooth(i*.23f))*(1-.93f*smooth((i-18)/4.f));
                if(i)length[i]=length[i-1]+(points[i]-points[i-1]).length()/.518f;
            }
            for(int i=0;i<count;++i) {
                P dir=(points[std::min(i+1,count-1)]-points[std::max(0,i-1)]).normal();
                P tangent=i?u[i-1]:dir.cross({0,0,1});
                u[i]=(tangent-dir*tangent.dot(dir)).normal();
                v[i]=u[i].cross(dir);
            }
            surface<10,false>(count,idolFibre,[&](int i,float x,float z){
                P edge=u[i]*x+v[i]*z;
                P n=turn.yaw(edge);
                float shine=std::max(0.f,.81f*n.z-.34f*n.x-.49f*n.y);
                float light=.13f+.38f*n.z+.55f*shine*shine;
                float color=hue>0?hue*smooth((i-13)/3.f):hue;
                return Mapped{points[i]+edge*size[i],texX+length[i]+offset+x*4.6f-z*3.4f,texY+color,light};
            });
        };
        // Keep the long swept fringe on the flower side. The blue
        // streak falls over the brow on the microphone side only.
        for(int j=0;j<4;++j) {
            float k=float(j);
            float back=s<0?14.f:0.f;
            curl({15,78,24},{38+6*k,79,65-7*k-back},{54+5*k,120,68-6*k-back},
                 {48+6*k,150,63-6*k-back},{44+6*k,168,64-6*k-back},{34+6*k,174-2*k,68-6*k-back},
                 6.1f,s>0 && j==0?-1.f:0.f,k*4);
        }
        for(int j=0;j<4;++j) {
            float k=float(j);
            curl({17,78,25-6*k},{51+6*k,79,52-10*k},{82+k,130,36-10*k},
                 {66+2*k,176+5*k,36-8*k},{57+k,223+7*k,46-2*k},
                 {42+k,203+7*k,58-k},7.05f,j==(s>0?0:2)?1.f:0.f,3.8f*k);
        }
        oval(at({201+s*68,199,0}),{5.4f,9.3f,7.8f},0xffceca);
        oval(at({201+s*73,198,-1}),{3.5f,6.5f,5.2f},0xdc858e);
        oval(at({201+s*74,204,3}),{3.7f,5.5f,4.2f},0xffbdb9);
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
    arc({299,154,-48},{274,133,-128},{234,135,-128},{202,142,-74},1.7f);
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
        // Follow the braid behind the ear into depth. In the profile
        // shot the loose ends run back past the bun, clear of the neck.
        P a=pos(34,150,-21),b=pos(36,193,-34),c=pos(70,191+flick,-85),d=pos(74,176+flick,-111);
        P p=pin(d);
        for(int j=0;j<3;++j) {
            P prev=pin(a);
            for(int step=1;step<=20;++step) {
                float t=step*.05f,turns=t*tau*1.16f+j*tau/3;
                float width=3.7f-1.65f*smooth((t-.3f)/.34f);
                P q=pin(cubic(a,b,c,d,t)+P{s*std::cos(turns),std::sin(turns),std::cos(turns)}*width);
                unsigned col=step==13||step==14||step==19?0x19152f:
                    j==0?0xff9fc4:j==1?0xd76696:step<10?0xffd689:0xa8cbe7;
                thread(prev,q,width*.79f,col);
                prev=q;
            }
        }
        for(float k:{-1.f,1.f})
            leaf(p,pin(d+P{4*k,-8,-5}),{2.2f,1,0},0xff89be);
    }
    // From behind the temple curl to the cheek, then horizontally
    // through the pink clip to the microphone beside the mouth.
    part(PixelArt::Filigree);
    arc({299,153,0},{300,161,9},{296,169,23},{292,173,38},.94f,0,0x281623);
    arc({292,173,38},{289,177,54},{279,178,68},{269.3f,177.2f,73},.94f,0,0x281623);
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
    bead({269.4f,177,73},2.39f,0x251423,0x838584);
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
