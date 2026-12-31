// Both detailed costumes use the same clamped, three-channel blend.
unsigned mixRGB(unsigned a,unsigned b,float t) {
    unsigned k=unsigned(std::clamp(t,0.f,1.f)*256);
    return ((((a&0xff00ff)*(256-k)+(b&0xff00ff)*k)>>8)&0xff00ff) |
           ((((a&0xff00)*(256-k)+(b&0xff00)*k)>>8)&0xff00);
}

// Coordinates in the 22.233 s portrait crop. Keep the gold loops and
// curved corner ornaments legible as the projection crosses a pixel.
unsigned nymphDetail(float x,float y,unsigned rgb,int width,int grid) {
    auto sq=[](float n){return n*n;};
    float footprint=1240.f/grid;
    float boost=smooth((390.f-width)/216.f);
    auto cover=[&](float d){return smooth(.5f+d/(footprint*.96f));};
    float sign=x<132?-1.f:1.f;
    float dx=(x-(sign<0?92.6f:172.1f))*sign,dy=y-(sign<0?181.4f:184.5f);
    if(std::abs(dx)<29 && std::abs(dy)<29) {
        float r=std::sqrt(sq(dx)+sq(dy));
        // A slightly spiralled quatrefoil, with four tapered petals
        // joined to the same gold threads at the centre.
        float twist=-.16f+.012f*(r-10);
        float a=std::abs(dx+twist*dy),b=std::abs(dy-twist*dx);
        float lobe=std::sqrt(sq(a-7.35f)+sq(b-7.45f));
        float petal=blend(std::min(a,b),8.22f-lobe,smooth((r-4)/5.5f));
        float seam=std::min(std::abs(petal),std::abs(r-18.9f));
        unsigned field=mixRGB(0x104f98,0x079fcc,smooth((dy+13)/15));
        field=mixRGB(field,0x60f9e8,smooth((dy+.5f)/13));
        field=mixRGB(field,rgb,.18f);
        field=mixRGB(field,0x785ab2,.66f*cover(-petal));
        unsigned gold=mixRGB(0xb46a2c,0xffe784,.62f-.012f*dy-.014f*dx);
        field=mixRGB(field,gold,cover(r-19));
        field=mixRGB(field,0xc58949,.61f*cover(1.5f-seam));
        field=mixRGB(field,0xfff1a2,cover(.97f+.06f*boost-seam));
        field=mixRGB(field,0xfffbbe,cover(1.55f-r));
        // Blue enamel remains visible beneath the gold on a small sprite.
        unsigned pool=mixRGB(0x054f9b,0x49ffe6,smooth((dy+5)/14));
        field=mixRGB(field,pool,boost*.44f*cover(16-r));
        float shine=std::min(std::sqrt(sq(dx-5)+sq(dy+10)),std::sqrt(sq(dx+8)+sq(dy-7))+.45f);
        field=mixRGB(field,0xfffff2,cover(1.64f+.18f*boost-shine));
        field=mixRGB(field,0xfff8c0,cover(.66f-std::abs(r-19.6f))*smooth((6-dy)/16));
        field=mixRGB(field,0x9f5434,cover(r-21.2f));
        rgb=mixRGB(rgb,field,(.78f+.08f*boost)*cover(22.9f-r));
        // The curls sit over the outer edge of each button and end in
        // a gold point at the brow and a violet stitch below the rim.
        if(dx>6) {
            float sweep=std::sqrt(sq(dx-16.8f)+sq(dy+7.5f));
            float arc=cover(1.18f-std::abs(sweep-5.6f))*smooth((dy+14)/3);
            rgb=mixRGB(rgb,0xffda72,arc);
            rgb=mixRGB(rgb,0xfff3b4,cover(1.74f-std::abs(dx+.38f*dy-19))*smooth((dy+25)/6)*smooth((-dy-6)/5));
            float end=smooth((dx-8)/5)*smooth((28-dx)/6);
            rgb=mixRGB(rgb,0x9c65ad,cover(1.4f-std::abs(dy-15-.42f*dx))*end);
            float leaf=std::abs(dy-21+.034f*sq(dx-11));
            rgb=mixRGB(rgb,0xca843a,cover(3.5f-leaf)*end);
            rgb=mixRGB(rgb,0xffde6f,cover(2.1f-leaf)*end);
        }
    }
    if(y>201 && y<234 && std::abs(dx)<21) {
        float d=std::sqrt(std::min({sq(dx+12)+sq(dy-30),sq(dx-9)+sq(dy-28),sq(dx+1)+sq(dy-40)}));
        rgb=mixRGB(rgb,0x947a78,.67f*cover(2.45f+boost*.8f-d));
        rgb=mixRGB(rgb,0xe5fff5,.86f*cover(1.63f+boost*.64f-d));
    }
    // At desktop size give the smile a hairline of contrast. The bridge
    // and tip are shaded by the source portrait and mesh normals alone.
    float u=x-132.4f,v=y-243.3f;
    if(std::abs(u)<21 && std::abs(v)<6) {
        float d=v+1.52f*sq(u/18)-.056f*u;
        float edge=cover(.88f+.17f*boost-std::abs(d));
        float lip=cover(2.73f-std::abs(d-3.05f))*smooth((14-std::abs(u+2))/8);
        rgb=mixRGB(rgb,0xff7b3e,.28f*lip);
        rgb=mixRGB(rgb,0x934332,(.48f+.27f*boost)*edge*smooth((18-std::abs(u))/5));
        rgb=mixRGB(rgb,0xffeacc,.62f*cover(.74f-std::abs(d-1.55f))*smooth((12-std::abs(u-2))/6));
    }
    return rgb;
}
