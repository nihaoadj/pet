// Geometry shares the character's z buffer. Cancel her yaw so the branch
// and the stage stay put as the dancer turns through them.
void Model::idolStage(float t,bool bloom) {
    using concert::window;
    float w=concert::weight(bloom,t);
    if(w<=0)return;
    auto world=[&](P p){return pivot+P{turn.c*p.x-turn.s*p.z,p.y,turn.s*p.x+turn.c*p.z};};
    part(PixelArt::Filigree);
    auto sparkle=[&](P p,float k,unsigned color){
        if(k<1)return;
        P c=world(p);
        for(int i=0;i<4;++i) {
            Rotation a(90.f*i);
            P tip=world(p+a.roll({0,-k,0}));
            facet(tip,c,world(p+a.roll({k*.23f,-k*.23f,0})),color);
            facet(tip,c,world(p+a.roll({-k*.23f,-k*.23f,0})),0xfff6fd);
        }
    };
    auto ribbon=[&](float a,float radius,float height,float dip,float span,float width,unsigned color) {
        if(width<.2f)return;
        P last{};
        for(int j=0;j<=48;++j) {
            float u=j/48.f,s=a+span*u;
            P p=world({radius*std::sin(s),height+dip*std::cos(s)+64*(1-u),radius*std::cos(s)});
            if(j)thread(last,p,width*(.07f+.93f*u),j>42?0xffedff:j>30?0xe0bcff:color);
            last=p;
        }
    };
    if(!bloom) {
        // Pulses at the cross step and at the overhead cut. A separate
        // ribbon spirals up with the raised arm and the final spin.
        for(float beat:{1.82f,3.26f,3.87f,4.6f,8.47f,11.36f}) {
            float u=(t-beat)/1.13f;
            if(u<0 || u>=1)continue;
            float radius=28+146*smooth(u),power=std::sin(u*tau*.5f);
            for(int j=0;j<48;++j) {
                auto ring=[&](int i){
                    float a=tau*i/48;
                    return world({radius*std::sin(a),269+radius*.119f*std::cos(a),radius*std::cos(a)});
                };
                if(power>.15f)thread(ring(j),ring(j+1),power*1.7f,j%12<6?0xf497e7:0xba93ff);
                if(j%6==0)sparkle({radius*std::sin(j*tau/48),266-u*55,radius*std::cos(j*tau/48)},power*9,0xff9ceb);
            }
        }
        for(float start:{3.33f,6.43f,8.03f,10.55f}) {
            float u=(t-start)/2.24f;
            if(u<0 || u>=1)continue;
            float power=window(u,0,.18f,.57f,1);
            ribbon(7.4f*u,153+19*u,192-360*u,21,5.1f,2.5f*power,0xa978ff);
            ribbon(7.4f*u-.6f,161+17*u,206-361*u,21,3.9f,1.2f*power,0xff7dda);
        }
    } else {
        float vine=window(t,.07f,1.12f,13.07f,14.47f);
        float cradle=window(t,4.21f,5.99f,12.88f,14.6f);
        float opening=window(t,10.86f,13.1f,17.22f,18.96f);
        float rise=smooth((t-12.84f)/1.82f);
        auto sprig=[&](auto path,float amount,float thickness) {
            if(amount<.03f)return;
            P prev=path(0);
            for(int j=1;j<=54;++j) {
                float u=j/54.f;
                P p=path(u*amount);
                float k=thickness*amount*(1-.95f*u*u*u);
                thread(world(prev),world(p),k,0x382745);
                thread(world(prev+P{0,-.44f*k,k}),world(p+P{0,-.44f*k,k}),.18f*k,0x715884);
                if(j%6==3) {
                    P tang=(p-prev).normal();
                    P tip=p+P{tang.y,-tang.x,0}*(k*(j%12<6?2.3f:-2.2f));
                    facet(world(p),world(prev),world(tip),0x493453);
                }
                if(j%11==8 && k>1.8f) {
                    float size=amount*(10+5*std::sin(j*6.5f));
                    P center=p+P{0,-k,k+3};
                    for(int i=0;i<5;++i) {
                        P q=center+Rotation(72.f*i+j).roll({0,-size*.68f,0});
                        oval(world(q),P{.58f,.57f,.34f}*size,i%2?0xffc481:0xffda85);
                    }
                    oval(world(center+P{0,0,size*.34f}),P{.46f,.46f,.36f}*size,0xf58272);
                }
                prev=p;
            }
        };
        sprig([&](float u){
            float a=u*6.34f-2.88f;
            return P{218*std::sin(a),-2-224*std::cos(a),-117+50*std::sin(a)};
        },vine*smooth((t-.6f)/2.3f)*(1-.78f*cradle),9);
        sprig([&](float u){
            float x=530*u-265;
            return P{x,blend(89+25*std::sin(u*6),283+x*x*.00081f,cradle),-31-39*std::sin(6*u)};
        },vine,16);
        if(t<5)ribbon(t*3,179,67-65*(t-2.1f),43,5,3*window(t,2,2.95f,3.5f,4.72f),0xc7b2ff);
        // Three whorls of cupped petals. The outer rim opens first.
        // Lift the calyx into view while she turns to recline.
        if(opening>.01f)for(int ring=0;ring<3;++ring) {
            int petals=12-ring*2;
            float k=opening*(1-ring*.12f*(1-rise));
            for(int i=0;i<petals;++i) {
                float a=tau*i/petals+ring*.29f+.06f*std::sin(2*t+i);
                float extent=(240-ring*55+13*std::sin(i*7.f))*k;
                Vertex prev[9]{};
                for(int j=0;j<=9;++j) {
                    float u=j/9.f;
                    float width=std::sqrt(std::max(0.f,1-(u*2-1)*(u*2-1)))*(.08f+.33f*u);
                    Vertex last{},corner{};
                    for(int l=0;l<9;++l) {
                        float v=(l-4)/4.f;
                        float r=extent*(u-.04f*u*u*std::cos(v*4));
                        float across=extent*width*v;
                        float x=r*std::cos(a)-across*std::sin(a);
                        float y=r*std::sin(a)+across*std::cos(a);
                        float fold=extent*(.23f*u*u+.14f*v*v*width-.043f*std::cos(7*v)*width);
                        P p=world({x,blend(319.f,23.f,rise)+y*(.26f+.74f*rise)-fold*(1-rise),
                                   -174+ring*37+fold+y*(1-rise)});
                        float light=.81f+.065f*std::cos(8*v)+.12f*v+.04f*ring+.05f*std::cos(a+t*.8f);
                        Vertex here=project({p,0,0,light});
                        if(j && l) {
                            float f=(j-.5f)/9;
                            unsigned tone=mixRGB(0x73235a,0xf56897,smooth(f*1.38f));
                            tone=mixRGB(tone,0xffc8e8,smooth((f-.54f)*2.1f));
                            triangle(corner,prev[l],last,tone,true);
                            triangle(prev[l],last,here,tone,true);
                        }
                        corner=prev[l];prev[l]=last=here;
                    }
                }
            }
        }
    }
    for(int j=0;j<18;++j) {
        float a=j*2.4f+t*(bloom?.63f:1.1f);
        float radius=132+51*std::sin(j*5.2f+t);
        float u=std::fmod(t*(bloom?.21f:.32f)+j*.618f,1.f);
        float k=w*std::sin(u*3.14159f);
        P p{radius*std::sin(a),255-471*u,98*std::cos(a)};
        if(j%3==0 && bloom) {
            P tip=Rotation(t*173+j*13.f).roll({0,12*k,0});
            P edge=Rotation(90).roll(tip)*.54f;
            facet(world(p-tip),world(p+edge),world(p+tip),0xffbecc);
            facet(world(p-tip),world(p-edge),world(p+tip),0xfff6dc);
        } else sparkle(p,k*(j%4?6:11),j%2?0x89eaff:0xff98ee);
    }
}
