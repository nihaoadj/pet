// The same cup is used on the two spring wires, at the waist and in the
// flower bed. Shorter blooms open farther at the lip than the picked bud.
void Model::tulipBud(P base,P tip,float radius) {
    if(radius<.08f)return;
    P stem=tip-base,up=stem.normal();
    P right=up.y<.995f?P{1,0,0}-(up-P{0,1,0})*(up.x/(1-up.y)):P{1,0,0};
    P front=up.cross(right);
    float open=smooth((radius/std::max(.01f,stem.length())-.36f)*5.3f);
    float extent=scale*ratio*radius;
    int rows=extent<5?4:extent<10?5:8,cols=extent<5?3:extent<10?4:6;
    // A darker heart closes the gap when the flower points at the viewer.
    capsule(base+stem*.31f,base+stem*(.84f-.09f*open),.56f*radius,.32f*radius,0xf58e32);
    for(int layer=1;layer>=0;--layer)for(int i=0;i<3;++i) {
        // The three inner petals are offset half a turn of the repeat.
        float phase=tau*(i+.5f*layer)/3-.68f;
        Vertex before[8]{};
        for(int y=0;y<=rows;++y) {
            float v=float(y)/rows,v2=v*v;
            float arc=1.21f-v2*v2*(.67f+.13f*open);
            float blossom=.14f+.67f*std::sqrt(4*v*(1-v))+.19f*v2+.51f*open*v2*v;
            Vertex prev{},upper{};
            for(int j=0;j<=cols;++j) {
                float u=2.f*j/cols-1,edge=u*u;
                float angle=phase+u*arc+(.34f+.12f*layer)*v;
                P n=right*std::sin(angle)+front*std::cos(angle);
                float h=v*(.92f+.08f*layer-.21f*edge+.085f*u+.024f*(i-1));
                float spread=blossom*(1-.21f*layer)*(1-.105f*edge+.062f*u);
                P p=base+stem*h+n*(radius*spread);
                auto normal=turn.yaw(n);
                float light=.72f+.21f*normal.z-.14f*normal.x-.26f*edge+.19f*v;
                if(layer)light*=.83f+.21f*v2;
                // The orange to lemon gradient follows the long axis of
                // the near petal in frame 413, clear of the hand and seam.
                float sx=154+57*v2+u*(25-11*v2);
                float sy=620-147*v2+3*edge;
                Vertex cur=project({p,texX+476+sx,texY+502+sy,light});
                if(y && j) {
                    triangle(upper,before[j],prev,tulipSilk,true);
                    triangle(prev,before[j],cur,tulipSilk,true);
                }
                upper=before[j];before[j]=cur;prev=cur;
            }
        }
    }
}

void Model::tulipFlower(P anchor,P tip,float amount) {
    if(amount<.02f)return;
    part(PixelArt::Filigree);
    P up=(tip-anchor).normal(),right=up.cross({0,0,-1}).normal();
    tip=anchor+(tip-anchor)*amount;
    P cup=tip-up*(17*amount),root=anchor-up*(16*amount);
    capsule(root,cup,1.04f*amount,1.32f*amount,0x66903d);
    for(float d:{-1.f,1.f}) {
        P end=anchor+(right*(d*9)+up*(9+d*8)+P{0,0,-3})*amount;
        plume(root,end,right*(d*2*amount),(right*2.6f+P{0,0,1})*amount,d<0?0x629958:0x9cc673);
    }
    tulipBud(cup,tip,6.85f*amount);
    P center=rotate((cup+tip)*.5f);
    glow(center,32*amount,33*amount,.17f*amount,0xffffbb4c);
    glow(center+P{0,-5,8}*amount,11*amount,9*amount,.19f*amount,0xfffff3ac);
}

void Model::tulipBasket(const Handle& handle,float amount) {
    if(amount<.025f)return;
    auto at=[&](float x,float y,float z=0.f){return handle(P{x,y,z}*amount);};
    auto vec=[&](P p){return handle.rotate(p*amount);};
    part(PixelArt::Box);
    // Glazed, slightly flared bowl. The separate foot is visible when
    // the basket pitches forward, as it does at the single-hand pickup.
    auto box=[&](float top,float bottom,float w,float d,unsigned color) {
        surface<28,false>(6,color,[&](int j,float x,float z){
            constexpr float levels[]{.87f,1.08f,1,.96f,.78f,.81f};
            constexpr float size[]{0,1,1,.96f,.92f,0};
            float y=j<2?top:j==2?top+.86f:j==3?bottom-1:bottom;
            auto bevel=[](float v){return std::copysign(std::sqrt(std::sqrt(std::abs(v))),v);};
            P p=at(w*size[j]*bevel(x),y,d*size[j]*bevel(z));
            P n=turn.yaw(handle.rotate({x,0,z}));
            return Mapped{p,0,0,levels[j]*(.86f+.14f*n.z-.11f*n.x)};
        });
    };
    box(32,51,22,13.4f,0xb9d4f4);
    box(31.5f,33.2f,22.25f,13.55f,0xe9f7ff);
    box(50,52,20.5f,12.6f,0xc3d9f6);
    box(31.2f,32,20.8f,12.7f,0x244e42);
    // Both long faces carry the cobalt vine from the clean area between
    // the rim and the supporting palm in frame 600.
    for(float d:{-1.f,1.f}) {
        auto panel=[&](float u,float v) {
            float x=u*(20.7f-v*.8f),z=13.95f-.49f*v-.72f*u*u*u*u;
            float sx=518+3*v+(50-2*v)*u;
            return project({at(x*d,32.55f+17.75f*v,z*d),texX+sx,texY+22+35*v,
                            1.04f-.035f*u-.065f*v-.085f*u*u});
        };
        Vertex a=panel(-1,0),b=panel(-1,1);
        for(int j=1;j<=8;++j) {
            auto c=panel(j*.25f-1,0),e=panel(j*.25f-1,1);
            triangle(a,c,b,tulipSilk);triangle(b,c,e,tulipSilk);
            a=c;b=e;
        }
    }
    part(PixelArt::Filigree);
    capsule(at(-17,0),at(17,0),1.85f*amount,1.85f*amount,0xd9edff);
    for(float d:{-1.f,1.f}) {
        // The handle folds into two slim glazed straps, each on a gold pin.
        surface<8,false>(6,0xe4f6ff,[&](int j,float x,float z){
            constexpr float ys[]{0,1,3.3f,10,28,36},xs[]{15.8f,18,19.4f,20,20.6f,21};
            float w=j==5?2.3f:1.64f;
            return Mapped{at(d*xs[j]+x*1.16f,ys[j],z*w),0,0,.79f+.24f*z-.12f*x};
        });
        oval(at(17*d,0),P{2.1f,2.1f,2.1f}*amount,0xbeddfa);
        oval(at(21.6f*d,35),P{1.7f,2.2f,2.2f}*amount,0xe3b361);
        // The little bells hang toward gravity even when the case swings.
        P mount=at(16.8f*d,51,7);
        float angle=2.2f*std::sin(stageTime*5+d*.8f);
        Rotation sway(angle-42*handle.roll.s),tip(-39*handle.pitch.s);
        auto bell=[&](float x,float h,float z){return mount+vec(sway.roll(tip.pitch({x,h,z})));};
        capsule(mount,bell(0,4,0),.78f*amount,.68f*amount,0xd2aa60);
        surface<12,false>(9,0xc8e4ff,[&](int j,float x,float z) {
            constexpr float y[]{2,3,5,7,10,12,12.6f,12.8f,11.1f};
            constexpr float r[]{0,1.95f,2.3f,2.5f,3.32f,4.22f,4.26f,3.8f,0};
            float shade=j>6?.44f:j==2||j==5?.57f:1;
            return Mapped{bell(x*r[j],y[j],z*r[j]),0,0,shade*(.92f+.18f*z-.17f*x)};
        },12,true);
        oval(bell(0,12.45f,0),P{1.27f,1.27f,1.27f}*amount,0xffc964);
    }
    // A tall bud on the right rises to the handle. Two open blooms
    // project past the lip, while the others stay just inside the basket.
    struct Bloom {P cup,tip;float radius;};
    constexpr Bloom flowers[]{
        {{-18,31,1},{-24,24,2},3.8f},{{7,13,-7},{10,4,-8},4.25f},
        {{13,26,-3},{19,18,-2},4.12f},{{19,31,4},{25,27,5},3.13f},
        {{-12,31,6},{-10,21,7},4.86f},{{-3,30,0},{-4,17,1},5.88f},
        {{6,32,8},{8,20,10},5.88f}};
    for(int i=0;i<int(std::size(flowers));++i) {
        auto f=flowers[i];
        float d=i%2?-1.f:1.f;
        P root=handle.center+vec({f.cup.x*.52f,34,f.cup.z*.64f});
        P cup=handle.center+vec(f.cup);
        capsule(root,cup,.79f*amount,.59f*amount,0x39705b);
        P leafTip=cup+vec({d*8,-6,2});
        plume(root,leafTip,vec({-d*2,-2,2}),vec({2.63f,d,1}),i%2?0x62ad73:0x45896f);
        tulipBud(cup,handle.center+vec(f.tip),f.radius*amount);
    }
    glow(rotate(at(0,23,10)),34*amount,18*amount,.21f*amount,0xffffe976);
}

// Stage coordinates are independent of the gardener's yaw. A negative
// depth puts the distant stems and the upward drift behind her silhouette.
void Model::tulipMeadow(float age) {
    if(age<0 || age>=12.6f)return;
    part(PixelArt::Filigree);
    const float meadow=1-smooth((age-8.9f)/.75f);
    if(meadow>0) {
        // Blend the flower bed once on the way out. Drawing semi-transparent
        // petals separately would leave their intersections visible.
        auto a=project({{-122,340,0}}),b=project({{312,496,0}});
        int l=std::clamp(int(a.x),0,side),r=std::clamp(int(b.x)+1,0,side);
        int top=std::clamp(int(a.y),0,side),bottom=std::clamp(int(b.y)+1,0,side);
        std::vector<unsigned> behind;
        if(meadow<1 && r>l && bottom>top) {
            behind.resize((r-l)*(bottom-top));
            for(int y=top;y<bottom;++y)
                std::copy_n(rgba.data()+y*side+l,r-l,behind.data()+(y-top)*(r-l));
        }
        // Compress the grass near the ends of the little oval lawn.
        // The front lip is below the sole and the far edge behind it.
        auto turf=[&](float u,int row) {
            float width=std::sqrt(1-u*u);
            constexpr float level[]{-27,-12,1,6},depths[]{-192,-162,-116,-103};
            constexpr float light[]{1,.88f,.69f,.44f};
            float h=477+width*level[row]+2*std::sin(7*u)+std::cos(24*u);
            return project({{95+185*u,h,depths[row]},0,0,light[row]-.06f*std::cos(11*u)});
        };
        for(int j=0;j<3;++j) {
            auto left=turf(-1,j),right=turf(-1,j+1);
            for(int i=1;i<=36;++i) {
                float u=i/18.f-1;
                auto p=turf(u,j),q=turf(u,j+1);
                triangle(left,p,right,0x85af49,true);
                triangle(right,p,q,0x85af49,true);
                left=p;right=q;
            }
        }
        // Leave a gap on screen left for the flower being picked.
        struct Plant {P root;float rise,bend,radius;};
        constexpr Plant bed[]{
            {{-68,464,-147},67,-14,8.2f},{{-33,466,-139},102,9,11.3f},
            {{-31,467,-132},74,-21,8.3f},{{1,471,-110},52,8,7.3f},
            {{69,462,-118},45,-8,6.3f},{{170,462,-104},65,10,7.4f},
            {{215,468,-135},98,-11,11.6f},{{220,468,-128},75,13,8.2f},
            {{258,465,-106},59,9,7.2f},{{-10,481,116},71,-12,10.9f},
            {{-6,481,122},49,13,6.2f},{{52,482,118},66,3,9.1f},
            {{92,481,119},85,-6,12.3f},{{104,482,124},46,10,7.6f},
            {{153,481,120},50,-9,6.2f},{{204,483,140},75,10,10.2f},
            {{202,483,133},57,-17,7.8f},{{257,479,119},47,-8,5.3f}};
        for(const auto& f:bed) {
            float breeze=std::sin(2.4f*age+f.root.x*.036f);
            float dx=f.bend+breeze*2.3f;
            P tip=f.root+P{dx,-f.rise,4};
            P cup=tip-P{.25f*dx,-2.25f*f.radius,2};
            curl(f.root,f.root+P{dx*.06f,-f.rise*.54f,0},cup,1.41f,0x254f39,.71f);
            for(float d:{-1.f,1.f}) {
                P end=f.root+P{dx*.42f+18*d,-f.rise*(.57f+.11f*d),7*d};
                plume(f.root,end,{-d*4,-5,1},{4.2f,1.8f*d,1.6f},d<0?0x36673c:0x619441);
            }
            tulipBud(cup,tip,f.radius);
        }
        for(int i=0;i<132;++i) {
            float u=float(i%66)/65,x=95+(u-.5f)*356;
            float wind=std::sin(2.43f*age+.039f*x);
            bool foreground=i>=66;
            float edge=std::abs(u-.5f)*2;
            float h=(foreground?10.f:27.f)+(foreground?5.f:13.f)*std::cos(i*1.62f)+16*edge;
            P root{x,(foreground?482.f:464.f)+4*std::sin(i*2.38f),foreground?150.f:-162.f};
            P tip=root+P{12*std::cos(i*3.6f)+4*wind,-h,7};
            P left=root+P{-4.5f,0,0},right=root+P{4.5f,0,0},mid=root+(tip-root)*.55f+P{3*wind,-2,2};
            unsigned color=foreground?(i%3?0x617f36:0x8ba745):(i%3?0x80ab42:0xb6c759);
            facet(left,mid,tip,color,.95f);
            facet(mid,right,tip,color,1.18f);
            facet(left,mid,right,color,.71f);
        }
        if(!behind.empty()) {
            unsigned alpha=unsigned(meadow*256);
            for(int y=top;y<bottom;++y)for(int x=l;x<r;++x) {
                auto& c=rgba[y*side+x];
                unsigned old=behind[(y-top)*(r-l)+x-l];
                if(c==old)continue;
                auto channel=[&](int s) {
                    return ((((old>>s)&255)*(256-alpha)+((c>>s)&255)*alpha)>>8)<<s;
                };
                c=channel(24)|channel(16)|channel(8)|channel(0);
            }
        }
    }
    // Each light follows a cubic path. Integrate a tail of constant age
    // along the path, so it shortens through the turn and stretches on exit.
    struct Trail {float begin,end;P a,b,c,d;};
    constexpr Trail trails[]{
        {-.5f,1.5f,{-104,18,-121},{-22,41,-80},{125,414,90},{188,474,170}},
        {1.72f,3.16f,{286,457,128},{224,314,83},{118,38,-132},{-71,31,-115}},
        {2.88f,4.21f,{272,418,-118},{319,282,-92},{52,440,128},{-93,314,146}},
        {3.53f,4.57f,{-117,245,-113},{-2,228,-123},{17,318,-108},{-125,310,-110}},
        {3.95f,5.95f,{213,397,107},{-213,274,80},{-59,10,-153},{270,246,-109}},
        {5.66f,6.85f,{309,360,-133},{197,443,-124},{-102,468,91},{-39,265,123}},
        {6.70f,7.87f,{-39,265,123},{-12,105,-158},{161,142,-158},{307,218,-171}},
        {7.91f,9.12f,{300,348,34},{79,335,127},{-42,302,55},{-104,140,-130}},
        {9.11f,10.17f,{-105,141,-91},{73,48,-136},{291,204,-135},{24,324,-140}}};
    auto arc=[&](float t,float tail,auto path) {
        if(t<0 || t>1+tail)return;
        P prev=path(std::clamp(t-tail,0.f,1.f));
        for(int j=1;j<=28;++j) {
            float u=j/28.f,v=std::clamp(t-tail*(1-u),0.f,1.f);
            P end=path(v);
            int n=int(std::ceil((end-prev).length()*.85f));
            for(int i=1;i<=n;++i) {
                P p=prev+(end-prev)*(float(i)/n);
                float k=u*smooth(v*9)*smooth((1-v)*7);
                glow(p,8,8,.056f*k,0xffff9143);
                glow(p,2,2,.54f*k,0xffffcf7c);
            }
            if(n>0 && j%5==1) {
                float k=u*smooth(v*9)*smooth((1-v)*7);
                P mote=end+P{1.7f,5.2f*std::sin(37*v+j),0};
                glow(mote,3.9f,3.9f,k,0xffffbc62);
                glow(mote,1.6f,1.6f,k,0xfffff7ca);
            }
            prev=end;
        }
        if(t<=1) {
            float k=smooth(t*9)*smooth((1-t)*7);
            glow(prev,13,13,.51f*k,0xffffb344);
            glow(prev,4,4,k,0xfffffbd4);
            glow(prev,2,8,.54f*k,0xfffffcde);
            glow(prev,8,2,.54f*k,0xfffffcde);
        }
    };
    for(const auto& light:trails) {
        float duration=light.end-light.begin;
        arc((age-light.begin)/duration,.54f/duration,
            [&](float v){return cubic(light.a,light.b,light.c,light.d,v);});
    }
    // The two tighter rings unwind in opposite directions in the turn
    // around frame 276. Depth hides the far half behind the skirt.
    for(float d:{-1.f,1.f}) {
        arc((age-7.83f)/1.06f,.4f,[&](float v){
            float phase=d*(v*tau*1.62f+.79f);
            return P{110+38*v+138*std::sin(phase),280+d*97-113*v+21*std::cos(phase),154*std::cos(phase)};
        });
    }
    // Reflections on the drifting bubbles are brighter on the upper
    // left and along the opposing lower rim. The centre stays clear.
    float fade=smooth((12.6f-age)/1.03f);
    // Drift past the wings, lift into the spin, then settle. Each petal
    // rolls on its long axis, exposing its yellow satin lining in flight.
    for(int i=0;i<13;++i) {
        float t=std::fmod((.29f+.027f*(i%4))*age+.723f*i,1.f);
        float k=fade*smooth(6*t)*smooth(6*(1-t));
        if(k<.06f)continue;
        float phase=age*3.8f+3.48f*i;
        float spin=smooth((age-7.55f)/.58f)*smooth((9.87f-age)/.95f);
        float x=95+166*std::sin(13.53f*i+1.33f*t+spin*2)+18*std::cos(phase);
        float y=429-323*t+13*std::cos(.68f*phase)-37*spin;
        P p{x,y,i%3==2?-166+316*smooth((y-165)/94):-166.f};
        Rotation bank(50*std::cos(.79f*phase)+18*i),roll(72*std::sin(phase));
        auto at=[&](P point){return p+bank.roll(roll.yaw(point))*k;};
        P a=at({0,5,0}),b=at({-3,-1,0}),c=at({0,-5,0}),d=at({3,-2,0}),e=at({0,-1,1.7f});
        facet(a,b,e,0xffb145);facet(b,c,e,0xffda73);
        facet(a,e,d,0xf58d32);facet(c,e,d,0xffec9a);
        glow(p,12,11,.15f*k,0xffffcf70);
    }
    for(int i=0;i<8;++i) {
        float t=std::fmod(.173f*age+.381f*i,1.f);
        float k=fade*smooth(6*t)*smooth(6*(1-t));
        float radius=4.7f+2.7f*std::cos(i*2.4f);
        P p{95+133*std::sin(i*8.47f)+20*std::cos(2.13f*age+i),381-320*t,-175};
        for(int j=0;j<21;++j) {
            float angle=j*tau/21,s=std::sin(angle),c=std::cos(angle);
            float reflection=(s+c)*(s+c);
            glow(p+P{radius*c,radius*s,0},2,2,k*(.09f+.16f*reflection),j<10?0xffafdff3:0xfffffacf);
        }
        glow(p+P{-.53f,-.62f,0}*radius,2.9f,2.4f,.84f*k,0xffffffff);
        glow(p,1.12f*radius,1.12f*radius,.075f*k,0xffc8eeff);
    }
}
