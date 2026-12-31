#pragma once
#include "model.h"

namespace garden::wardrobe {
// The portrait provides the first half of the atlas. The second half
// fills surfaces that the gloves cover, and the differences between the
// portrait costume and the short, open apron in the supplied footage.
constexpr int crown=0, cotton=128, bib=256, apron=448, leather=736, flask=784, denim=848;
constexpr int sourceWidth=256,sourceHeight=864;
constexpr int originX=278,originY=98;
inline Mapped cloth(P p,int row,float u,float v,float intensity) {
    return {p,originX+sourceWidth+u,originY+row+v,intensity};
}
inline unsigned mixRgb(unsigned a,unsigned b,float k) {
    k=std::clamp(k,0.f,1.f);
    auto channel=[&](int shift){
        return unsigned(blend(float((a>>shift)&255),float((b>>shift)&255),k))<<shift;
    };
    return channel(16)|channel(8)|channel(0);
}
inline unsigned light(unsigned c,float f) {
    auto channel=[&](int shift){
        return unsigned(std::clamp(float((c>>shift)&255)*f,0.f,255.f))<<shift;
    };
    return channel(16)|channel(8)|channel(0);
}
// Work in the patch's sewn frame so the loose ends, seam and inset
// stitches stay aligned even on the diagonally mounted patches.
inline unsigned patch(unsigned base,float x,float y,float w,float h,float slope,
                      unsigned fabric,float grain) {
    float u=x+y*slope,v=y-x*slope;
    float dx=std::abs(u)-w,dy=std::abs(v)-h;
    float d=std::max(dx,dy);
    if(d>6)return base;
    float along=dx>dy?v:u;
    float edge=.8f*std::sin(along*.37f)+.55f*std::sin(along*.93f);
    d-=edge;
    unsigned c=mixRgb(base,0x132a26,.73f*smooth((6-d)/5));
    c=mixRgb(c,light(fabric,.96f+.055f*grain+.12f*std::sin(d*1.2f)*smooth((6+d)/6)),smooth(1-d));
    float spacing=std::remainder(along+.32f*d,9.f);
    float stitch=smooth(4.6f-std::abs(d))*smooth(1.8f-std::abs(spacing));
    c=mixRgb(c,0x29352c,stitch);
    return mixRgb(c,0xc1b799,stitch*smooth(.9f-std::abs(spacing+.5f)));
}
inline void build(std::vector<unsigned>& pixels) {
    // Synthesize fine-scale threads once at load. No noise or pattern
    // generation occurs in the window's render loop.
    unsigned seed=0x8563;
    for(int i=0;i<Model::texHeight;++i)for(int j=0;j<sourceWidth;++j) {
        seed=seed*1664525u+1013904223u;
        float g=float(seed>>8)/8388608.f-1.f;
        const float x=float(j),y=float(i);
        float weave=.026f*std::sin(2.81f*x+.5f*g)+.022f*std::sin(y*2.54f);
        float fiber=1+weave+g*.055f+.019f*std::sin(x*.46f+y*.038f);
        unsigned color=0;
        if(i<cotton) {
            float a=(x+y*.88f)*.153f+.07f*std::sin(.21f*y);
            float b=(x-y*.88f)*.153f+.06f*std::sin(.27f*x);
            int ia=int(std::floor(a)),ib=int(std::floor(b));
            bool over=((ia+ib)&1)!=0;
            float s=over?a-ia:b-ib;
            float beam=.85f+.21f*std::sin(3.14159f*s)+.055f*std::sin(18.85f*s);
            float stain=.986f+.041f*std::sin(.128f*x+.08f*y)+.04f*std::sin(.23f*y-.038f*x);
            color=light(over?0xe2b675:0xd5a76c,beam*(1+g*.053f)*stain);
        } else if(i<bib) {
            color=light(0xccc9bd,fiber*(.98f+.032f*std::sin(x*.14f+y*.036f)));
        } else if(i<apron) {
            float u=x-128,v=y-bib;
            color=light(0x567f72,fiber*(1.04f-.0014f*std::abs(u)-v*.00068f));
            float seam=std::abs(u)-96+v*.035f;
            if(std::abs(seam)<6)color=light(color,.74f);
            if(std::abs(seam+4)<1.8f && i%12<7)color=mixRgb(color,0xd6d7ad,.62f);
            // Slender woven label and the worn patch by the right armhole.
            float dx=u+8,dy=v-41-.023f*dx;
            float label=std::max(std::abs(dx)-47,std::abs(dy)-10);
            color=mixRgb(color,light(0xceccae,fiber),.91f*smooth(1-label));
            if(label<0 && label>-1.5f && (i+j)%6<4)color=0x75846c;
            // Three faded marks, reconstructed from the visible shapes
            // on the cloth label in the guide's opening close-up.
            if(label<-1) {
                float loop=std::hypot((dx-23)*.53f,dy);
                float tab=std::max(std::abs((dx+6)*.58f),std::abs(dy));
                if((std::abs(dx+32)<3 && std::abs(dy)<6) ||
                   (std::abs(dx+32)<7 && std::abs(dy-5)<1.4f) ||
                   (tab<6 && tab>3.4f) || (loop>3.5f && loop<7.f) ||
                   (dy>2.f && std::abs(dx-19-1.55f*dy)<3))
                    color=mixRgb(color,0x504132,.68f+.11f*g);
            }
            color=patch(color,u-84+.042f*v,v-105,24,18,.5f,0x829777,g);
        } else if(i<leather) {
            float u=x-128,v=y-apron;
            float pleat=std::sin(u*.117f+v*.026f)+.53f*std::sin(.254f*u-.016f*v);
            float fold=.97f+.038f*pleat-.10f*smooth((v-160)/119)-.22f*smooth((36-v)/29);
            color=light(0x446b60,fold*fiber);
            // Tonal, topstitched pocket with sloping seams, tucked under
            // the tool pouch. Its bottom narrows as it follows the thigh.
            float px=u-4-.07f*(v-140),py=v-129+.14f*px;
            float line=std::max(std::abs(px)+.065f*py-24,std::abs(py)-44);
            if(line<3 && line>-4)color=light(color,.8f+.18f*std::sin(line*1.36f));
            if(std::abs(line+1.5f)<1.15f && std::fmod(std::abs(px+py),10.f)<6)
                color=mixRgb(color,0xb2b492,.69f);
            color=patch(color,u+61,v-156,16,32,.15f,0x959e85,g);
            color=patch(color,u-31,v-242,16,40,-.09f,0xaeb195,g);
            if(v>271)color=light(color,.80f);
            if(v>271&&v<274&&j%9<6)color=light(color,1.49f);
        } else if(i<flask) {
            float v=y-leather;
            color=light(0x674633,fiber*(.88f+.11f*std::sin(.14f*v)+.07f*std::sin(.28f*x)));
            if(v<7||v>40)color=light(color,.54f);
            if((std::abs(v-8)<1||std::abs(v-39)<1)&&j%9<6)color=0x9d7b50;
        } else if(i<denim) {
            float u=(x-128)/119.f,v=y-flask;
            float gleam=std::exp(-46*(u+.48f)*(u+.48f));
            color=light(0xac3024,(1-.56f*u*u+.18f*gleam-.14f*std::cos(v*.23f))*(1+g*.03f));
            color=mixRgb(color,0xeab681,gleam*.21f);
        } else {
            float folds=.056f*std::sin(x*.2f+y*.046f)+.044f*std::sin(y*.13f+x*.06f);
            color=light(0x333e56,fiber*(.86f+folds));
            // Blend in the photographed, gathered fabric above the boots.
            // The entire leg shares a single strip through the bent knee.
            float t=std::clamp((y-denim-82)/83.f,0.f,1.f);
            int sx=int(333+13*(x-128)/108-6*t)-originX;
            int sy=int(742+71*t)-originY;
            color=mixRgb(color,pixels[sy*Model::texWidth+sx],.73f*smooth(t*1.8f));
            float seam=x-227-1.4f*std::sin(t*8.2f);
            if(y>denim+56 && std::abs(seam)<5)color=light(color,.61f);
            if(y>denim+56 && std::abs(seam)<2 && i%8<4)
                color=mixRgb(color,0xa9a383,.62f);
        }
        pixels[i*Model::texWidth+sourceWidth+j]=color;
    }
}
}
