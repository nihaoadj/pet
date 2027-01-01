// Locations are in the 38 s portrait, not screen space. Reinforce the
// cross stitches and the tiny sewn drops before reducing the pixel grid.
unsigned classicDetail(float u,float v,unsigned rgb,int width,float profile) {
    float boost=smooth((480.f-width)/304.f);
    bool right=u>221;
    float x=u-(right?271.9f:171.6f),y=v-(right?223.8f:222.8f);
    // The frontal eye-socket shadow spreads over the bridge when seen
    // edge on. Retain the narrow lit strip between the brow and button.
    if(profile>0 && v<265) {
        float bridge=smooth((26-std::abs(u-221))/7)*smooth((265-v)/23);
        auto brow=mixRGB(0x9b747a,0xf4dad9,smooth((v-182)/31));
        rgb=mixRGB(rgb,brow,.86f*profile*bridge);
    }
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
            if(profile>0) {
                float edge=right?x:-x;
                float glint=std::abs(y+18-.22f*edge);
                float silk=smooth((3.1f-glint)/2)*smooth((10-std::abs(edge-11))/4);
                rgb=mixRGB(rgb,0xe6f2ff,profile*silk*.73f);
            }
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

// The portrait already contains a cast shadow and a bright patch under
// the lower lip. In profile those texels stretch across the entire jaw.
// Model the falloff in cheek coordinates. The light picks up just the
// vertical front plane of the chin below the soft shadow of the lip.
unsigned classicSide(float u,float v,unsigned rgb,float smile,float profile,float lookUp) {
    float d=std::abs(u-220);
    float jaw=smooth((v+.44f*d-300)/63);
    unsigned cheek=mixRGB(0xf6e4e2,0xe5c1c5,smooth((d-24)/48));
    cheek=mixRGB(cheek,0xb58c93,jaw);
    float wing=smooth((20-d)/10)*smooth((v-272)/10)*smooth((291-v)/6);
    cheek=mixRGB(cheek,0x9d505a,.72f*wing);
    float fade=smooth((v-249)/9)*smooth((d-7)/11);
    fade=std::max(fade,.97f*smooth((v-285)/9));
    unsigned skin=mixRGB(rgb,cheek,fade);
    // The outer dots of the portrait get stretched at grazing angles.
    // Restore the three little knots below the button in portrait UVs.
    if(v<283 && d>22) {
        for(auto p:{V{34,261},V{51,273},V{63,262}}) {
            float y=(v-p.y)/4.7f,x=(d-p.x+.18f*(v-p.y))/(p.x>60?2.48f:3.55f);
            float ink=smooth((1.35f-x*x-y*y)*1.1f);
            auto knot=mixRGB(0x503039,0xbb8a90,smooth(.6f-x-y));
            skin=mixRGB(skin,knot,ink);
        }
        float stitch=std::abs(d-44+.43f*(v-253));
        skin=mixRGB(skin,0x81535f,smooth((3-stitch)/2)*smooth((262-v)/4));
        skin=mixRGB(skin,0xffeddf,smooth((2-stitch)/1.3f)*smooth((260-v)/4));
    }
    if(v>291 && v<330 && d<37) {
        // Foreshortening compresses the mouth against the silhouette.
        // Lift and taper the near corner, keeping the smile on the mesh.
        float x=d/33,at=v-308.5f+(4.f+2.4f*smile+3.4f*lookUp)*x*x*x;
        float corner=smooth((34-d)/5);
        float opening=blend(smile,1.f,lookUp*.78f*smooth(smile*3))*smooth((30-d)/14);
        auto line=[&](float offset,float width){
            return corner*smooth((width+1.5f-std::abs(at-offset))/2.4f);
        };
        skin=mixRGB(skin,0x926977,.64f*line(11,4)*smooth((27-d)/14));
        skin=mixRGB(skin,0xba6169,.75f*line(3,3.4f+opening*2.5f)*smooth((30-d)/9));
        skin=mixRGB(skin,0x481e2b,line(0,1.15f+opening*(2.2f+1.1f*lookUp)));
        skin=mixRGB(skin,0xffb8b5,opening*.83f*line(2,1.3f));
        float end=(d-30)/3.6f;
        skin=mixRGB(skin,0x63343e,smooth(1.4f-end*end-.083f*at*at));
    }
    return mixRGB(rgb,skin,profile);
}
