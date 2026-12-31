// Locations are in the 38 s portrait, not screen space. Reinforce the
// cross stitches and the tiny sewn drops before reducing the pixel grid.
unsigned classicDetail(float u,float v,unsigned rgb,int width) {
    float boost=smooth((480.f-width)/304.f);
    bool right=u>221;
    float x=u-(right?271.9f:171.6f),y=v-(right?223.8f:222.8f);
    if(std::abs(x)<31 && std::abs(y)<31) {
        float r=std::sqrt(x*x+y*y);
        if(r<29) {
            float c=right?-.12f:.16f;
            float a=std::abs(x+c*y),b=std::abs(y-c*x);
            float k=std::min(std::max(a-3.4f,b-12),std::max(b-3.4f,a-12));
            unsigned enamel=mixRGB(0x112336,0x335778,smooth((y+19)/43));
            rgb=mixRGB(rgb,enamel,(.17f+.15f*boost)*smooth((25-r)/4));
            rgb=mixRGB(rgb,0x081522,.65f*smooth((r-23)/3)*smooth((29-r)/2));
            rgb=mixRGB(rgb,0xe0eafa,smooth((1.1f+boost*1.9f-k)/2.1f)*(.58f+.32f*boost));
            float shine=(x+12)*(x+12)+(y+14)*(y+14);
            rgb=mixRGB(rgb,0xa4cce7,smooth((22-shine)/17)*.7f);
        }
    }
    // Beyond the rim the portrait ends in an eyelash. Do not stretch
    // the last texel of navy enamel all the way to the ear.
    float out=right?x:-x;
    if(out>23 && y>-34 && y<80) {
        float outer=smooth((out-23)/5)*smooth((y+34)/20)*smooth((80-y)/26);
        unsigned cheek=mixRGB(0x533b45,0xd2acaf,smooth((y+26)/60));
        rgb=mixRGB(rgb,cheek,outer);
    }
    // At an oblique angle, stretching the portrait's shaded edge across
    // the cheek creates a dark streak. Continue the pink half-tone of
    // the 32.84 s profile down to the curved shadow under the jaw.
    if(v>271 && v<344) {
        float side=std::abs(u-220);
        float sideWeight=smooth((side-29+(v-296)*.32f)/31);
        float falloff=smooth((v-271)/15)*smooth((344-v)/23);
        unsigned pink=mixRGB(0xdec3c4,0xab8689,smooth((v-280+.19f*(side-42))/43));
        rgb=mixRGB(rgb,pink,.90f*falloff*sideWeight);
    }
    if(v>250 && v<280 && boost>0) {
        for(auto p:{V{-12,39},V{6,50},V{19,37}}) {
            float a=out-p.x,b=y-p.y;
            rgb=mixRGB(rgb,0x633e4d,boost*.64f*smooth((24-a*a-.66f*b*b)/15));
        }
    }
    if(std::abs(u-220)<32 && v>297 && v<318) {
        float x0=(u-220)/31;
        float lip=std::abs(v-308.7f+8.2f*x0*x0);
        rgb=mixRGB(rgb,0x662e39,(.38f+.46f*boost)*smooth((2.4f+boost-lip)/2)*smooth((1-std::abs(x0))*5));
    }
    return rgb;
}
