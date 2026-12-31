// Depth falloff follows the seated turn at 53 s. The cheek pins have
// their own geometry, so only the short lip crease needs a pigment mask.
inline unsigned profileKitty(unsigned rgb,float u,float v,float depth,float amount) {
    float x=std::abs(u);
    auto bell=[](float dx,float dy){
        float w=std::max(0.f,1-dx*dx-dy*dy);
        return w*w;
    };
    float under=smooth((v-276)/31);
    unsigned cheek=mixRGB(0xc68386,0xf4c3b8,smooth((depth+17)/42));
    cheek=mixRGB(cheek,0xae636f,.38f*bell((depth+9)/16,(v-214)/30));
    cheek=mixRGB(cheek,0xf5d5cc,smooth((depth-23)/13));
    cheek=mixRGB(cheek,0xd89592,under*.53f);
    cheek=mixRGB(cheek,0xf39291,bell((depth-26)/13,(v-237)/32)*.60f);
    float bridge=smooth((depth-33)/7)*smooth((249-v)/12);
    cheek=mixRGB(cheek,0xffedea,bridge);
    float nose=smooth((depth-36)/7)*bell((v-248)/12,(depth-44)/9);
    cheek=mixRGB(cheek,0xe89dac,nose);
    float lip=bell(x/30,(v-271)/9)*smooth((depth-24)/8);
    float exposure=amount*smooth((v-150)/21)*(.95f-.71f*lip);
    unsigned out=mixRGB(rgb,cheek,exposure);
    float edge=smooth((depth-31)/2.5f)*smooth((37-depth)/1.8f);
    float crease=v-270.7f-.86f*(depth-32);
    float pressed=smooth((3.5f-std::abs(crease))/2.9f);
    out=mixRGB(out,0xe38298,amount*edge*smooth((5-std::abs(crease-1))/3));
    out=mixRGB(out,0x9c465d,amount*edge*pressed);
    return mixRGB(out,0xc97886,amount*bell((depth-39)/3.1f,(v-254)/4));
}
