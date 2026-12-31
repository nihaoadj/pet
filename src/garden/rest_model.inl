// The near arm rests slightly farther forward on the sloped writing
// surface. The palms pass one another in depth, never through each other.
static void restArm(const Rig& r,int i,P waist,P& shoulder,P& elbow,P& wrist,P& fingers){
    const auto& n=r.nap;
    float d=i?1.f:-1.f;
    auto move=[](P& joint,P target,float k){joint=joint+(target-joint)*k;};
    if(n.lap>0){
        move(elbow,waist+P{d*44,-9,17},n.lap);
        move(wrist,waist+P{d*13,4-i*5.f,63},n.lap);
        move(fingers,waist+P{-d*9,9-i*6.f,78},n.lap);
        return;
    }
    const float reach=n.reach,fold=n.fold;
    P joint=Rotation(-59.7f*fold).pitch({29*d,-66,1});
    move(shoulder,waist+joint,reach);
    float drop=smooth((n.settle-(i?.14f:0.f))/.86f);
    float across=smooth(.51f*reach+.61f*n.settle-.06f-i*.06f);
    float z=i?121.f:101.f;
    float lift=(1-drop)*(i?26.f:20.f);
    float spread=1-across;
    P bend{95+d*(51+9*spread),restSurface(z-5)-6.4f-lift*.42f,z-5-39*spread};
    P hand{95+d*(-4+44*spread),restSurface(z)-5.5f-lift-12*spread,z};
    P tips=hand+P{-d*(26-10*spread),1-3*spread,2+19*spread};
    // Lift before the desk unfolds. Preserve the bend at the wrist as
    // the forearms roll in and take the weight of the head.
    move(elbow,bend,reach);
    move(wrist,hand,reach);
    move(fingers,tips,reach);
}

void Model::restProps(const Rig& r){
    part(PixelArt::Furniture);
    Rotation undo(-r.yaw);
    auto at=[&](float x,float y,float z){return pivot+undo.yaw({x,y-pivot.y,z});};
    float k=r.nap.table;
    if(k>.001f){
        // The legs stay planted as the desk rises. Render its surface
        // in the same depth buffer as the gloves and sleeves.
        auto edge=[&](float z){return blend(464.f,restSurface(z),k);};
        float front=90*(1-k);
        for(float d:{-1.f,1.f})for(float z:{86.f,136.f}){
            float x=d*78*k;
            capsule(at(x,edge(z)+3*k,z+front),at(x+d*6*k,468,z+front),6*k,4*k,z<100?0x764030:0xab6440);
            capsule(at(x,edge(z)+11*k,z+front),at(x,edge(z)+16*k,z+front),6.8f*k,6.7f*k,0xf4bf6c);
        }
        auto plank=[&](float half,float z,float back,float y,float bottom,unsigned c){
            auto point=[&](float x,float depth,float dy,float light){
                return project({at(x*k,edge(depth)+dy*k,depth+front),0,0,light});
            };
            auto a=point(-half,z,y,1),b=point(half,z,y,.94f);
            auto c1=point(half,back,bottom,.89f),e=point(-half,back,bottom,.96f);
            triangle(a,b,c1,c,true);triangle(a,c1,e,c,true);
        };
        plank(81,134,134,6,24,0x844635);
        plank(68,135,135,9,21,0xb5653b);
        plank(91,80,144,0,0,0xf9c281);
        if(r.nap.settle>.6f){
            float shadow=smooth((r.nap.settle-.6f)/.4f);
            plank(57*shadow,99,129,-.6f,-.6f,0xcc8955);
        }
        plank(91,144,144,0,3,0xffdb93);
        plank(91,144,144,3,9,0xb56b40);
        plank(89,144,144,9,11,0x703927);
        for(float d:{-1.f,1.f})
            oval(at(d*31*k,edge(136)+15*k,137+front),{3*k,2.6f*k,3*k},0xffcf67);
    }
}
