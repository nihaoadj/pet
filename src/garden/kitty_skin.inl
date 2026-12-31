// The 350x321 profile supplied with the costume has the tragus at
// x=129, a cool bridge near x=279 and a short warm tip at (294,223).
// Use the measured gradients in local depth, independent of which side
// is facing the viewer, without projecting the finger across the nose.
inline unsigned profileKitty(unsigned rgb,float u,float v,float depth,float amount) {
    float x=std::abs(u);
    auto bell=[](float dx,float dy){
        float w=std::max(0.f,1-dx*dx-dy*dy);
        return w*w;
    };
    float under=smooth((v-276)/31);
    unsigned cheek=mixRGB(0xe1a9ab,0xeabac1,smooth((depth+2)/28));
    cheek=mixRGB(cheek,0xd597a0,.47f*bell((depth+9)/13,(v-214)/26));
    cheek=mixRGB(cheek,0xeacece,smooth((depth-24)/12));
    cheek=mixRGB(cheek,0xe6b8bd,under*.73f);
    cheek=mixRGB(cheek,0xebb2b6,bell((depth-26)/8,(v-235)/29)*.75f);
    float bridge=smooth((depth-33)/6)*smooth((251-v)/18);
    cheek=mixRGB(cheek,0xdfc9cf,bridge);
    float nose=smooth((depth-35)/5)*bell((v-251)/12,(depth-41)/8);
    cheek=mixRGB(cheek,0xe8a1b1,nose);
    // Retain the embroidery and the curved lip crease on both sides.
    float detail=std::max(bell((x-46)/34,(v-237)/17),bell(x/27,(v-271)/9));
    float mark=smooth((float((rgb>>16)&255)-float((rgb>>8)&255)-42)/38);
    float pigment=smooth((v-224)/8)*(1-smooth((v-243)/5))*smooth((x-21)/11);
    float lip=bell(x/30,(v-271)/8);
    float keep=std::max({detail*.6f,pigment*mark,lip*.9f});
    float exposure=amount*smooth((v-150)/21)*(.92f-.76f*keep);
    unsigned out=mixRGB(rgb,cheek,exposure);
    float edge=smooth((depth-31)/2.5f)*smooth((37-depth)/1.8f);
    float crease=v-270.7f-.86f*(depth-32);
    float pressed=smooth((3.5f-std::abs(crease))/2.9f);
    out=mixRGB(out,0xe38298,amount*edge*smooth((5-std::abs(crease-1))/3));
    out=mixRGB(out,0x9c465d,amount*edge*pressed);
    return mixRGB(out,0xc97886,amount*bell((depth-39)/3.1f,(v-254)/4));
}
