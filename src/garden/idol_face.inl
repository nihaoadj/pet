// The path coordinate is in head units, independent of camera angle.
// Keep the grooves quiet on the smaller sampling grids.
constexpr unsigned idolFibre=0x1000013;
unsigned idolFibreColor(float along,float accent,float glow,int grid) {
    float twist=std::cos(along*.60f);
    float light=glow+(.052f*twist-.105f*twist*twist)*smooth((grid-220.f)/340);
    unsigned dark=0x722b57,mid=0xdb7fa7,high=0xffc5dd;
    if(accent>.01f) {
        mid=mixRGB(mid,0xf9bf79,accent);
        high=mixRGB(high,0xfff4bb,accent);
    } else if(accent<-.01f) {
        mid=mixRGB(mid,0x8cadd1,-accent);
        high=mixRGB(high,0xd2faff,-accent);
    }
    unsigned rgb=mixRGB(dark,mid,light*1.79f);
    rgb=mixRGB(rgb,high,(light-.56f)*2.32f);
    return mixRGB(rgb,0xfff0ff,(light-1.f)*3);
}

// Coordinates are in the 384 x 320 window at (448,32) in the 81 s frame.
// The 61.5 s close-up resolves the thread colour and the two different
// button inserts. Keep their contours readable at desktop pixel sizes.
unsigned idolDetail(float x,float y,unsigned rgb,int grid) {
    auto sq=[](float v){return v*v;};
    const float pixelWidth=1060.f/grid;
    const float boost=std::clamp((pixelWidth-1.4f)*.55f,0.f,1.f);
    auto cover=[&](float d){return smooth(.5f+d/(.92f*pixelWidth));};
    bool left=x<202;
    float dx=x-(left?170.25f:234.55f),dy=y-(left?198.65f:200.4f);
    if(std::abs(dx)<20 && std::abs(dy)<21) {
        float r=std::sqrt(dx*dx+dy*dy);
        unsigned plate=mixRGB(0xc4628d,0xffcad2,.76f-.41f*dy/17-.19f*dx/17);
        plate=mixRGB(plate,0x933456,cover(r-15.65f));
        if(left){
            float a=.988f*dx+.154f*dy,b=.988f*dy-.154f*dx;
            float d=std::sqrt(sq(std::max(std::abs(a),std::abs(b))-7.43f)+
                              sq(std::min(std::abs(a),std::abs(b))));
            unsigned petal=mixRGB(0xf2b044,0xfff68a,.63f-.019f*dy-.18f*(d-4));
            plate=mixRGB(plate,0xb37456,cover(7.18f-d));
            plate=mixRGB(plate,petal,cover(5.62f-d));
            plate=mixRGB(plate,0x51896c,cover(1.39f+.45f*boost-std::abs(std::abs(a)-std::abs(b)))*cover(6.65f-r));
            plate=mixRGB(plate,0x92e9b3,cover(2.f-r));
        } else {
            float a=std::abs(dx+.075f*dy),b=std::abs(dy-.075f*dx);
            float insert=std::sqrt(sq(a-6.25f)+sq(b-6.1f));
            plate=mixRGB(plate,0x258591,cover(7.14f-insert));
            plate=mixRGB(plate,mixRGB(0x3dc6b2,0xaffafa,.5f-.044f*dy),cover(5.8f-insert));
            float star=std::max(a,b)+3.57f*std::min(a,b);
            unsigned gold=(a>b?dy<0:dx<0)?0xfff49d:0xffc650;
            plate=mixRGB(plate,0xa56139,cover((18.5f-star)*.41f));
            plate=mixRGB(plate,gold,cover((15.3f+boost-star)*.41f));
            plate=mixRGB(plate,0xfffee7,cover(2.35f-r));
        }
        rgb=mixRGB(rgb,plate,cover(17.1f-r));
    }
    if(std::abs(dx)<23 && std::abs(dy)<24) {
        float a=left?-dx:dx;
        auto stitch=[&](float x1,float y1,float x2,float y2) {
            float u=x2-x1,v=y2-y1;
            float t=std::clamp(((a-x1)*u+(dy-y1)*v)/(u*u+v*v),0.f,1.f);
            float d=std::sqrt(sq(a-x1-t*u)+sq(dy-y1-t*v));
            rgb=mixRGB(rgb,0x7c2140,cover(1.56f+.25f*boost-d));
        };
        stitch(9,11,12,18);
        stitch(1,14,2,20);
        if(left)stitch(11,-11,17,-16);
        else {stitch(13,6,19,11);stitch(14,-5,20,-10);}
    }
    // The stickers sit below the lashes, not inside the buttons.
    if(y>213 && y<229) {
        float u=x-(left?167.1f:233.3f),v=y-(left?222.9f:224.1f);
        if(left) {
            float d=std::sqrt(sq(std::abs(u)-1.8f)+sq(v+1));
            float h=std::max(2.65f-d,v>=-1?3.02f-.9f*std::abs(u)-v*.74f:-4.f);
            rgb=mixRGB(rgb,0xf46183,cover(h+boost*.3f));
        } else rgb=mixRGB(rgb,0x44dec7,cover(2.95f-std::abs(u)-.63f*std::abs(v)));
        float dot=std::sqrt(sq(u-(left?-9:8))+sq(v+3));
        rgb=mixRGB(rgb,0x5daed5,cover(2.02f-dot));
    }
    // A short shadow on the left ala. Avoid drawing an outline along
    // the nose bridge, especially when it is just one desktop pixel wide.
    if(y>217 && y<232 && std::abs(x-201)<10) {
        float v=y-223.4f,u=x-196.65f+.23f*v;
        rgb=mixRGB(rgb,0xa15d66,.65f*cover(1.12f-std::abs(u))*smooth((5-std::abs(v))/3));
        rgb=mixRGB(rgb,0xffefe3,.57f*cover(1.65f-std::abs(x-201))*cover(2-std::abs(v+2)));
    }
    // Slight double peak of the upper lip, tapering at the corners.
    // The lower lip catches a narrow highlight just below the seam.
    if(y>235 && y<250 && std::abs(x-201)<20) {
        float u=(x-200.9f)/16.6f,a=std::abs(u);
        float v=y-240.8f+.86f*u*u-.24f*u;
        float weight=smooth((1.08f-a)/.36f);
        float bow=smooth((.32f-std::abs(a-.29f))/.32f);
        rgb=mixRGB(rgb,0xd1475c,.77f*weight*cover(1.39f+.91f*bow-std::abs(v+.29f)));
        rgb=mixRGB(rgb,0x8b253b,.78f*weight*cover(.95f+.19f*boost-.41f*a-std::abs(v)));
        rgb=mixRGB(rgb,0xf188a2,.63f*smooth((.8f-a)/.4f)*cover(1.57f-std::abs(v-2.6f)));
        rgb=mixRGB(rgb,0xffede8,.94f*cover(.81f-std::abs(v-3.24f))*smooth((.33f-std::abs(u-.13f))/.22f));
        rgb=mixRGB(rgb,0xffdee3,.35f*cover(2.43f-std::abs(v-6.6f))*weight);
    }
    return rgb;
}
