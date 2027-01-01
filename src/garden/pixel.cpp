#include "pixel.h"

namespace garden {
namespace {
constexpr unsigned ink=0x241c2b,espresso=0x472835,gold=0xffce72,cream=0xffedb5;
constexpr unsigned darkGreen=0x12343b,lightGreen=0x69b190;

// Individual ramps for the two dresses and shared animated props.
// Classic uses the colours of the reference fabrics directly.
unsigned paint(PixelArt::Part part,int r,int g,int b) {
    int l=(r*3+g*6+b)/10;
    auto ramp=[&](int center,int spacing,unsigned a,unsigned c,unsigned d,
                  unsigned e,unsigned f,unsigned h) {
        int v=l-center;
        return v<-2*spacing?a:v<-spacing?c:v<0?d:v<spacing?e:v<2*spacing?f:h;
    };
    using A=PixelArt;
    switch(part) {
    case A::Filigree:
    case A::Stage: {
        // Keep the hue of the foil inlays. Posterize by value so dark
        // satin folds still have steps even when the highlight is bright.
        int step=l<72?6:14;
        auto q=[&](int c){return std::min(255,(c+step/2)/step*step);};
        return (q(r)<<16)|(q(g)<<8)|q(b);
    }
    case A::Yarn:return ramp(159,28,0x713556,0x9d4370,0xc85f91,0xe583ac,0xffa9c8,0xffd4e8);
    case A::Blonde:return ramp(166,32,0x773d30,0xa75d3a,0xd49257,0xf5bc77,0xffdc95,0xffefc3);
    case A::Porcelain:return ramp(176,25,0x955267,0xbc7282,0xe39699,0xffbdb5,0xffdacb,0xffede0);
    default:
        if(g>r+8)return l<82?darkGreen:l<130?0x30856c:lightGreen;
        if(r>g+38)return r>223?(g>146?gold:0xff8946):0xdf4344;
        return ramp(134,35,ink,espresso,0x915044,0xbf8766,gold,cream);
    }
}
}

void PixelArt::begin(int width) {
    displaySize=width?width:2*size;
    // Preserve the small-size downsampling ratio across costumes.
    int factor=(320+displaySize-1)/displaySize;
    // Preserve inlaid hearts, pearl rims and the woven hat in large
    // previews. The desktop-size grid and its allocation stay unchanged.
    int limit=skin==Costume::Leo?1008:skin==Costume::Tulip?1800:
              skin==Costume::Wilis || skin==Costume::Chuqing?1200:skin==Costume::Kitty?816:672;
    grid=std::min(limit,displaySize*factor);
    source.resize(grid*grid);
    result.resize(source.size());
    samples.assign(source.size(),None);
    current=None;
    props=desk=false;
    translucent=skin==Costume::Tulip;
}

// Keep facial colour and embroidery at the full raster resolution.
void PixelArt::finish() {
    const int n=resolution();
    for(int y=0;y<n;++y)for(int x=0;x<n;++x) {
        int i=y*n+x;
        unsigned c=source[i],a=c>>24;
        if(translucent && a && (a<255 || samples[i]==Filigree)) {
            result[i]=c;
            continue;
        }
        if(a<96) {
            bool border=x && x+1<n && y && y+1<n &&
                ((source[i-1]|source[i+1]|source[i-n]|source[i+n])>>24)>=128;
            // Outlining both sides of a one-pixel vine would triple its
            // width. Keep only the contour of the solid parts behind it.
            unsigned contour=0xff251932;
            if(border) {
                auto solid=[&](int at){return source[at] && samples[at]!=Filigree;};
                border=solid(i-1)||solid(i+1)||solid(i-n)||solid(i+n);
                // A warm contour along exposed skin keeps the jaw from
                // merging with the dark microphone cable and ringlets.
                if(skin==Costume::Tulip) {
                    contour=0xff493243;
                    if(samples[i-1]==Jaw || samples[i+1]==Jaw || samples[i-n]==Jaw || samples[i+n]==Jaw)
                        contour=0xffac6c59;
                } else if(skin==Costume::Nymph) {
                    auto skinEdge=[&](int j){return samples[j]==Jaw || samples[j]==Neck;};
                    int adjacent=skinEdge(i-1)+skinEdge(i+1)+skinEdge(i-n)+skinEdge(i+n);
                    if(adjacent)contour=adjacent>1?0xffa86859:0xffbc806a;
                } else if(samples[i-1]==Jaw || samples[i+1]==Jaw || samples[i-n]==Jaw || samples[i+n]==Jaw)
                    contour=skin==Costume::Classic?0xff694755:0xff9c596c;
            }
            result[i]=border?contour:0;
            continue;
        }
        Part p=samples[i];
        // Keep the fingers in front of the prop, with the palm behind
        // it. The pre-prop colour is already in the output buffer.
        if(props && p==Grip && result[i])continue;
        if(desk && c!=result[i])p=Stage;
        else if(!p || (props && c!=result[i]))p=Effect;
        if((skin==Costume::Kitty || skin==Costume::Tulip) && (p==Face || p==Hair || p==Hat || p==Stage || p==Jaw) &&
           x && y && x+1<n && y+1<n) {
            // Restore fine woven edges before reduction. Never mix a
            // transparent neighbour or an adjacent material into skin.
            int sum=0;
            auto luma=[](unsigned color){return int((color>>16)&255)+2*int((color>>8)&255)+int(color&255);};
            int center=luma(c);
            for(int k:{i-1,i+1,i-n,i+n})
                if(samples[k]==p && source[k]>>24)sum+=center-luma(source[k]);
            int delta=std::clamp(sum/22,-13,13);
            if(delta) {
                auto boost=[&](int shift){return unsigned(std::clamp(int((c>>shift)&255)+delta,0,255))<<shift;};
                c=boost(16)|boost(8)|boost(0);
            }
        }
        if(p==Face || p==Jaw || p==Neck || p==Grip || p==Furniture ||
           ((skin==Costume::Classic || skin==Costume::Kitty || skin==Costume::Wilis || skin==Costume::Chuqing || skin==Costume::Tulip || skin==Costume::Leo) && p!=Effect)){
            result[i]=c|0xff000000;
            continue;
        }
        int r=(c>>16)&255,g=(c>>8)&255,b=c&255;
        if(a!=255){r=r*255/a;g=g*255/a;b=b*255/a;}
        result[i]=0xff000000|paint(p,r,g,b);
    }
}

void PixelArt::blit(unsigned* dst,int width) const {
    if(width==grid) {
        std::copy(result.begin(),result.end(),dst);
        return;
    }
    if(width<grid) {
        // The mist and spirit feathers use premultiplied coverage. Preserve
        // their alpha when reducing the desktop's supersampled image.
        if(translucent && grid%width==0) {
            int k=grid/width;
            for(int y=0;y<width;++y)for(int x=0;x<width;++x){
                unsigned r=0,g=0,b=0,a=0;
                for(int j=0;j<k;++j)for(int i=0;i<k;++i){
                    unsigned c=result[(k*y+j)*grid+k*x+i];
                    a+=c>>24;r+=(c>>16)&255;g+=(c>>8)&255;b+=c&255;
                }
                int n=k*k;
                dst[y*width+x]=(a/n<<24)|(r/n<<16)|(g/n<<8)|(b/n);
            }
            return;
        }
        if(grid==2*width) {
            // Exact 2x reduction, with the fractional path's 3/8 coverage.
            for(int y=0;y<width;++y)for(int x=0;x<width;++x) {
                auto p=result.data()+2*(y*grid+x);
                unsigned a=p[0],b=p[1],c=p[grid],d=p[grid+1];
                unsigned count=(a!=0)+(b!=0)+(c!=0)+(d!=0);
                auto channel=[&](int k){
                    return ((((a>>k)&255)+((b>>k)&255)+((c>>k)&255)+((d>>k)&255))/count)<<k;
                };
                dst[y*width+x]=count<2?0:0xff000000u|channel(16)|channel(8)|channel(0);
            }
            return;
        }
        // Keep a thin thread or lash visible when the grid is reduced.
        // Integrate occupied area only, then quantize the silhouette back
        // to opaque or transparent so there is no halo on the desktop.
        for(int y=0;y<width;++y)for(int x=0;x<width;++x) {
            int left=x*grid,top=y*grid;
            int r=0,g=0,b=0,total=0;
            for(int sy=top/width;sy*width<top+grid;++sy) {
                int dy=std::min(top+grid,(sy+1)*width)-std::max(top,sy*width);
                for(int sx=left/width;sx*width<left+grid;++sx) {
                    unsigned c=result[sy*grid+sx];
                    if(!c)continue;
                    int dx=std::min(left+grid,(sx+1)*width)-std::max(left,sx*width);
                    int w=dx*dy;
                    total+=w;
                    r+=w*((c>>16)&255);g+=w*((c>>8)&255);b+=w*(c&255);
                }
            }
            dst[y*width+x]=total<grid*grid*3/8?0u:
                0xff000000u|((r/total)<<16)|((g/total)<<8)|(b/total);
        }
        return;
    }
    for(int y=0;y<width;++y) {
        int row=((2*y+1)*grid/(2*width))*grid;
        for(int x=0;x<width;++x)dst[y*width+x]=result[row+(2*x+1)*grid/(2*width)];
    }
}
}
