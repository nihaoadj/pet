// The nape and both shoulders form a single closed loft. The upper rings
// are carried by the skull. Tangents transition to the dress frame before
// the flared base, avoiding a cut line where a separate tube met the chest.
template<class Top> void Model::tulipNeck(Top top,const Rig& r) {
    const auto head=tulips::skull(r,tulipBend);
    struct Ring {float h,rx,rz,z;};
    static constexpr Ring rings[]{
        {0,13.7f,12.2f,1.4f},{.24f,12.6f,11.3f,1.4f},{.38f,10.9f,10.2f,1.05f},
        {.47f,9.66f,9.4f,.67f},{.56f,8.53f,8.57f,.35f},{.64f,7.9f,8.18f,.15f},
        {.72f,7.51f,7.95f,0},{.80f,7.4f,7.93f,0},{.86f,7.56f,8.05f,0},
        {.91f,8.05f,8.35f,0},{.95f,9.18f,8.7f,0},{.98f,12.48f,9.21f,0}
    };
    constexpr int count=int(std::size(rings));
    const P base=top({95,146,0}),start=head({0,8,0});
    const P down=(top({95,154,0})-base).normal();
    const P mid=(start+base)*.5f+(head.orient({0,1,0})-down)*4;
    part(PixelArt::Neck);
    surface<40,false>(count+int(std::size(tulipCloth::form)),0xffdfce,[&](int j,float x,float z){
        float value=.95f;
        P p{};
        if(j<count){
            auto ring=rings[j];
            float h=ring.h,v=1-h;
            float handoff=smooth((h-.26f)/.61f);
            P q{ring.rx*x,0,ring.z+ring.rz*z};
            P center=start*(v*v)+mid*(2*h*v)+base*(h*h);
            p=center+head.orient(q)*(1-handoff)+(top({95+q.x,146,q.z})-base)*handoff;
            value-=.167f*(1-smooth((h-.32f)/.54f))*(.79f+.21f*z);
        } else {
            auto q=tulipCloth::form[j-count];
            p=top({95+q.rx*x,q.y,q.z+q.rz*z});
            value+=.024f*smooth((q.y-146)/15);
        }
        P n=turn.yaw({x,0,z});
        return Mapped{p,0,0,value+.057f*n.z-.022f*n.x};
    });
    part(PixelArt::Skin);
}
