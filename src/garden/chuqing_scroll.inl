// The exhibition film starts with a silk scroll (3.0 to 12.4 s). Paint
// the lake once, without the stage frame, lettering or video watermark.
// The moon, reflected light, swallows and willow leaves move independently.
namespace westlake {
float randomUnit(unsigned seed) {
    seed^=seed>>16;seed*=0x7feb352du;seed^=seed>>15;seed*=0x846ca68bu;seed^=seed>>16;
    return float(seed&65535)/65535;
}

// Coordinates follow the 8.23 s close-up, before the crop to the moon.
// Keep both views of the painted girl on the same stone parapet.
struct View {float t,x,y,zoom;};
constexpr View frames[]{
    {2.35f,692,-112,.29f},{3.26f,700,-88,.33f},{3.83f,601,178,.35f},
    {4.20f,742,46,.63f},{4.57f,754,5,.79f},{4.86f,658,73,.91f},
    {5.03f,570,148,1.f},{5.13f,493,204,1.f},{5.23f,416,285,1.f},
    {5.30f,347,353,1.02f},{5.46f,195,516,1.03f},{5.72f,-39,792,1.08f},
    // The camera cuts under white light. Keep the bridge still during
    // the cut so the descending and returning pans never reverse on screen.
    {5.96f,-90,842,1.06f},{6.07f,-90,842,1.06f},{6.11f,-276,1330,.53f},
    {6.27f,-276,1330,.53f},{6.65f,-242,921,.53f},{6.9f,-209,792,.53f},
    {7.16f,18,614,.53f},{7.50f,151,673,.53f},{7.88f,222,539,.54f},
    {8.1f,250,479,.55f},{8.41f,282,396,.57f},{8.8f,300,350,.59f}
};
struct Landscape {
    // Compose the stationary pigment only once. The glints and swallows
    // are animated separately so they travel across the camera path.
    static constexpr int w=1350,h=1520;
    std::vector<unsigned> ink;
    explicit Landscape(const unsigned* atlas):ink(w*h) {
        auto place=[&](int x,int y,int width,int height,float rateX,float rateY,
                       int sx,int sy,int sw,int sh,int fade,float opacity){
            for(int j=0;j<height;j++){
                float py=j*rateY;
                if(py<0 || py>=sh-1)continue;
                for(int i=0;i<width;i++){
                    float px=i*rateX;
                    if(px<0 || px>=sw-1)continue;
                    const unsigned* p=atlas+(sy+int(py))*512+sx+int(px);
                    float a=px-int(px),b=py-int(py);
                    unsigned c=mixRGB(mixRGB(p[0],p[1],a),mixRGB(p[512],p[513],a),b);
                    float blend=smooth(float(std::min({i,j,width-1-i,height-1-j}))/fade)*opacity;
                    float gold=float((c>>16)&255)-float(c&255);
                    if(!sy && !sx) {
                        // Follow the painted canopy, brim and jaw. The
                        // picture outside them is the dark stage surround.
                        struct Span {float y,left,right;};
                        constexpr Span spans[]{{27,24,42},{37,12,75},{58,21,132},
                            {84,36,185},{101,47,211},{128,70,235},{139,58,248},
                            {159,59,264},{190,80,286},{211,87,297},{232,97,291},
                            {246,92,300},{256,109,286}};
                        int k=1;
                        while(k+1<int(std::size(spans)) && spans[k].y<py)++k;
                        auto l=spans[k-1],r=spans[k];
                        float t=std::clamp((py-l.y)/(r.y-l.y),0.f,1.f);
                        float margin=std::min(px-l.left-(r.left-l.left)*t,l.right+(r.right-l.right)*t-px);
                        float lip=210+.32f*(px-144);
                        float mask=smooth((margin+10)/17)*smooth((py-23)/21);
                        mask*=1-smooth((px-151)/16)*smooth((py-lip-6)/15);
                        blend=mask*smooth((256-py)/6);
                    } else if(!sy) {
                        blend=smooth((gold-12)/31)*smooth((165-py)/7)*smooth((py+1)/6);
                        blend*=smooth((146-px)/24)*smooth((px-5)/8);
                        if(px>93 && py>92)c=mixRGB(c,0xd7bc74,.84f*smooth((px-93)/13)*smooth((py-92)/13));
                    } else if(sy==528) {
                        blend*=smooth((py-44)/46)*smooth((284-py)/48);
                    } else if(sy==256) {
                        blend*=smooth((py-4)/42)*smooth((gold-9)/36);
                    } else if(sy==816) {
                        blend*=smooth((gold-9)/33);
                    }
                    unsigned& dst=ink[(y+j)*w+x+i];
                    dst=mixRGB(dst,c,blend);
                }
            }
        };
        // Soft paper at the edges of the original shot, including the
        // reflection below the arch. The painted pieces share a scale.
        for(int y=0;y<h;++y){
            float sky=smooth((y-500.f)/384),mist=smooth((y-944.f)/234);
            unsigned c=mixRGB(mixRGB(0xe5d9b8,0xe3dcca,sky),0xfff9ef,mist);
            for(int x=0;x<w;++x)ink[y*w+x]=mixRGB(c,0xfffcdd,.06f*randomUnit(y*w+x));
        }
        // The first view uses x / .8 - 510 and y / .8 - 595 in the film.
        place(603,137,739,483,.692f,.56f,0,256,512,272,97,.96f);
        place(928,510,422,458,.64f,.52f,240,816,272,240,98,.78f);
        place(0,574,416,472,.65f,.5f,240,816,272,240,88,.85f);
        place(202,709,770,429,.66f,.66f,0,528,512,288,72,1);
        // The bridge's top rail crosses the skirt. Clip the distant view
        // above the parapet before laying down the near, side-facing pose.
        for(int y=748;y<844;++y)for(int x=792;x<943;++x){
            unsigned& dst=ink[y*w+x];
            float weight=smooth((844.f-y)/9)*smooth((x-792.f)/28)*smooth((943.f-x)/24);
            dst=mixRGB(dst,0xe3dcca,weight);
        }
        for(int y=572;y<844;++y)for(int x=726;x<1037;++x)
            ink[(y+650)*w+x-721]=ink[y*w+x];
        place(781,698,140,156,1.25f,1.052f,336,0,176,166,6,1);
        place(767,506,268,206,1.25f,1.235f,0,0,336,256,9,1);
        // Independent reverse view in the unused lower strip of the map.
        place(5,1222,311,272,.76f,.872f,0,816,240,240,36,1);
    }
    unsigned sample(float x,float y,bool returning) const {
        int u=std::clamp(int(.8f*(x+510)),0,w-1);
        int v=std::clamp(int(.8f*(y+595)),0,1216);
        unsigned c=ink[v*w+u];
        if(returning && v<844){
            if(u>=726 && u<1037 && v>=572)c=ink[(v+650)*w+u-721];
            float mist=smooth((676.f-v)/111)*smooth((u-382.f)/221);
            c=mixRGB(c,0xf8eed8,mist);
        }
        return c;
    }
};
}

void Model::chuqingScroll(float t) {
    using namespace drizzle;
    static const westlake::Landscape lake(detailMap+qingPaper*qingWidth);
    float appear=ramp(t,0,.64f),unfurl=ramp(t,.69f,2.32f),moon=ramp(t,3.7f,4.87f);
    Track<westlake::View> camera(westlake::frames,t);
    float panX=camera(&westlake::View::x),panY=camera(&westlake::View::y);
    float step=1/std::max(.23f,camera(&westlake::View::zoom));
    float wash=.98f*window(t,5.72f,5.93f,6.25f,6.73f);
    float white=ramp(t,8.26f,8.62f);
    float radius=93*ramp(t,2.33f,3.51f)+321*moon;
    float h=400*appear,w=32+330*unfurl;
    float cx=490,cy=456-170*(1-appear);
    float angle=(1-appear)*.68f;
    Rotation tilt(-angle*57.29578f);
    auto put=[&](int i,unsigned color){
        rgba[i]=color|0xff000000;
        pixel->samples[i]=PixelArt::Filigree;
    };
    for(int y=0;y<side;++y)for(int x=0;x<side;++x){
        float u=(x+.5f-shift.x)/scale-cx,v=(y+.5f-shift.y)/scale-cy;
        P local=tilt.roll({u/std::max(.08f,appear),v/std::max(.08f,appear),0});
        float dx=std::abs(local.x)-w,dy=std::abs(local.y);
        float dist=std::sqrt(u*u+v*v);
        if(t>8.8f && dist+u*.32f-v*.45f<1060*ramp(t,8.8f,9.4f))continue;
        int i=y*side+x;
        if(t>=8.8f) {
            rgba[i]=0;
            pixel->samples[i]=PixelArt::None;
        }

        if(dist<radius){
            unsigned color=lake.sample(panX+u*step,panY+v*step,t>6.09f);
            color=mixRGB(color,0xfffdf8,wash+.17f*(1-wash)*ramp(t,6.2f,6.72f));
            color=mixRGB(color,0xf8efd9,white);
            float ring=smooth((dist-radius+18)/16);
            put(i,mixRGB(color,0xffecb5,ring));
        } else if(std::abs(dx)<27 && dy<224 && t<4.78f && dist>radius*moon){
            float light=std::clamp((dx+27)/54,0.f,1.f);
            unsigned tone=dy>204?0xa96e34:0xb2a49c;
            put(i,mixRGB(tone,dy>204?0xffdf8b:0xfff9ed,1-smooth(std::abs(light-.31f)*1.8f)));
        } else if(t<4.8f && dy>=220 && dy<273 && dx*dx+(dy-245)*(dy-245)<440){
            put(i,mixRGB(0x976725,0xffeb8c,smooth((21-dx)/31)));
        } else if(dx<0 && dy<166 && t<4.84f && h>170){
            float edge=.5f+.4f*std::cos(.016f*local.x+.012f*local.y+2*t);
            unsigned paper=lake.sample(682+local.x,-181+local.y,false);
            put(i,mixRGB(paper,0xe6c676,.14f+.55f*edge));
        }
    }
    auto spot=[&](float x,float y,float radius,unsigned color){
        x=scale*(cx+x)+shift.x;y=scale*(cy+y)+shift.y;
        float r=std::max(.8f,radius*scale);
        for(int j=std::max(0,int(y-r));j<std::min(side,int(y+r+1));++j)
            for(int k=std::max(0,int(x-r));k<std::min(side,int(x+r+1));++k)
                if((k-x)*(k-x)+(j-y)*(j-y)<r*r)put(j*side+k,color);
    };
    if(t<4.89f)for(int i=0;i<480;++i){
        float a=t*4.28f-i*.007f;
        float x=(212+201*unfurl)*std::sin(a),y=(260*std::cos(a*.93f)-138*std::sin(a))*(.59f+.41f*appear);
        float k=(1-i/480.f)*(1-ramp(t,4,4.89f));
        if(k>.05f) {
            spot(x,y,9*k,0xffda82);spot(x,y,4.5f*k,0xffffdf);
            float d=westlake::randomUnit(i+7);
            spot(x+56*(d-.5f),y+64*(westlake::randomUnit(i+19)-.5f),4*k*d,0xffe4a6);
        }
    }
    // A flower catches the light below the hand, then crosses the rail
    // as the close shot passes to the right (8.13 to 8.62 s).
    if(t>4.75f && t<5.86f) {
        float fade=window(t,4.75f,4.99f,5.65f,5.86f);
        float x=-236+370*ramp(t,5.22f,5.74f),y=-176+116*ramp(t,5.2f,5.7f);
        for(int j=0;j<10;++j){
            float petalAngle=t*4+j*tau/10;
            for(int k=0;k<11;++k){
                float r=k*1.5f*fade;
                spot(x+r*std::cos(petalAngle),y+r*std::sin(petalAngle)*.77f,(1+.19f*k)*fade,0xfff8d5);
            }
        }
        spot(x,y,4.5f*fade,0xf8d986);
    }
    if(t>4.46f && t<8.53f && wash<.89f)for(int i=0;i<9;++i){
        float s=t+i*1.45f,x=315*std::sin(i*7.4f+s*.82f),y=std::fmod(s*141,727.f)-360;
        if(x*x+y*y>365*365)continue;
        for(int j=-5;j<=5;++j)spot(x+j,y+std::sin(s*5)*j,3-.42f*std::abs(j),mixRGB(i%2?0x999747:0xd1ac54,0xfffdf8,std::max(wash,white)));
    }
    if(t>6.34f && t<8.29f)for(int i=0;i<3;++i){
        float phase=(t-6.24f)*.52f-.19f*i;
        float x=839*phase-411,y=110*std::sin(phase*7)-68+79*i;
        if(x*x+y*y>369*369)continue;
        float k=window(t,6.34f,6.67f,7.61f,8.29f)*smooth((369*369-x*x-y*y)/22000);
        unsigned tone=mixRGB(0x8c704b,0xfff9e8,1-k);
        for(int j=-16;j<=16;++j){
            float f=std::abs(j)/16.f;
            spot(x-12*f*f,y+f*(j-10*std::sin(t*10+i)),3.4f-2.6f*f,tone);
            spot(x+j*.65f,y+.07f*j,3.1f-2.6f*f,tone);
        }
    }
}
