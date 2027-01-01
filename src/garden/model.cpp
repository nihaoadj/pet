#include "model.h"
#include "seating.h"
#include "painter.h"
#include "wardrobe.h"
#include "kitty_entry.h"
#include "wilis_motion.h"
#include "idol_motion.h"
#include "chuqing_motion.h"
#include "nymph_motion.h"
#include "nymph_drape.h"
#include "food_art.h"
#include <emmintrin.h>

namespace garden {
namespace {
constexpr float tau=6.28318530718f;
constexpr unsigned idolFace=0x1000000,videoFace=0x1000001,nymphSkin=0x1000002,idolSkin=0x1000003;
constexpr unsigned nymphCloth=0x1000004,classicVideo=0x1000005,nymphBraid=0x1000006;
constexpr unsigned kittyFabric=0x1000007,wilisSilk=0x1000008,wilisVeil=0x1000009;
constexpr unsigned wilisHair=0x100000a,wilisFace=0x100000b;
constexpr unsigned kittySkin=0x100000c,wilisCollar=0x100000d,wilisPearl=0x100000e;
constexpr unsigned tulipSilk=0x100001c,tulipFace=0x100001d,tulipTwine=0x100001e;
constexpr unsigned tulipGlass=0x2000000,tulipVeil=0x100001f,tulipSatin=0x1000020;
constexpr unsigned tulipWing=0x1000021;
constexpr unsigned leoFabric=0x1000022,leoFold=0x1000023;
constexpr unsigned qingSilk=0x100000f,qingFace=0x1000010,qingStraw=0x1000011,qingYarn=0x1000012,qingSkin=0xf9dbcf;
#include "nymph_detail.inl"
#include "kitty_skin.inl"
#include "idol_face.inl"
#include "classic_detail.inl"
constexpr int texX=wardrobe::originX,texY=wardrobe::originY;
constexpr unsigned skin=0xc7927b,
    leather=0x42312b,green=0x34574a,glove=0xc8c3ab,brass=0xbd9561;
float shade(float x,float z) {return .73f+.32f*z-.20f*x;}
unsigned tint(unsigned rgb,float light) {
    int c=std::clamp(int(255.99f*light),0,319);
    if(c<=256)return 0xff000000|((((rgb&0xff00ff)*c)>>8)&0xff00ff)|((((rgb&0xff00)*c)>>8)&0xff00);
    auto channel=[&](int shift){return std::min(255,(int((rgb>>shift)&255)*c)>>8)<<shift;};
    return 0xff000000|channel(16)|channel(8)|channel(0);
}
}

void Model::init(Gdiplus::Bitmap& image) {
    using namespace Gdiplus;
    if(image.GetWidth()!=810 || image.GetHeight()!=1080)return;
    // UVs below refer to the original high resolution portrait. Keep only
    // the occupied strip in memory, and light it for the brighter costume.
    Rect rect(texX,texY,wardrobe::sourceWidth,wardrobe::sourceHeight);
    BitmapData data{};
    if(image.LockBits(&rect,ImageLockModeRead,PixelFormat32bppARGB,&data)!=Ok)return;
    texture.resize(texWidth*texHeight);
    for(int y=0;y<rect.Height;++y) {
        auto src=reinterpret_cast<const unsigned*>(static_cast<const BYTE*>(data.Scan0)+y*data.Stride);
        for(int x=0;x<rect.Width;++x) {
            const int v=y+texY,u=x+texX;
            float gain=v<169?2.02f:v<282?1.15f:v<353?1.23f:v<443?1.42f:
                       v<480?1.58f:v<730?1.60f:v<820?1.57f:1.91f;
            if(v>480 && v<565 && u>=411)gain=1.93f;
            auto channel=[&](int shift) {
                const float c=float((src[x]>>shift)&255);
                float value=c*gain+5;
                if(v<169)value*=shift==16?1.06f:shift==0?.89f:1.f;
                if(u>=346 && u<=447 && v>=201 && v<270) {
                    // Warmer reflected light on the cheekbones below the
                    // hat. Keep the freckles and the original skin shading.
                    float cheek=smooth((v-207.f)/34)*smooth((52.f-std::abs(u-396))/12);
                    value+=cheek*(shift==16?18.f:shift==8?7.f:3.f);
                }
                if(v>201&&v<243) {
                    int dx=std::min(std::abs(u-368),std::abs(u-425)),dy=v-222;
                    float weight=smooth((367.f-dx*dx-dy*dy)/210);
                    value+=weight*(shift==16?17.f:12.f);
                    value*=1+weight*(shift==16?.13f:.25f);
                }
                return unsigned(std::clamp(value,0.f,255.f))<<shift;
            };
            texture[y*texWidth+x]=channel(16)|channel(8)|channel(0);
        }
    }
    image.UnlockBits(&data);
    wardrobe::build(texture);
}

Model::Vertex Model::project(Mapped v) const {
    if(seatDrop>0)sitting::drape(v,seatPivot,seatDrop,seatReach,seatLegs);
    P p=rotate(v.p);
    return {(484+ratio*(p.x-95))*scale+shift.x,(453+ratio*(p.y-208))*scale+shift.y,
            p.z,v.u-texX,v.v-texY,v.light};
}

// Orthographic projection makes screen-space interpolation exact. Zero
// selects the base atlas, and named materials select detail maps or ramps.
void Model::triangle(const Vertex& a,const Vertex& b,const Vertex& c,unsigned material,bool twoSided) {
    const bool foldLayer=material==leoFold;
    if(foldLayer)material=leoFabric;
    if(recording){recording->push_back({a,b,c,material});return;}
    float bx=b.x-a.x,by=b.y-a.y,cx=c.x-a.x,cy=c.y-a.y;
    float area=bx*cy-by*cx;
    // Closed rings wind outward. Reject their far side and triangles
    // too narrow to cover any pixel centers before testing texels.
    if(area<.0001f && (!twoSided || area>-.0001f))return;
    int x0=std::max(0,int(std::min({a.x,b.x,c.x})+.499f));
    int x1=std::min(side-1,int(std::max({a.x,b.x,c.x})-.499f));
    int y0=std::max(0,int(std::min({a.y,b.y,c.y})+.499f));
    int y1=std::min(side-1,int(std::max({a.y,b.y,c.y})-.499f));
    if(x0>x1||y0>y1)return;
    float inv=1/area,db=cy*inv,dc=-by*inv;
    for(int y=y0;y<=y1;++y) {
        float v=((x0+.5f-a.x)*cy-(y+.5f-a.y)*cx)*inv;
        float w=((y+.5f-a.y)*bx-(x0+.5f-a.x)*by)*inv;
        int at=y*side+x0;
        for(int x=x0;x<=x1;++x,v+=db,w+=dc,++at) {
            if(v<-.0001f || w<-.0001f || v+w>1.0001f)continue;
            float z=a.z+v*(b.z-a.z)+w*(c.z-a.z);
            if(z<depth[at])continue;
            unsigned rgb=material;
            bool jaw=false;
            const bool tulipMap=material==tulipSilk || material==tulipFace;
            if(tulipMap || material==leoFabric || material==qingSilk || material==qingFace || !material || material==videoFace || material==idolFace || material==nymphCloth ||
               material==classicVideo || material==kittyFabric || material==kittySkin ||
               material==wilisSilk || material==wilisFace || material==wilisCollar) {
                const bool wilisMap=material==wilisSilk || material==wilisFace || material==wilisCollar;
                const bool kittyMap=material==kittyFabric || material==kittySkin;
                const bool qingMap=material==qingSilk || material==qingFace;
                int width=material==leoFabric?leoWidth:tulipMap?tulipWidth:qingMap?qingWidth:wilisMap?wilisWidth:kittyMap?kittyWidth:material==classicVideo?classicWidth:
                          material==idolFace?idolSize:material?nymphWidth:texWidth;
                int height=material==leoFabric?leoHeight:tulipMap?tulipHeight:qingMap?qingHeight:wilisMap?wilisHeight:kittyMap?kittyHeight:material==classicVideo?classicHeight+288:
                           material==idolFace?idolSize:material?nymphHeight:texHeight;
                float u=std::clamp(a.u+v*(b.u-a.u)+w*(c.u-a.u),0.f,width-1.01f);
                float t=std::clamp(a.v+v*(b.v-a.v)+w*(c.v-a.v),0.f,height-1.01f);
                float lid=0;
                unsigned lidColor=0;
                if(material==tulipFace) {
                    jaw=t>=690;
                    // A two-frame squeeze at the iris. The highlights in the
                    // cheeks and the segmented brow remain fixed throughout.
                    if(tulipBlink>0 && t>532 && t<701) {
                        float dx=std::abs(std::abs(u-350)-95);
                        float mask=smooth((85-dx)/24);
                        float iris=u<350?621.f:617.f,dy=t-iris;
                        float k=1-.51f*tulipBlink*mask;
                        // Contract just the iris and enamel. Fill the area
                        // vacated by the rim with a rounded orbital shadow.
                        // Keep each cheek stone fixed in the original UVs.
                        float h=std::abs(dy);
                        float outer=smooth((1.40f-dx*dx/5740-dy*dy/5960)/.50f);
                        if(dy>0)outer*=smooth((76-h-.22f*dx)/9);
                        k=blend(1,k,outer);
                        float rim=(69.f-9*smooth(dx/60))*k;
                        if(h<rim)t=iris+dy/k;
                        float shade=smooth((1.03f-dx*dx/4700-(dy+9)*(dy+9)/6780)/1.01f);
                        lid=smooth((h-rim+14)/12)*outer*mask*smooth(tulipBlink*5);
                        unsigned warm=mixRGB(0xffdfbf,0xf4b492,smooth((std::abs(u-350)-65)/82));
                        unsigned shadow=mixRGB(0xb46c5a,0xffc699,smooth((dy+26)/61));
                        lidColor=mixRGB(warm,shadow,shade);
                    }
                }
                const auto* q=(material?detailMap:texture.data())+int(t)*width+int(u);
                auto lerp=[](unsigned l,unsigned r,int k) {
                    unsigned a1=((l&0xff00ff)*(256-k)+(r&0xff00ff)*k)>>8;
                    unsigned a2=((l&0xff00)*(256-k)+(r&0xff00)*k)>>8;
                    return (a1&0xff00ff)|(a2&0xff00);
                };
                int k=int(256*(u-int(u)));
                rgb=lerp(lerp(q[0],q[1],k),lerp(q[width],q[width+1],k),int(256*(t-int(t))));
                if(material==tulipFace){
                    // Polished gold catches the key on the inside of the
                    // enamel. Move its reflection as the button turns.
                    if(t>547 && t<680){
                        float xEye=(std::abs(u-350)-95)/49,yEye=(t-(u<350?621:617))/46;
                        float iris=xEye*xEye+yEye*yEye;
                        if(iris<1.08f){
                            float dx=xEye+.49f+(u<350?-1:1)*.49f*turn.s;
                            float dy=yEye+.58f;
                            float glint=smooth((.067f-dx*dx-dy*dy)/.062f);
                            float gleam=smooth((1.06f-iris)/.24f)*smooth((iris-.48f)/.36f);
                            rgb=mixRGB(rgb,0xfff9c7,.47f*glint+.23f*gleam*smooth((yEye+.15f)/.94f));
                        }
                    }
                    if(lid>0)rgb=mixRGB(rgb,lidColor,lid);
                }
                if(material==qingFace) {
                    jaw=t>307;
                    // Use depth for the horizontal coordinate of the 35.25 s
                    // profile. The near button and its four threads keep
                    // their frontal UVs until they actually turn out of sight.
                    float localDepth=a.h+v*(b.h-a.h)+w*(c.h-a.h);
                    if(t>233 && t<338 && std::abs(u-256)<39) {
                        // The 44.02 s tip is registered at x=40 in the spare strip.
                        float mask=smooth((39-std::abs(u-256))/15)*smooth((t-233)/29)*smooth((338-t)/22);
                        const auto* nose=q-216;
                        unsigned shade=lerp(lerp(nose[0],nose[1],k),lerp(nose[width],nose[width+1],k),int(256*(t-int(t))));
                        rgb=mixRGB(rgb,shade,mask);
                    }
                    float temple=smooth((17-localDepth)/11);
                    rgb=mixRGB(rgb,0xe1af9c,temple);
                    if(qingProfile>0 && t>267) {
                        float d=localDepth;
                        float sideU=std::abs(u-256);
                        // Sample inside the profile silhouette. The lip
                        // tapers from (313,222) to (289,235) in this view.
                        float cheek=smooth((t-278)/23)*smooth((d-13)/11);
                        float lip=smooth((t-317)/21);
                        float row=std::clamp(194+1.12f*(t-316)-.10f*(d-34),164.f,266.f);
                        float edge=292+20*smooth((row-164)/16)-4*smooth((row-224)/12)-9*smooth((row-236)/22);
                        float sx=std::clamp(297+1.55f*(d-34)-.57f*sideU+12.5f*lip,235.f,edge);
                        float sy=qingSide+row;
                        cheek*=1-smooth((279-sx)/17)*smooth((219-row)/12);
                        const auto* s=detailMap+int(sy)*width+int(sx);
                        int val=int(256*(sx-int(sx)));
                        auto sample=lerp(lerp(s[0],s[1],val),lerp(s[width],s[width+1],val),int(256*(sy-int(sy))));
                        float lipMask=smooth((t-316)/16)*smooth((380-t)/18)*smooth((55-sideU)/12);
                        rgb=mixRGB(rgb,sample,qingProfile*cheek*(.76f+.24f*lipMask));
                    }
                    // Let the underside of the chin fall into the warm
                    // reflected light of the neck. Use head-local depth
                    // so this follows the jaw as it turns and tips up.
                    if(t>354) {
                        float under=smooth((t-367)/32);
                        float hollow=smooth((31-localDepth)/13);
                        float shade=under*(.19f+.16f*hollow)+.09f*hollow*smooth((t-354)/25);
                        rgb=mixRGB(rgb,0x985d51,shade);
                    }
                }
                if(material==wilisFace) {
                    jaw=t>319;
                    if(wilisProfile>0 && t>250) {
                        // Project the 126.5 s view onto the eye, pendant
                        // and lip. Clamp inside the face, away from the
                        // pointing hand and grey background of the shot.
                        float zLocal=a.h+v*(b.h-a.h)+w*(c.h-a.h);
                        float bridge=smooth((t-322)/19);
                        float sx=blend(257.7f-3.34f*zLocal,254.8f-3.47f*zLocal,bridge);
                        sx=std::clamp(sx,120.f+9.3f*bridge,190.f);
                        float sy=wilisSide+std::clamp(t-16+11*smooth((318-t)/31),251.f,366.f);
                        float edge=std::abs(u-207.5f);
                        float mask=smooth((t-250)/28)*smooth((zLocal-16)/9);
                        if(t>375) {
                            float lift=smooth((t-375)/11);
                            rgb=mixRGB(rgb,0xe9bcc8,lift*wilisProfile*.48f);
                            mask*=1-lift;
                        }
                        const auto* s=detailMap+int(sy)*width+int(sx);
                        int sub=int(256*(sx-int(sx)));
                        auto color=lerp(lerp(s[0],s[1],sub),lerp(s[width],s[width+1],sub),int(256*(sy-int(sy))));
                        float crease=smooth((zLocal-30.8f)/1.9f)*smooth((36.4f-zLocal)/.88f);
                        crease*=1-smooth(std::abs(t-367.4f+(35.6f-zLocal)*.26f)/3.9f);
                        color=mixRGB(color,0x824459,.76f*crease);
                        rgb=mixRGB(rgb,color,wilisProfile*mask*(.89f+.11f*smooth((edge-24)/18)));
                    }
                } else if(material==wilisCollar) {
                    // Only sample clean skin on either side of the pendant
                    // in the 83 s close-up. The jewels are separate meshes.
                    float lateral=std::abs(u-227),heightAtNeck=t-wilisBodice;
                    float weight=smooth((heightAtNeck-18)/14)*smooth((57-heightAtNeck)/13)*smooth((61-lateral)/18);
                    weight*=smooth((lateral-blend(16,6,smooth((heightAtNeck-32)/9)))/6);
                    float line=heightAtNeck+.36f*lateral-56;
                    float fold=smooth((lateral-4)/11)*smooth((62-lateral)/24);
                    auto base=mixRGB(0xf6cdcb,0xca868c,.24f*fold*(1-smooth(std::abs(line)/10)));
                    base=mixRGB(base,0xffeee6,.45f*fold*(1-smooth(std::abs(line+10)/9)));
                    rgb=mixRGB(base,rgb,.56f*weight);
                } else if(material==wilisSilk) {
                    if(t>wilisTrain+144 && t<wilisPearls) {
                        float glow=smooth((t-wilisTrain-144)/120);
                        rgb=mixRGB(rgb,0x2989eb,.36f*glow);
                        rgb=mixRGB(rgb,0x7fe7ff,smooth((t-wilisTrain-254)/28)*.64f);
                    }
                }
                if(material==kittySkin) {
                    jaw=t>243;
                    // The threaded button is a separate, moving shell.
                    // Leave a recess behind it when it turns or squints.
                    if(t>178 && t<232){
                        float ux=std::abs(u-160)-43.8f,uy=t-204.8f;
                        float mask=smooth((634-ux*ux-uy*uy)/146);
                        unsigned socket=mixRGB(0x74374d,0xd58f90,smooth((uy+17)/32));
                        rgb=mixRGB(rgb,socket,mask);
                    }
                    if(kittyProfile>0) {
                        float d=a.h+v*(b.h-a.h)+w*(c.h-a.h);
                        rgb=profileKitty(rgb,u-160,t,d,kittyProfile);
                    }
                }
                if(material==videoFace && t>148 && t<278) {
                    rgb=nymphDetail(u+.5f,t+.5f,rgb,pixel->displaySize,side);
                    jaw=t>214 && u>76 && u<189;
                }
                if(material==idolFace && t>109) {
                    rgb=idolDetail(u+96.5f,t+64.5f,rgb,side);
                    jaw=t>169 && u>60 && u<151;
                }
                if(material==classicVideo && t>176 && t<352) {
                    rgb=classicDetail(u+.5f,t+.5f,rgb,pixel->displaySize,classicProfile);
                    // Align the two mouth corners on the moving cheek
                    // mesh. During deceleration the lips close gradually.
                    if(!familyPose && classicSmile>0 && t>282 && t<337 && u>177 && u<263) {
                        float du=u-219.5f,dt=t-308;
                        float lipU=334.6f+.658f*du,lipV=619.8f+.625f*dt;
                        auto s=detailMap+int(lipV)*width+int(lipU);
                        int f=int((lipU-int(lipU))*256);
                        auto smile=lerp(lerp(s[0],s[1],f),lerp(s[width],s[width+1],f),int((lipV-int(lipV))*256));
                        float fade=smooth((43-std::abs(du))/13)*smooth((26-std::abs(dt))/11);
                        rgb=mixRGB(rgb,smile,classicSmile*fade);
                    }
                    if(classicProfile>0 && t>247)
                        rgb=classicSide(u+.5f,t+.5f,rgb,classicSmile,classicProfile,classicLookUp);
                    jaw=t>260 && u>135 && u<301;
                }
            }
            float light=a.h+v*(b.h-a.h)+w*(c.h-a.h);
            if(material==tulipTwine) {
                // The groove follows the wound fibre, including the exposed
                // ends of the cords. Suppress sub-pixel grooves on small grids.
                float u=a.u+v*(b.u-a.u)+w*(c.u-a.u);
                float phase=a.v+v*(b.v-a.v)+w*(c.v-a.v);
                float twist=std::cos(u+.46f*std::sin(phase));
                float fibre=std::cos(3.6f*u+.34f*phase);
                float gain=smooth((side-340.f)/920);
                float seam=std::max(0.f,twist);
                seam*=seam;seam*=seam*seam;seam*=seam;
                light+=gain*(.041f*fibre-.195f*seam);
                rgb=mixRGB(0x44343b,0xb8aa98,(light-.33f)*2.96f);
                rgb=mixRGB(rgb,0xe6d9c2,(light-.66f)*3.97f);
                rgb=mixRGB(rgb,0xfffcf3,(light-.9f)*6.8f);
                light=1;
            }
            if(material==idolFibre) {
                float length=a.u+v*(b.u-a.u)+w*(c.u-a.u);
                float hue=a.v+v*(b.v-a.v)+w*(c.v-a.v);
                rgb=idolFibreColor(length,hue,light,side);
                light=1;
            }
            if(material==qingYarn) {
                float yarn=a.u+v*(b.u-a.u)+w*(c.u-a.u);
                float red=a.v+v*(b.v-a.v)+w*(c.v-a.v);
                // Travelling grooves follow distance along each lock. Reduce
                // contrast below the sampling limit of the desktop grid.
                float ridge=std::cos(2.8f*yarn);
                float fibre=side<560?0:.063f*ridge-.043f*ridge*ridge;
                float tinting=(red-110)*.003f;
                float glow=light+fibre+tinting-.032f;
                rgb=mixRGB(0x231519,0x4c3029,(glow-.16f)*2);
                rgb=mixRGB(rgb,0x805743,(glow-.63f)*2.3f);
                rgb=mixRGB(rgb,0xd1a576,(glow-1.03f)*2.4f);
                light=1;
            }
            if(material==qingStraw) {
                float row=a.u+v*(b.u-a.u)+w*(c.u-a.u);
                int i=416+int(std::abs(row)*3)%46;
                unsigned straw=detailMap[877*qingWidth+i];
                // Winding follows the length of the folded edge. Fine
                // fibres cross each coil and recede under the curled lip.
                float along=a.v+v*(b.v-a.v)+w*(c.v-a.v);
                float stitch=side<660?0:std::sin(3.2f*along+.87f*row);
                float rib=std::cos(row*2.29f+.11f*stitch);
                float weave=.67f+(side<600?.16f:.32f)*rib+.035f*stitch;
                rgb=mixRGB(0xae895d,0xffefd7,weave);
                rgb=mixRGB(rgb,straw,.19f);
            }
            if(material==wilisPearl) {
                float nx=a.u+v*(b.u-a.u)+w*(c.u-a.u);
                float ny=a.v+v*(b.v-a.v)+w*(c.v-a.v);
                float shine=(nx+.38f)*(nx+.38f)+(ny+.32f)*(ny+.32f);
                rgb=mixRGB(0x657394,0xdbeaff,smooth(.49f+.78f*ny-.18f*nx));
                rgb=mixRGB(rgb,0xfaffff,smooth((nx*nx+ny*ny-.39f)/.39f));
                rgb=mixRGB(rgb,0xffffff,1-smooth(shine*9));
                light=1;
            }
            if(material==wilisHair) {
                // The two vertex channels encode the rose dip and the
                // cool blue band. Neither is tied to a camera projection.
                float rose=a.u+v*(b.u-a.u)+w*(c.u-a.u);
                float ice=a.v+v*(b.v-a.v)+w*(c.v-a.v);
                unsigned low=mixRGB(0x182145,0x4c204b,rose);
                unsigned mid=mixRGB(mixRGB(0x475daf,0x75aabc,ice),0xbd6f9b,rose);
                unsigned high=mixRGB(mixRGB(0x9fc0fa,0xb5f1ff,ice),0xf4bbd4,rose);
                rgb=mixRGB(low,mid,light*1.86f);
                rgb=mixRGB(rgb,high,(light-.54f)*2.36f);
                rgb=mixRGB(rgb,0xe7f7ff,(light-.98f)*3.8f);
                light=1;
            }
            if(material==idolFace || material==videoFace)light=.73f+.27f*light;
            if(material==nymphCloth)light=.55f+.45f*light;
            if(material==qingFace)light=.82f+.195f*smooth((light-5)/27);
            if(material==wilisFace)light=.91f+.123f*smooth((light-12)/26);
            if(material==wilisSilk)light=.58f+.42f*light;
            if(material==wilisVeil) {
                unsigned silk=mixRGB(0x8197d8,0xfff9ff,std::clamp(light-.29f,0.f,1.f));
                rgb=rgba[at]?mixRGB(rgba[at],silk,.31f):silk;
                light=1;
            }
            if(material==kittyFabric)light=.62f+.38f*light;
            if(material==kittySkin)light=.995f+.041f*smooth((light-23)/15);
            if(material==classicVideo)light=.72f+.28f*light;
            if(!material && classic()) {
                switch(pixel->current) {
                case PixelArt::Belt:rgb=mixRGB(rgb,0x423039,.35f);break;
                case PixelArt::Bottle:rgb=mixRGB(rgb,0xeb4761,.29f);break;
                case PixelArt::Boot:rgb=mixRGB(rgb,0x604543,.47f);break;
                case PixelArt::Jeans:rgb=mixRGB(rgb,0x434f7b,.49f);break;
                case PixelArt::Tools:rgb=mixRGB(rgb,0x926652,.52f);break;
                default:break;
                }
            }
            if(material==idolSkin) {
                rgb=mixRGB(0xc0768b,0xffccca,(light-.55f)/.31f);
                rgb=mixRGB(rgb,0xffeee8,(light-.86f)/.27f);
                light=1;
            }
            if(material==nymphSkin) {
                // Warm reflected light under the jaw, even in a rear view.
                rgb=mixRGB(0xcd806c,0xffc9ac,(light-.54f)/.32f);
                rgb=mixRGB(rgb,0xffefd8,(light-.86f)/.29f);
                light=1;
            }
            if(material==nymphBraid) {
                rgb=mixRGB(0x58322a,0xce9056,(light-.15f)/.41f);
                rgb=mixRGB(rgb,0xf3c98d,(light-.56f)/.23f);
                rgb=mixRGB(rgb,0xffefce,(light-.79f)/.33f);
                light=1;
            }
            if(material==tulipWing){
                // Jade shadow and warm reflections carried on the moving
                // membrane. A cool rim remains visible over white windows.
                float t=a.u+v*(b.u-a.u)+w*(c.u-a.u);
                float f=a.v+v*(b.v-a.v)+w*(c.v-a.v);
                float glowLine=smooth((.22f-std::abs(f+.54f-.26f*t))/.21f);
                float high=smooth((light-.77f)/.43f);
                rgb=mixRGB(0x88adb4,0xd4efda,high);
                rgb=mixRGB(rgb,0xffedc5,smooth((f+.31f)/1.2f)*.94f);
                rgb=mixRGB(rgb,0xffffed,glowLine*.61f+.19f*high);
                rgb=mixRGB(rgb,0x497e86,smooth((std::abs(f)-.74f)/.26f)*.72f);
                light=1;
            }
            // The weft runs around the skirt, the much finer grouped
            // warp follows each pleat. Both stay locked to the cloth.
            if(material==tulipSatin || material==tulipVeil){
                float t=a.v+v*(b.v-a.v)+w*(c.v-a.v);
                float phase=a.u+v*(b.u-a.u)+w*(c.u-a.u);
                if(material==tulipSatin){
                    rgb=mixRGB(0xa5471c,0xf99230,smooth((light-.58f)/.44f));
                    rgb=mixRGB(rgb,0xffdb76,smooth((light-.99f)/.36f));
                    float group=smooth((.37f-std::abs(phase))/.19f);
                    float pin=smooth((.095f-std::abs(std::abs(phase)-.19f))/.072f);
                    float fine=smooth((side-380.f)/980);
                    light=1-(.12f*group+.19f*pin)*fine*smooth((t-.59f)/.38f);
                }else{
                    // Pearly blue at the sash, champagne over the amber
                    // petticoat, a rolled ice-blue selvedge at the hem.
                    rgb=mixRGB(0xadc7d7,0xffebdd,smooth((t-.05f)/.61f));
                    rgb=mixRGB(rgb,0xd6f2f3,smooth((t-.82f)/.18f));
                    rgb=mixRGB(rgb,0xfff9ea,smooth((light-.97f)/.25f)*.7f);
                }
            }
            unsigned shaded=tint(rgb,light);
            // Only the very same piece of cloth receives the bent-arm
            // or bent-knee texture. Never blend through an occluder.
            if(foldLayer && z==depth[at])
                shaded=0xff000000|mixRGB(rgba[at],shaded,meeting->pose);
            if(material==nymphCloth && summerPose.seat>0 && a.v>=skirtUV && a.v<skirtUV+240) {
                // The long leaves thin towards the tips. Keep the already
                // drawn leg and sandal visible through the veined fabric.
                float vSkirt=a.v+v*(b.v-a.v)+w*(c.v-a.v)-skirtUV;
                float thin=smooth((vSkirt-112)/106);
                float seat=summerPose.seat;
                shaded=tint(mixRGB(rgb,0x4bbd9b,seat*(.14f+.15f*thin)),light);
                unsigned through=unsigned(256*seat*(.04f+.48f*thin));
                auto composite=[&](unsigned channel){
                    return (((shaded>>channel&255)*(256-through)+(rgba[at]>>channel&255)*through)>>8)<<channel;
                };
                shaded=composite(24)|composite(16)|composite(8)|composite(0);
            }
            if((material==tulipVeil || material==tulipWing || (material&tulipGlass)) && tulip()){
                const unsigned under=rgba[at];
                int opacity=125;
                if(material==tulipWing){
                    float f=std::abs(a.v+v*(b.v-a.v)+w*(c.v-a.v));
                    float t=a.u+v*(b.u-a.u)+w*(c.u-a.u);
                    opacity=int(94+97*f*f+52*t);
                }else if(material==tulipVeil){
                    float glimmer=a.u+v*(b.u-a.u)+w*(c.u-a.u);
                    float fall=a.v+v*(b.v-a.v)+w*(c.v-a.v);
                    opacity=int(54+68*glimmer+31*smooth((fall-.75f)/.25f));
                }
                auto over=[&](int s){return (((shaded>>s&255)*opacity+(under>>s&255)*(256-opacity)+128)>>8)<<s;};
                shaded=over(24)|over(16)|over(8)|over(0);
            }
            rgba[at]=shaded;
            if(pixel)pixel->samples[at]=jaw?PixelArt::Jaw:pixel->current;
            depth[at]=z;
        }
    }
}

template<int sides,bool autoLight,class Fn> void Model::surface(int n,unsigned material,Fn point,int arc,bool lined) {
    static const auto ring=[](){
        std::array<V,sides> points{};
        for(int j=0;j<sides;++j)points[j]={std::sin(tau*j/sides),std::cos(tau*j/sides)};
        return points;
    }();
    // Central differences across and along the rings produce a smooth
    // normal at each vertex. Illuminate the actual posed surface so the
    // key light stays fixed when the head, fabric and limbs turn.
    Vertex grid[3][sides]{};
    for(int i=0;i<=n;++i) {
        auto& next=grid[i%3];
        if(i<n)for(int j=0;j<sides;++j)next[j]=project(point(i,ring[j].x,ring[j].y));
        if(i<1)continue;
        auto& a=grid[(i+1)%3];auto& b=grid[(i+2)%3];
        if constexpr(autoLight && sides>=12) {
            auto diff=[&](const Vertex& end,const Vertex& start) {
                return P{end.x-start.x,end.y-start.y,(end.z-start.z)*scale*ratio};
            };
            for(int j=0;j<sides;++j) {
                P tangent=diff(b[(j+1)%sides],b[(j+sides-1)%sides]);
                P along=diff(i==n?b[j]:next[j],i==1?b[j]:a[j]);
                P norm=tangent.cross(along).normal();
                float key=std::max(0.f,.69f*norm.z-.40f*norm.x-.60f*norm.y);
                float rim=std::max(0.f,.85f*norm.x-.31f*norm.y-.40f*norm.z);
                if(material!=wilisFace && material!=kittySkin)b[j].h*=.82f+.27f*key+.37f*rim*rim;
            }
        }
        if(i<2)continue;
        for(int j=0;j<sides;++j) {
            if(j>=arc && j<sides-arc)continue;
            int k=(j+1)%sides;
            triangle(a[j],a[k],b[j],material,lined || arc<sides);
            triangle(b[j],a[k],b[k],material,lined || arc<sides);
        }
    }
}

template<int sides,class Fn> void Model::lathe(std::initializer_list<Profile> rows,unsigned material,Fn point) {
    surface<sides>(int(rows.size()),material,[&](int i,float x,float z){
        auto row=rows.begin()[i];
        return point(P{row.x+row.rx*x,row.y,row.z+row.rz*z},x,z);
    });
}
void Model::capsule(P a,P b,float radius,float endRadius,unsigned material) {
    P axis=(b-a).normal();
    P right=axis.cross(std::abs(axis.z)<.95f?P{0,0,1}:P{1,0,0}).normal();
    P forward=right.cross(axis);
    auto point=[&](int i,float x,float z){
        P n=right*x+forward*z;
        P p=i<2?a:b;
        if(i==0)p=p-axis*(radius*.44f);
        if(i==3)p=p+axis*(endRadius*.44f);
        auto l=turn.yaw(n);
        return Mapped{p+n*(i==1?radius:i==2?endRadius:0),0,0,.74f+.25f*l.z-.15f*l.x-.17f*l.y};
    };
    // Keep the full cross section for exported geometry and close-ups.
    // At desktop scale these are mostly subpixel shoelaces and fingers.
    if(!recording && scale*ratio*std::max(radius,endRadius)<2.4f)surface<6>(4,material,point);
    else surface<9>(4,material,point);
}
void Model::oval(P center,P radius,unsigned material) {
    auto point=[&](float y,float r,float x,float z){
        P p{x*r,y,z*r};
        auto n=turn.yaw(p);
        return Mapped{center+P{radius.x*p.x,radius.y*p.y,radius.z*p.z},0,0,.73f+.29f*n.z-.19f*n.x-.25f*n.y};
    };
    float extent=scale*ratio*std::max({radius.x,radius.y,radius.z});
    if(pixel && extent<3.f) {
        // Tiny flower pins and studs occupy only a handful of samples.
        surface<6>(4,material,[&](int i,float x,float z){
            constexpr float ys[]{-1,-.47f,.47f,1},rs[]{0,.89f,.89f,0};
            return point(ys[i],rs[i],x,z);
        });
    } else if(!recording && extent<(pixel?6.5f:3.8f)) {
        surface<8>(5,material,[&](int i,float x,float z){
            constexpr float ys[]{-1,-.7071f,0,.7071f,1},rs[]{0,.7071f,1,.7071f,0};
            return point(ys[i],rs[i],x,z);
        });
    } else {
        surface<12>(7,material,[&](int i,float x,float z){
            constexpr float ys[]{-1,-.866f,-.5f,0,.5f,.866f,1},rs[]{0,.5f,.866f,1,.866f,.5f,0};
            return point(ys[i],rs[i],x,z);
        });
    }
}

// A fine rounded strand. At desktop scale the thinner fibers are
// subpixel details already present in the woven material.
void Model::thread(P a,P b,float radius,unsigned material) {
    if(pixel && pixel->current==PixelArt::Filigree)
        radius=std::max(radius,.62f/(scale*ratio));
    if(!recording && radius*scale*ratio<.32f)return;
    if(pixel && radius*scale*ratio<2.f) {
        // A sub-two-pixel thread needs only its visible silhouette. Keep
        // the per-endpoint depth so it still slips behind a fold on a turn.
        auto p=project({a}),q=project({b});
        float dx=q.x-p.x,dy=q.y-p.y;
        float len=std::sqrt(dx*dx+dy*dy);
        if(len<.12f)return;
        float k=radius*scale*ratio/len;
        auto edge=[&](Vertex v,float t,float s){
            v.x+=k*(t*dx-s*dy);
            v.y+=k*(t*dy+s*dx);
            v.z+=radius*.52f;
            v.h=.93f+.12f*s;
            return v;
        };
        auto l=edge(p,-.33f,-1),r=edge(p,-.33f,1);
        auto u=edge(q,.33f,-1),v=edge(q,.33f,1);
        triangle(l,r,u,material,true);
        triangle(r,v,u,material,true);
        return;
    }
    P line=(b-a).normal();
    P u=line.cross(std::abs(line.z)<.95f?P{0,0,1}:P{1,0,0}).normal();
    P v=u.cross(line);
    surface<5>(3,material,[&](int i,float x,float z) {
        P n=u*x+v*z;
        auto lit=turn.yaw(n);
        return Mapped{a+(b-a)*(.5f*i)+n*(radius*(i==1?1.f:.68f)),0,0,
                      .83f+.23f*lit.z-.16f*lit.y-.12f*lit.x};
    });
}

#include "idol.inl"
#include "idol_stage.inl"
#include "nymph.inl"
#include "classic.inl"
#include "kitty.inl"
#include "wilis.inl"
#include "chuqing_scroll.inl"
#include "chuqing_head.inl"
#include "chuqing_dress.inl"
#include "chuqing_props.inl"
// Curved and keeled vanes. Opposing faces catch different amounts of light.
void Model::plume(P a,P b,P bend,P width,unsigned color,float gleam) {
    P normal=(b-a).cross(width).normal();
    if(normal.z<0)normal=normal*(-1);
    float ridge=width.length()*.32f;
    int steps=side<=672?3:6;
    auto vane=[&](int j,float x,float z){
        float t=float(j)/steps,v=t*(1-t)*4;
        float shape=(1.22f-.63f*t)*std::sqrt(v);
        P p=a+(b-a)*t+bend*v+(width*x+normal*(ridge*z))*shape;
        float sheen=.43f+.4f*std::abs(z)+.17f*x+.22f*v+.42f*(std::abs(x)<.1f)+.12f*std::cos(14*t+4*x);
        return Mapped{p,0,0,sheen*gleam};
    };
    if(side<=672)surface<4,false>(steps+1,color,vane,4,true);
    else surface<8,false>(steps+1,color,vane,8,true);
}

void Model::curl(P a,P guide,P b,float radius,unsigned color,float taper) {
    if(pixel && pixel->current!=PixelArt::Filigree && radius*scale*ratio<.32f && taper<=1)return;
    P prev=a;
    int steps=side<=672?(radius<1?3:5):(radius<1?6:10);
    for(int i=1;i<=steps;++i){
        float t=float(i)/steps;
        P p=a+(b-a)*(t*t)+(guide-a)*(2*t*(1-t));
        if(radius<1 || (pixel && radius*scale*ratio<1.26f))
            thread(prev,p,radius*blend(1,taper,t-.5f/steps),color);
        else capsule(prev,p,radius*blend(1,taper,t-1.f/steps),radius*blend(1,taper,t),color);
        prev=p;
    }
}

// Screen-facing falloff is composited into the transparent desktop buffer.
// Points are in posed world space, so the glow stays on the moving surface.
void Model::glow(P p,float rx,float ry,float power,unsigned color){
    if(power<.012f)return;
    float unit=ratio*scale;
    float cx=(484+ratio*(p.x-95))*scale+shift.x,cy=(453+ratio*(p.y-208))*scale+shift.y;
    // Fade small outlying motes, including their centres, as they exit.
    if(rx<33 && ry<33)power*=smooth(std::min({cx,cy,side-cx,side-cy})/(unit*21));
    if(power<.012f)return;
    rx=std::max(1.1f,rx*unit);ry=std::max(1.1f,ry*unit);
    int l=std::max(0,int(cx-rx)),h=std::min(side,int(cx+rx)+1);
    for(int y=std::max(0,int(cy-ry));y<std::min(side,int(cy+ry)+1);++y){
        float dy=(y+.5f-cy)/ry;
        for(int x=l;x<h;++x){
            int pos=y*side+x;
            if(depth[pos]>p.z+9)continue;
            float dx=(x+.5f-cx)/rx,f=1-dx*dx-dy*dy;
            if(f<=0)continue;
            int a=int(255*std::min(1.f,f*f*f*power));
            if(a<3)continue;
            unsigned c=rgba[pos];
            auto channel=[&](int s){return ((((c>>s)&255)*(255-a)+((color>>s)&255)*a)/255)<<s;};
            rgba[pos]=channel(24)|channel(16)|channel(8)|channel(0);
            pixel->samples[pos]=PixelArt::Filigree;
        }
    }
}

#include "nymph_stage.inl"
#include "tulip_motion.inl"
#include "tulip_head.inl"
#include "tulip_dress.inl"
#include "tulip_neck.inl"
#include "tulip_flowers.inl"
#include "feeding_model.inl"

void Model::head(const Rig& r) {
    if(tulip()){tulipHead(r);return;}
    if(chuqing()){chuqingHead(r);return;}
    if(wilis()){wilisHead(r);return;}
    if(kitty()){kittyHead(r);return;}
    if(nymph()){nymphHead(r);return;}
    if(dress()){idolHead(r);return;}
    if(classic()){classicHead(r);return;}
    const Gait& g=r.gait;
    const P neck=local(r.chin,4-21*r.leanBack+g.weight*g.chest*1.13f);
    Rotation roll(r.tilt),pitch(-r.nod*35.f),yaw(r.look+(r.tilt-r.twist)*.65f+11*(1-r.amount));
    auto face=[&](P p){
        P q=p-P{94,111,0};
        return neck+roll.roll(pitch.pitch(yaw.yaw(q)));
    };
    part(PixelArt::Hair);
    auto tone=[&](float x,float z){return shade(turn.c*x+turn.s*z,turn.c*z-turn.s*x);};
    lathe<36>({{36,95,4,4},{48,95,29,27},{64,95,35,33},{81,95,33,31,-2},
        {96,95,27,27,-5},{102,94,21,20,-7},{105,94,10,11,-7},{105,94,0,0,-7}},0,[&](P p,float x,float z) {
        return Mapped{face(p),359+10*std::sin(12*x+7*z),182+(p.y-36)*.34f,
                      .95f+.29f*tone(x,z)};
    });
    // The button eyes, braided fringe, freckles and nose use the original
    // portrait at native resolution. Stop before the downturned mouth and
    // the clasped gloves. The smiling jaw is a separate curved surface.
    part(PixelArt::Face);
    lathe<56>({{46,93,8,12,14},{54,93,27,22,13},{64,93,27,23,13},
        {68,93,26.4f,23.5f,13},{72,93,26,24,13},{75,93,26,24,13},{78,93,26,24,13},
        {82,93,26,24,13},{85,93,26,24,13},{88,93,25.8f,24,13},{91,93,25,23.5f,13},
        {94,93,23.8f,22.5f,13},{97,93,22,21.7f,13},{100,93,19.4f,20,13},
        {103,93,16.6f,18,13},{106,93,13,16,13},{109,93,8.6f,13,13},
        {110.5f,93,5,10,13},{111,93,0,0,13}},0,[&](P p,float x,float z) {
        float u=std::clamp(396.5f+1.995f*(p.x-93),346.f,446.f);
        float v=std::min(261.f,222+1.99f*(p.y-75));
        float chin=std::max(0.f,(p.y-94)/17);
        if(chin>0) v-=chin*2;
        if(z>0 && p.y>=82 && p.y<=92)
            p.z+=std::max(0.f,4.4f-std::abs(p.x-93)*1.13f)*smooth((p.y-81)/7);
        float shadow=.12f*smooth((73-p.y)/13);
        return Mapped{face(p),u,v,1.01f+.11f*z-.04f*x-.28f*chin*chin-shadow};
    });
    // The mouth follows the cheek curve. Its corners taper into the skin.
    for(int j=0;j<2;++j) {
        surface<8>(16,j?0x813c32:0xe8947b,[&](int i,float x,float z){
            float t=(i-7.5f)/7.5f,k=1-.77f*t*t;
            float dy=(j?0.f:1.02f)-k*x*(j?.76f:.90f);
            P mouth{93+8.4f*t,99-2.67f*t*t+dy,34.7f-1.3f*t*t-.56f*dy+.62f*k*z};
            return Mapped{face(mouth),0,0,.90f+.18f*z};
        });
    }
    for(float d:{-1.f,1.f}) {
        // Convex buttons sit on the cheeks. Inset holes, crossed strands
        // and the highlight use the same head transform as the face.
        auto eye=[&](float dx,float dy,float depth) {
            float u=14.25f*d+dx;
            return face({93+u,75+dy,13+24*std::sqrt(1-u*u/676.f)+depth});
        };
        part(PixelArt::Face);
        surface<32>(7,0,[&](int i,float x,float z){
            constexpr float radius[]{.01f,3.9f,5.6f,6.2f,6.8f,7.3f,7.9f};
            constexpr float depth[]{1.85f,1.6f,1.26f,1.75f,1.88f,1.24f,-.25f};
            float u=radius[i]*x,v=radius[i]*z;
            return Mapped{eye(u,v,depth[i]),396.5f+28.5f*d+2*u,222+2*v,
                1.04f-.09f*z-.08f*x};
        });
        for(int axis=0;axis<2;++axis) {
            float u=axis?.35f:4.5f,v=axis?4.5f:-.35f;
            for(float k:{-1.f,1.f}) {
                oval(eye(k*u,k*v,1.64f),{.83f,.89f,.78f},0x1b1715);
                thread(eye(k*u,k*v,2),eye(0,0,2.4f+.39f*axis),.34f,0xb9ac8e);
            }
        }
        oval(eye(-2.9f,-3.4f,1.95f),{.95f,.95f,.58f},0xffefd1);
        oval(eye(-4.35f,-1.6f,1.69f),{.46f,.58f,.43f},0xd6f3ec);
        for(int j=0;j<3;++j) {
            float x=d*(4.7f+.80f*j),y=-5.8f+1.13f*j;
            thread(eye(x,y,1.27f),eye(x+d*(2+j*.55f),y-1.75f,1.51f),.35f,0x412723);
        }
        oval(face({94+d*30,78,7}),{5,8,4},skin);
        oval(face({94+d*31,78,9}),{3,5,3},0x9f6650);
        // Side locks taper and wind past the jaw down to the open collar.
        part(PixelArt::Hair);
        auto braid=[&](P p,float t) {
            if(g.run) {
                float sway=t*t*g.weight;
                p.z-=sway*(7+3*g.trail+d*1.4f*g.swing);
                p.x+=sway*(2.2f*g.swing+d);
            }
            return face(p);
        };
        lathe<12>({{54,0,5,6},{68,0,4,5},{83,0,3.4f,4},{99,0,3,3},{111,0,2.3f,3},
                   {123,0,1.5f,2},{128,0,0,0}},0,[&](P p,float x,float z) {
            const float t=(p.y-54)/74;
            p.x+=94+d*(28-9*t*t+1.6f*std::sin(5*t)+.8f*std::sin(14*t));
            p.z+=18+10*t;
            return Mapped{braid(p,t),349.5f+x*3.2f,219+76*t,.87f+.31f*z-.09f*x};
        });
        for(int j=0;j<9;++j){
            auto lock=[&](float t,float offset) {
                return braid({94+d*(28-9*t*t+1.6f*std::sin(5*t)+offset),54+74*t,23+5.7f*t},t);
            };
            float t=.20f+j*.076f;
            thread(lock(t,-1.7f),lock(t+.049f,1.7f),.44f,0x784434);
            thread(lock(t,1.8f),lock(t+.041f,-1.4f),.46f,0x462720);
        }
    }
    // The small curl above the parting follows the curved forehead.
    for(int j=0;j<10;++j) {
        auto curl=[&](float a){
            return face({85+2.45f*std::cos(a),60+1.9f*std::sin(a),35.8f+.27f*a});
        };
        thread(curl(.49f*j),curl(.49f*(j+1)),.73f,0x643529);
    }
    // A shallow crown, an arched brim with its own underside, and a
    // separate hatband. UVs follow individual woven strips in the straw.
    part(PixelArt::Hat);
    lathe<52>({{13,94,0,0},{13.4f,94,9,8},{14.6f,94,15,13},{16.2f,94,19.5f,18},
        {19,94,23.5f,22},{23,94,26,24},{29,94,29,25.5f},{36,94,31,27},{46,94,33,30}},
        0,[&](P p,float x,float z) {
            float dent=.71f*std::sin(9*x+2*z)+.45f*std::sin(13*z+x);
            p.y+=dent*smooth((p.y-13)/6);
            return wardrobe::cloth(face(p),wardrobe::crown,128+3.32f*(p.x-94),
                30+2.22f*(p.y-13)+.75f*p.z,.87f+.17f*z-.09f*x+.034f*dent);
        });
    part(PixelArt::Band);
    auto band=[&](P p,float x,float z){
        p.y+=1.4f*x*x-.9f*z;return Mapped{face(p),0,0,tone(x,z)};
    };
    lathe<44>({{33,94,30.6f,27.5f},{34,94,31.3f,28.4f},{39,94,32.8f,29.7f},
        {42,94,33,30}},0x673b29,band);
    lathe<36>({{33.8f,94,31.2f,28.1f},{34.6f,94,31.6f,28.5f}},0xaa7442,band);
    part(PixelArt::Hat);
    auto brim=[](P p) {
        p.y-=(p.z>0?14.f:-20.f)*std::clamp((std::abs(p.z)-23)/32,0.f,1.f);
        return p;
    };
    lathe<72>({{43,94,27,26},{44,94,33,30},{47,94,38,35},{50.2f,94,45,41},
        {54,94,51,47},{59,94,57,52},{63,94,61,55}},0,
        [&](P p,float x,float z) {
            return wardrobe::cloth(face(brim(p)),wardrobe::crown,128+2*(p.x-94),63+1.06f*p.z,
                                .83f+.11f*z-.12f*x);
        });
    lathe<48>({{65,94,61,55},{57,94,51,47},{49,94,38,35},{47,94,26,25}},0,
        [&](P p,float x,float z) {
            return Mapped{face(brim(p)),398+(p.x-94)*1.31f,143+.9f*(p.y-47),
                          .34f+.07f*z-.05f*x};
        });
    lathe<96>({{62,94,61.1f,55.1f},{65,94,61.1f,55.1f}},0,[&](P p,float x,float z){
        p=brim(p);
        p.y+=.35f*std::sin(x*83+z*21);
        return Mapped{face(p),392+49*x,154+4*std::sin(x*21),.82f+.14f*z-.12f*x};
    });
    // Individual flat straw ends feather out from the woven edge.
    static const auto ends=[](){
        std::array<V,148> directions{};
        for(int j=0;j<int(directions.size());++j){
            float angle=tau*(j+.21f*std::sin(41.f*j))/directions.size();
            directions[j]={std::sin(angle),std::cos(angle)};
        }
        return directions;
    }();
    for(int j=0;j<int(ends.size());++j) {
        auto v=ends[j];
        float f=((j*137)%61)/61.f;
        auto straw=[&](float r,float across,float drop,float brightness) {
            P p=brim({94+(61+r)*v.x+across*v.y,63+drop,(55+r)*v.y-across*v.x});
            return project({face(p),0,0,(.84f+.16f*v.y-.11f*v.x)*brightness});
        };
        auto a=straw(-4,-1,-3,.76f),b=straw(-4,1,-3,.83f);
        float loose=j%9==0?3.5f:0;
        auto c=straw(.3f+2.2f*f+loose,-.6f,1.8f*f-1,1.05f),e=straw(.25f+1.6f*f,.7f,2*f-.9f,.78f);
        unsigned strawTone=j%3==0?0xc89253:0xe8bd7c;
        triangle(a,b,c,strawTone,true);
        triangle(b,c,e,strawTone,true);
    }
}

void Model::outfit(const Rig& r,float crouch) {
    P waist=local(r.belt),chest=waist+P{0,r.breath/ratio,0};
    Rotation roll(r.twist),flap(r.skirt);
    const float rest=1-r.amount;
    const Gait& g=r.gait;
    const float motion=g.weight;
    Rotation shoulders(motion*g.turn);
    Rotation hips(motion*g.pelvisYaw);
    Rotation lean(-59.7f*r.nap.fold-tulipBend);
    auto top=[&](P p){
        float h=std::clamp((208-p.y)/84.f,0.f,1.f);
        p.x-=rest*(3*h+3*h*h);
        p.z+=rest*(6*h*h-2*h);
        if(r.nap.fold>0 || tulipBend!=0)p=pivot+lean.pitch(p-pivot);
        else p.z-=19*h*r.leanBack;
        if(motion>0) {
            P q=shoulders.yaw(p-pivot)+pivot;
            if(g.run)p=hips.yaw(p-pivot)+pivot;
            p=p+(q-p)*h;
            if(g.run) {
                // The upper back rounds over the waist. Tip the chest
                // sections with the spine so the bib keeps its volume.
                float tilt=motion*h;
                p.y+=tilt*.47f*p.z;
                p.z+=tilt*(6*(h-1)-.13f*p.z);
            }
            p.z+=motion*h*g.chest;
            p.y+=motion*h*g.duck;
        }
        return chest+roll.roll(p-pivot);
    };
    auto skirt=[&](P p){
        P q=waist+flap.roll(hips.yaw(p-pivot));
        // Tulip's translucent layers already follow both knees.
        if(crouch>0 && !tulip()){
            // Lift the front over the bent thighs. Let the side and back
            // panels hang freely and gather very long hems above the shoes.
            const float h=q.y-waist.y;
            const float front=smooth((q.z+26)/55);
            const float lap=std::clamp(h-6,0.f,111.f);
            const float load=crouch*smooth(lap/111);
            q.x+=load*(q.x-waist.x)*.12f;
            // The split qipao has its own front panel and knee lift.
            if(!chuqing()){
                q.z+=load*(5+73*front);
                q.y-=crouch*lap*(.14f+.51f*front);
                if(front>0 && h>10 && h<155)
                    for(const auto& leg:seatLegs)sitting::support(q,leg,front*smooth(crouch*4));
            }
            q.y-=crouch*std::max(0.f,h-117)*.87f;
        }
        return q;
    };
    if(tulip()){tulipDress(top,skirt,r);return;}
    if(chuqing()){chuqingDress(top,skirt,r);return;}
    if(wilis()){wilisDress(top,skirt,r);return;}
    if(kitty()){kittyDress(top,skirt,r);return;}
    if(nymph()){nymphOutfit(top,skirt,r);return;}
    if(dress()){idolOutfit(top,skirt,r);return;}
    auto lamp=[&](float x,float z){return shade(turn.c*x+turn.s*z,turn.c*z-turn.s*x);};
    if(classic())classicShirt(top,r);
    else {
        // The V opening exposes the front of the neck down to the base
        // of the collar. The back of the shirt sits higher than the front.
        P chin=local(r.chin,6-21*r.leanBack+motion*g.chest*1.13f);
        part(PixelArt::Skin);
        surface<28>(8,0,[&](int i,float x,float z) {
            constexpr float along[]{-.44f,-.05f,.12f,.34f,.58f,.8f,1,1.16f};
            constexpr float radius[]{10,9.6f,8.5f,8,8.6f,11,16,21};
            float t=along[i];
            P axis=chin+(top({95,133,4})-chin)*t;
            float s=smooth(t);
            P p=axis+P{radius[i]*x,(-6*s+2*s*z)*x*x,(8.7f+1.7f*s)*z};
            float shadow=.22f*(1-smooth((t-.01f)/.52f));
            return Mapped{p,378+6*x,253+9*t,.62f+.23f*z-.11f*x+.08f*t-shadow};
        });
        part(PixelArt::Shirt);
        lathe<32>({{111,95,12,10},{119,95,21,14},{124,95,29,15},{128,95,34,16},
            {134,95,37,17},{141,95,37,18},{150,95,34,20},{159,95,31,20},
            {172,95,29,19},{184,95,27,18},{195,95,28,19},{207,95,30,20}},0,[&](P p,float x,float z){
            if(p.y==111)p.y+=18*std::max(0.f,z);
            if(p.y==119)p.y+=12*std::max(0.f,z);
            if(p.y<145)p.y+=3*x*rest;
            float shadeFold=std::sin(p.y*.45f+x*3)*.05f*smooth((p.y-150)/30);
            return wardrobe::cloth(top(p),wardrobe::cotton,122+108*x,8+(p.y-111)*1.1f,
                                   .52f+.44f*lamp(x,z)+shadeFold);
        });
        // The original costume has a halter at the nape, not crossed braces.
        for(float d:{-1.f,1.f}) {
            P strap=top({95+d*20,119,0}),front=top({95+d*19,126,13});
            capsule(strap,front,2.6f,2.8f,green);
            capsule(front,top({95+d*18,141,22}),2.8f,3.2f,green);
            P back=top({95+d*14,120,-12});
            capsule(strap,back,2.4f,2.5f,green);
            capsule(back,top({95,122,-16}),2.5f,2.5f,green);
            capsule(top({95,121,-16}),top({95+d*4,127,-18}),2.2f,1.4f,green);
            // Turned collar leaves, a pressed fold and a small metal slider.
            auto corner=[&](float x,float y,float z,float light) {
                return project({top({95+d*x,y,z}),344+x*.45f,300+(y-111)*1.4f,light});
            };
            auto base=corner(12,112,2,.73f),neck=corner(8,117,12,.82f);
            auto tip=corner(5,132,20,1.03f),fold=corner(15,128,16,1.12f),outer=corner(18,119,7,.77f);
            triangle(base,neck,fold,0,true);
            triangle(neck,fold,tip,0,true);
            triangle(base,fold,outer,0,true);
            capsule(top({95+d*8,117,12}),top({95+d*5,132,20}),.65f,.45f,0xc9c4ad);
            for(int j:{-1,1}) {
                capsule(top({95+d*15.8f,128+j*2.f,17+j*1.1f}),
                        top({95+d*21.6f,128+j*2.f,17+j*1.1f}),.84f,.84f,0xbcb097);
                float x=95+d*(18.7f+j*2.9f);
                thread(top({x,126,15.9f}),top({x,130,18.1f}),.69f,0x917751);
            }
    }
    part(PixelArt::Apron);
    lathe<36>({{133,94,22,5,17},{138,93,23,8,17},{144,92,25,12,16},
        {151,92,26,13,16},{157,92,26,14,14},{164,92,26,14,12},{174,93,26,15,9},
        {185,94,26,17,7},{195,95,28,21,5},{200,95,30,22,3},{211,95,32,24}},0,[&](P p,float x,float z) {
        float t=(p.y-133)/78;
        float fold=std::sin(17*x+3*t)*.35f+std::sin(14*x-4*t)*.6f;
        p.z+=fold*std::sin(t*3.14159f);
        return wardrobe::cloth(top(p),wardrobe::bib,128+120*x,4+181*t,
                               .59f+.45f*z-.12f*x+.045f*fold);
    });
    // Embroidered seam and the lip of the bib.
    for(int i=-6;i<6;++i) {
        auto edge=[&](float u){return top({94+22*u,133+1.2f*u*u,17+5*std::sqrt(std::max(0.f,1-u*u))});};
        capsule(edge(i/6.f),edge((i+1)/6.f),1.1f,1.1f,0x2b4e44);
        capsule(edge((i+.15f)/6.f)+P{0,.12f,1},edge((i+.71f)/6.f)+P{0,.12f,1},.33f,.33f,0xa5aa85);
    }
    }
    part(PixelArt::Apron);
    // Open the rear panel to reveal the shirt tail, trouser seat and
    // moving legs. Both faces of the cut cloth remain visible in a turn.
    constexpr Profile apronRows[]{{205,95,32,24},{212,95,33,25},{222,96,37,28},{234,97,40,31},
        {249,98,42,34},{259,98,42.5f,35},{275,97,43,35},{287,96,44,35},{298,95,45,36},{308,94,46,38},
        {319,94,48,39},{323,94,48,39},{324,94,47,38}};
    float reach[2]{},rise[2]{};
    if(motion>0)for(int j=0;j<2;++j) {
        const auto& foot=g.foot[j];
        P knee=g.run?runLeg(r,j).knee:P{0,foot.kneeY,foot.kneeZ};
        reach[j]=std::max(0.f,knee.z-5);
        rise[j]=std::max(0.f,waist.y+23+gait::thigh-knee.y)*smooth(reach[j]/48);
    }
    // Use the very same deformed panel for the seams and for the mesh.
    auto panel=[&](Profile row,float x,float z,float* fold=nullptr) {
        P p{row.x+x*row.rx,row.y,z*row.rz};
        float t=(p.y-205)/119;
        float wave=std::sin(13*x+t*2)+.64f*std::sin(19*x+z*3+t);
        if(fold)*fold=wave;
        p.x+=x*t*wave;
        p.z+=z*t*wave*1.4f;
        p.y+=3*z+t*(.66f*wave-2*x);
        if(motion>0) {
            // Stretch the front over each thigh separately. The free
            // side falls away, and changing the lead never swaps a panel.
            auto drape=[&](const float (&v)[2]) {
                float left=v[0]*(1-.69f*smooth((x+.28f)/1.24f));
                float right=v[1]*(1-.69f*smooth((.28f-x)/1.24f));
                float gap=left-right;
                return .5f*(left+right+std::sqrt(gap*gap+9.f)-3.f);
            };
            float front=smooth((z+.66f)/1.32f);
            float thigh=motion*front*t;
            float flutter=motion*t*t*(2.6f*x*g.trail+1.4f*wave);
            p.z+=thigh*drape(reach)*(1.34f-.48f*t*t)-motion*t*t*(1-z)*(8+2*g.trail);
            p.y-=thigh*(drape(rise)*.81f+3.f)+motion*t*t*3+flutter;
            p.x+=x*flutter*.53f;
        }
        return skirt(p);
    };
    surface<64>(int(std::size(apronRows)),classic()?classicVideo:0,[&](int i,float x,float z){
        auto row=apronRows[i];
        float t=(row.y-205)/119;
        float wave;
        P p=panel(row,x,z,&wave);
        float pocketShadow=smooth((x-.05f)*4)*smooth(z*3)*smooth((.51f-t)*9);
        // Arc-length UVs give the same patch width around the side seam.
        float u=128+56*std::atan2(x,z);
        if(classic())return original(p,u,classicHeight+4+275*t,
            .68f+.34f*z-.12f*x+.12f*wave*t-.32f*pocketShadow);
        return wardrobe::cloth(p,wardrobe::apron,u,4+275*t,
                               .78f+.28f*z-.08f*x+.075f*wave*t-.25f*pocketShadow);
    },22);
    part(PixelArt::Shirt);
    lathe<32>({{204,95,31,21},{211,95,31.8f,22},{218,96,33,22}},0,[&](P p,float x,float z) {
        p.y+=2*x;
        return wardrobe::cloth(top(p),wardrobe::cotton,128+114*x,94+1.6f*(p.y-202),
                               .59f+.31f*lamp(x,z));
    });
    part(PixelArt::Jeans);
    lathe<36>({{210,95,29,20},{219,95,32,21},{230,96,34,25},{239,96,34,25},
        {249,96,30,21},{257,96,22,15},{258,96,0,0}},0,[&](P p,float x,float z) {
        p.z-=3;
        return wardrobe::cloth(waist+p-pivot,wardrobe::denim,128+113*x,4+3*(p.y-210),
                               .75f+.28f*lamp(x,z));
    });
    part(PixelArt::Belt);
    lathe<48>({{199,95,33,25},{201,95,34,26},{210,95,35,27},{212,95,35,27}},0,[&](P p,float x,float z) {
        float v=4+(p.y-199)*3;
        p.y+=6*x;
        return wardrobe::cloth(top(p),wardrobe::leather,128+122*x,v,.71f+.33f*lamp(x,z));
    });
    for(int j=0;j<12;++j) {
        float a=.14f+j*tau/12,x=std::sin(a),z=std::cos(a);
        auto stud=[&](float offset,float y) {
            return top({95+(34.7f+offset)*x,205.5f+6*x+y,(26.7f+offset)*z});
        };
        if(j==2||j==7||j==10){
            capsule(stud(.42f,-6.4f),stud(1,6.4f),2.55f,2.3f,0x744a2a);
            thread(stud(2.7f,-6.6f),stud(3.2f,6.2f),.41f,0xae8661);
        } else {
            if(classic()) {
                oval(stud(.55f,0),{2.35f,2.44f,2.32f},0xe4f2ff);
                oval(stud(2.05f,0),{1.14f,1.18f,1.13f},0x36252c);
                continue;
            }
            oval(stud(.15f,0),{1.95f,2.1f,1.95f},0xb49060);
            oval(stud(1.35f,0),{1.04f,1.12f,1.04f},0x30231c);
        }
    }
    // Recessed brass buckle, keeper and prong at the front of the belt.
    auto buckle=[&](float x,float y,float h) {
        return top({95+x,205+6*x/34+y,(27+h)*std::sqrt(1-x*x/(35*35))});
    };
    float bx=classic()?-8.f:0;
    for(float y:{-5.8f,5.8f})
        capsule(buckle(bx-16,y,1.3f),buckle(bx,y,1.3f),.78f,.85f,classic()?steel:0xcaad7e);
    for(float x:{bx-16,bx})
        capsule(buckle(x,-5.8f,1.45f),buckle(x,5.8f,1.45f),1.22f,1.13f,classic()?0xe0effa:0xd2be9e);
    capsule(buckle(bx-15.4f,0,1.6f),buckle(bx-8,0,2),.77f,.61f,classic()?steel:0x916735);
    if(classic())capsule(buckle(5,-5.7f,1.9f),buckle(5,5.7f,1.9f),2.25f,2.1f,steel);
    if(classic())for(float x:{12.f,23.f}) {
        oval(buckle(x,0,1.55f),{1.85f,2.03f,1.8f},0xe0eef9);
        oval(buckle(x,0,2.92f),{1.09f,1.25f,.9f},0x3d302c);
    }
    if(!classic()) {
        // Round trinket on the rear belt, visible as the toolbox swings up.
        part(PixelArt::Tools);
        P charm=top({109+motion*3*g.trail,230,-32-motion*(3+3*g.swing)});
        capsule(top({108,210,-23}),charm,1.6f,1.1f,0x9b815a);
        oval(charm,{13.4f,14,6.6f},0xb49b67);
        oval(charm+P{0,0,-2.4f},{11.9f,12.2f,5.6f},0x99aa9f);
        oval(charm+P{4,-5,-7},{2.1f,2.5f,.83f},0xf4f3ca);
        for(int j=0;j<2;++j){
            auto d=charm+P{j?2.f:-3.f,12,-3};
            auto end=d+P{j?4.f:-3.f,j?17.f:13.f,-1};
            thread(d,end,.85f,brass);
            oval(end,{1.9f,3,1.65f},0xd4ae61);
        }
    }
    part(PixelArt::Tools);
    // Shears, leather pouch, red bottle and stopper on the belt.
    auto pocket=[&](P p){return skirt(p+P{116,237,31});};
    capsule(top({116,213,20}),pocket({0,1,1}),6,6,0x583829);
    for(float d:{-1.f,1.f}){
        P gripStart=pocket({-3+d*5,-16,2}),end=pocket({0,6,0});
        capsule(gripStart,end,2.7f,1.7f,classic()?0xd53d3d:0x8c3522);
        capsule(gripStart+P{-1,0,1.7f},end,1.3f,.8f,classic()?0xff8474:0xdc7040);
        oval(gripStart,{2.5f,3,2.4f},classic()?0xee5d54:0xb95132);
    }
    lathe<20>({{-2,0,12,7},{2,0,12,8},{16,0,10,8},{20,0,8,6},{21,0,0,0}},0,
        [&](P p,float x,float z){
            return Mapped{pocket(p),431+16*x,514+2*p.y,.89f+.23f*z-.13f*x};
        });
    lathe<20>({{-2,0,13,8},{1,0,13,9},{3,0,12,9}},0,[&](P p,float x,float z){
        return Mapped{pocket(p),431+17*x,516+2*p.y,.79f+.24f*z-.09f*x};
    });
    for(float d:{-1.f,1.f}){
        oval(pocket({d*8,1,7.2f}),{1.08f,1.13f,.88f},brass);
        for(int j=0;j<4;++j) {
            float y=4+3.6f*j;
            thread(pocket({d*(8.1f-.091f*y),y,6.3f}),
                   pocket({d*(7.9f-.091f*y),y+2.1f,6.3f}),.43f,0xc29c67);
        }
    }
    P bottle=skirt({137,237,18});
    part(PixelArt::Bottle);
    capsule(top({126,211,11}),bottle,4,4,0x553426);
    auto glass=[&](P p,float x,float z){
        return wardrobe::cloth(bottle+p,wardrobe::flask,128+116*x,36+p.y*1.55f,
                               .72f+.29f*z-.07f*x);
    };
    lathe<30>({{-20,0,5,5},{-14,0,6,6},{-12,0,8,8},{-10,0,10,10},{-6,0,11.1f,11.1f},
        {3,0,11.4f,11.4f},{12,0,11,11},{15,0,10,10},{16,0,9,9},{16,0,0,0}},0,glass);
    lathe<28>({{-22,0,0,0},{-21,0,5,5},{-18,0,6,6},{-16,0,8,8},{-13,0,9,9},
        {-11,0,8.5f,8.5f}},classic()?0xacc5dc:0x3c3833,glass);
    lathe<28>({{-17,0,7.7f,7.7f},{-15.4f,0,8.7f,8.7f}},classic()?steel:0xad8551,glass);
    lathe<28>({{.8f,0,11.4f,11.4f},{1,0,11.9f,11.9f},{5,0,11.9f,11.9f},
        {5.6f,0,11.4f,11.4f}},0x502a20,glass);
    lathe<28>({{13.5f,0,11.1f,11.1f},{15,0,11.2f,11.2f},{16,0,10,10}},0x43291c,glass);
    oval(bottle+P{-5,-4,10},{1.1f,2.7f,.78f},0xebad86);
    oval(bottle+P{-5,8,10.3f},{1.1f,1.9f,.8f},0xe6a880);
}

// Start/stop turns can put the idle ankle and the trailing boot almost
// 180 units apart. Interpolating their knees independently collapses the
// shin. Blend the reach and the knee plane around the moving ankle.
LegPose runLeg(const Rig& r,int i) {
    const float d=i?1.f:-1.f,w=r.gait.weight;
    const auto& step=r.gait.foot[i];
    P hip{95+15*d+(r.belt.x-399)/modelScale,gait::hipY+(r.belt.y-453)/modelScale,blend(-3,step.hipZ,w)};
    P target{95+step.jointX,step.jointY,step.jointZ};
    if(w>=1)return {hip,{95+step.kneeX,step.kneeY,step.kneeZ},target};
    const P restHip{95+15*d+7/modelScale,231,-3};
    auto rest=[](V v,float z) {return P{95+(v.x-399)/modelScale,208+(v.y-453)/modelScale,z};};
    P start=rest(stance[i].ankle,-11*d)+P{0,44,0};
    P knee=rest(stance[i].knee,6-4*d);
    P thigh=knee-restHip,axis=(start-restHip).normal();
    P pole=(thigh-axis*thigh.dot(axis)).normal();
    float a=blend(thigh.length(),gait::thigh,w),b=blend((start-knee).length(),gait::calf,w);
    P offset=start+(target-start)*w-hip;
    P full=target-P{95+step.hipX,gait::hipY+r.gait.drop,step.hipZ};
    float reach=blend((start-restHip).length(),full.length(),w);
    float dy=std::sqrt(std::max(0.f,reach*reach-offset.x*offset.x-offset.z*offset.z));
    // Ease the reach correction out as the sole approaches the floor.
    // A hard height clamp changes knee speed just before the last step.
    float gap=std::max(0.f,dy-offset.y);
    float room=w*(gait::floorY-gait::ankleHeight-target.y);
    offset.y+=gap*room/(gap+room+.001f);
    float dist=offset.length();
    axis=offset.normal();
    P guide=pole*(1-w)+P{0,0,w};
    P forward=(guide-axis*guide.dot(axis)).normal();
    float along=(a*a-b*b+dist*dist)/(2*dist);
    float rise=std::sqrt(std::max(0.f,a*a-along*along));
    return {hip,hip+axis*along+forward*rise,hip+offset};
}

#include "play_pose.inl"
#include "family_pose.inl"
void Model::legs(const Rig& r,const Frame& f) {
    const auto& gait=r.gait;
    for(int i=0;i<2;++i) {
        float move=gait.weight;
        float d=i?1.f:-1.f;
        const Leg& l=r.leg[i];
        float raise=std::max(0.f,(stance[i].ankle.y-l.ankle.y)/ratio);
        P waist=local(r.belt);
        P hip=waist+P{d*15,23,-3};
        P knee=local(l.knee,std::clamp(6-d*4+raise*.31f,-10.f,11.f));
        float middle=waist.x-(knee.y-waist.y)*std::tan(r.skirt*.01745329252f);
        knee.x=std::clamp(knee.x,middle-23,middle+23);
        P ankle=local(l.ankle,-raise*.87f-d*11);
        // During the turn the knee flexes backwards instead of shortening
        // the leg in screen space.
        if(!i)ankle.z-=25*r.heelKick;
        const auto& step=gait.foot[i];
        P axis{0,1,0};
        if(move>0) {
            auto leg=runLeg(r,i);
            hip=leg.hip;knee=leg.knee;
            axis=(leg.ankle-knee).normal();
            ankle=leg.ankle-(P{0,44,0}*(1-move)+axis*(44*move));
        }
        if(tulip()) {
            tulipPlant(r,i,hip,knee,ankle);
        } else if(chuqing()) {
            drizzle::plant(r,i,rainAge,breezeAge,chaseAge,knee,ankle);
            chuqingLegs[i]={hip,knee,ankle};
        } else if(wilis()) {
            float narrow=1-r.amount;
            knee.x+=(i?3.f:9.f)*narrow;
            ankle.x+=(i?4.f:13.f)*narrow;
            if(bloomAge>=0)tide::plant(r,i,bloomAge,raise,pivot,knee,ankle);
        } else if(kitty()) {
            float together=entryAge<0?0:welcome::weight(entryAge);
            knee.x+=(i?6.f-15*together:1.f+2*together)*(1-r.amount);
            ankle.x+=(i?10.f-13*together:1.f+14*together)*(1-r.amount);
            if(together>0) {
                // Plant both heels in screen space through the head turns.
                // Only the knees follow the sideways shift of her weight.
                float t=entryAge-welcome::lead;
                float transfer=welcome::pulse(t,2.15f,2.8f)-welcome::pulse(t,3.02f,3.55f);
                float closing=1-welcome::pulse(entryAge,.21f,.92f);
                knee.x+=together*(8*transfer-3+closing*(i?7:-4));
                knee.z+=together*(4+6*welcome::pulse(t,3.2f,3.65f)+5*welcome::squeeze(t));
                ankle.x+=closing*(i?13:-15);
                if(i)ankle.y-=8*std::sin(3.14159f*closing);
                ankle.x-=together*turn.s*ankle.z;
            }
        } else if(nymph()) {
            knee.x+=(i?9.f:4.f)*(1-r.amount);
            ankle.x+=(i?13.f:7.f)*(1-r.amount);
        } else if(dress()) {
            knee.x+=(i?8.f:-3.f)*(1-r.amount);
            ankle.x+=(i?17.f:6.f)*(1-r.amount);
        }
        if(f.playPose.weight>0){
            if(f.playPose.bend>0)
                plantForPlay(f.playPose,i,turn,hip,knee,ankle,axis,move);
            else if(!f.playPose.chase)
                sideStep(f.playPose,i,r.yaw,knee,ankle);
            seatLegs[i]={hip,knee,ankle};
            if(chuqing())chuqingLegs[i]=seatLegs[i];
        }
        // Build the leg rings on the bent bones to preserve their thickness.
        if(r.seat>0){
            sitting::bend(hip,knee,ankle,r.lowering/ratio,seatReach);
            seatLegs[i]={hip,knee,ankle};
        }
        float familyPitch=0;
        if(familyPose){
            const auto from=LegPose{hip,knee,ankle};
            familyLeg(i,hip,knee,ankle,familyPitch);
            if(meeting){
                hip=from.hip+(hip-from.hip)*meeting->pose;
                knee=from.knee+(knee-from.knee)*meeting->pose;
                ankle=from.ankle+(ankle-from.ankle)*meeting->pose;
            }
            if(chuqing())chuqingLegs[i]={hip,knee,ankle};
            move=0;
        }
        if(tulip()) {
            if(live && tulipExit>0){
                const auto& p=tulipExitLegs[i];
                knee=knee+(p.knee-knee)*tulipExit;
                ankle=ankle+(p.ankle-ankle)*tulipExit;
            }
            tulipLegs[i]={hip,knee,ankle};
        }
        P shin=(ankle-knee).normal();
        P sideAxis=(P{1,0,0}-shin*shin.x).normal(),front=sideAxis.cross(shin);
        float kick=i?24*r.reach:42*r.heelKick;
        float turnout=d*5-8+18*(1-r.amount);
        if(tulip())turnout=blend(i?-4.f:2.f,turnout,r.amount);
        if(chuqing())turnout+=drizzle::footTurn(r,i,rainAge,breezeAge,chaseAge);
        if(wilis() && bloomAge>=0)turnout-=r.yaw*tide::weight(bloomAge);
        if(kitty() && entryAge>=0)
            turnout=blend(turnout,(i?-3.f:-42.f)-r.yaw,welcome::weight(entryAge));
        float toes=std::min(44.f,raise*.86f)+kick;
        if(idolAge>=0)concert::plant(idolBloom,idolAge,i,hip,knee,ankle,toes);
        if(nymph()){
            summer::leg(summerPose,r,i,hip,knee,ankle,toes,turnout);
            if(live){
                if(summerExit>0) {
                    const auto& old=lastStep[i];
                    knee=summer::lerp(knee,old.knee,summerExit);
                    ankle=summer::lerp(ankle,old.ankle,summerExit);
                    toes=blend(toes,old.pitch,summerExit);
                    turnout+=std::remainder(old.heading-turnout,360.f)*summerExit;
                }
                summerStep[i]={knee,ankle,toes,turnout};
            }
        }
        if(live && pixel && pixel->skin==Costume::Idol) {
            if(leavingConcert && transitionWeight>0) {
                knee=knee+(fromIdol[i].knee-knee)*transitionWeight;
                ankle=ankle+(fromIdol[i].ankle-ankle)*transitionWeight;
                toes=blend(toes,fromIdol[i].toes,transitionWeight);
            }
            idolLeg[i]={knee,ankle,toes};
        }
        Rotation roll(familyPose?0:l.foot),point(familyPose?familyPitch:-toes),out(familyPose?d*5:turnout);
        auto rest=[&](P p){return roll.roll(point.pitch(out.yaw(p)));};
        // The swing points the toes independently of the lower leg.
        // Continue the shin to the ankle, then pivot the sandal there.
        const float seated=nymph()?summerPose.seat:0.f;
        if(seated>0 || familyPose)axis=shin;
        Rotation toe(step.pitch);
        P cuff=(P{1,0,0}-axis*axis.x).normal(),instep=cuff.cross(axis);
        auto shaft=[&](P p){return cuff*p.x+axis*p.y+instep*p.z;};
        auto orient=[&](P p){return familyPose?shaft(p):rest(p)*(1-move)+shaft(p)*move;};
        // Blend the lower shaft into the foot around the ankle, so that
        // rolling over the toe never pitches the whole calf with the shoe.
        auto boot=[&](P p){
            if(familyPose){
                // Align the leather opening with the tibia and let the
                // instep turn into the planted sole below the ankle.
                P upper=shaft(p),shoe=rest(p);
                return ankle+upper+(shoe-upper)*smooth((p.y-5)/38);
            }
            if(dress() && move<1) {
                // Let the instep ease the shin into the heel. Both toes
                // retain the same contact height throughout the blend.
                float bend=(1-move)*(1-r.amount)*(1-smooth((p.y-24)/36));
                p.x+=bend*p.y*shin.x;
            }
            if(seated>0) {
                constexpr P hinge{0,41,0};
                P shoe=shaft(hinge)+rest(p-hinge);
                P bent=shaft(p)+(shoe-shaft(p))*smooth((p.y-30)/17);
                return ankle+summer::lerp(rest(p),bent,seated);
            }
            if(!move)return ankle+rest(p);
            float flex=smooth((p.y-20)/27);
            P v=p-P{0,44,0};
            P bent=shaft(p)+(toe.pitch(v)-shaft(v))*flex;
            return ankle+rest(p)*(1-move)+bent*move;
        };
        if(tulip()){tulipLeg(boot,i,hip,knee,ankle);continue;}
        if(dress()){dressLeg(boot,i,hip,knee,ankle);continue;}
        // Blend the last four cloth rings into the boot's local frame.
        // The cloth actually runs down inside the leather, including when
        // the raised foot rolls away from the shin during a spin.
        P upper=(knee-hip).normal();
        part(PixelArt::Jeans);
        surface<24>(28,0,[&](int j,float x,float z){
            P around=sideAxis*x+front*z;
            P seam=(around+P{x,-upper.z*z,upper.y*z}).normal();
            float lit=shade(turn.c*x+turn.s*z,turn.c*z-turn.s*x);
            if(j<8) {
                constexpr float radius[]{15,16.4f,16.5f,15.8f,14.6f,13.8f,12.4f,11.7f};
                float t=j*.125f,flex=smooth((t-.67f)/.33f);
                P axis=hip+(knee-hip)*t;
                P radial=P{x,0,z*(1.23f-.23f*t)}*(1-flex)+seam*flex;
                return wardrobe::cloth(axis+radial*radius[j],wardrobe::denim,
                                       128+108*x*d,16+66*t,.63f+.32f*lit);
            }
            // Round the knee along a quadratic section tangent to both
            // bones. A single hard join forms a spike at full heel lift.
            if(j<13) {
                float q=(j-7)/6.f;
                P axis=knee-upper*(13.6f*(1-q)*(1-q))+shin*(9.5f*q*q);
                P normal=(P{x,-upper.z*z,upper.y*z}*(1-q)+around*q).normal();
                P p=axis+normal*(11.7f-q+.63f*4*q*(1-q));
                return wardrobe::cloth(p,wardrobe::denim,128+108*x*d,74+18*q,.63f+.32f*lit);
            }
            j-=12;
            constexpr float pos[]{0,.12f,.28f,.42f,.59f,.70f,.76f,.80f,.84f,
                                  .87f,.9f,.93f,.956f,.997f,1.04f,1.15f};
            constexpr float radius[]{11.3f,10.5f,10.9f,10.7f,9.7f,9.4f,9.8f,10.4f,9.7f,
                                     10.8f,11.2f,10.7f,11.6f,10.3f,9.5f,8.8f};
            float t=pos[j],flex=4*t*(1-t);
            float tuck=smooth((t-.70f)/.28f);
            float wrinkle=std::sin(3.6f*x+z+26*t)*smooth((t-.6f)/.27f);
            P axis=knee+(ankle-knee)*t+P{1.9f*d*flex,0,(familyPose?-1.2f:-5)*flex};
            P radial=around*(1-tuck)+orient({x,0,z})*tuck;
            float span=familyPose?(ankle-knee).length():80.f;
            float width=radius[j]+.55f*wrinkle+(familyPose?1.15f*smooth(t*3)*(1-tuck):0.f);
            P p=axis*(1-tuck)+boot({0,(t-1)*span,0})*tuck+radial*width;
            p=p+shin*(wrinkle*1.1f);
            float light=.63f+.32f*lit+.10f*smooth(t*4)-.25f*smooth((t-.91f)/.1f);
            if(familyPose)light*=1.20f+.15f*std::sin(t*51+2*x)*smooth((t-.68f)/.28f);
            return wardrobe::cloth(p,wardrobe::denim,128+108*x*d,82+83*std::min(1.07f,t),light);
        });
        if(familyPose && classic()){
            // The two rows of topstitching follow the calf up from the
            // leather. Leave space for the little fold of tucked denim.
            auto stitch=[&](float t,float offset){
                float flex=4*t*(1-t);
                float r=11.9f-1.2f*smooth((t-.42f)/.34f);
                return knee+(ankle-knee)*t+P{1.9f*d*flex,0,-1.2f*flex}
                    -sideAxis*r+front*offset;
            };
            for(int k=0;k<12;++k){
                float t=k*.077f;
                thread(stitch(t,0),stitch(t+.077f,0),1.35f,0x242e47);
                for(float offset:{-1.4f,1.4f})
                    thread(stitch(t,offset),stitch(t+.044f,offset),.57f,0x998d78);
            }
        }
        part(PixelArt::Boot);
        auto lit=[&](P p,float x,float z) {
            float u=451+x*(p.y>43?19:14);
            float v=std::clamp(823+p.y*1.81f,823.f,939.f);
            float glint=smooth((p.y-48)/9.f)*smooth((.57f-std::abs(x+.26f))/.57f);
            return Mapped{boot(p),u,v,(.72f+.39f*z-.13f*x+.25f*glint)*(familyPose?1.22f:1.f)};
        };
        // Inner wall, rolled rim, outer shaft and ankle form one continuous
        // section. No exposed horizontal cut at the top of the boot.
        lathe<32>({{11,0,9,9},{5,0,10,10},{1,0,10.6f,10.6f},{-.4f,0,11.3f,11.4f},
            {-1.2f,0,12.2f,12.2f},{-1,0,13,13},{-.3f,0,13.4f,13.4f},
            {1.1f,0,13.6f,13.6f},{3,0,13.4f,13.4f},{4.2f,0,12.8f,12.8f},
            {5,0,12.5f,12.5f},{12,0,11.6f,11.6f},{21,0,10.3f,10.6f},
            {27,0,10,10},{31,0,9.8f,9.8f},{35,0,10.5f,10.5f},{37,0,10,10},
            {42,0,10.5f,10.5f},{47,0,11.2f,13,1},{51,0,12,17,5},
            {54,0,12.5f,20,8},{57,0,13,23,11},{60,0,13,24,12},{64,0,13,25,13}},0,
            [&](P p,float x,float z) {
                float lip=1-smooth((p.y-4)/16);
                float inner=p.y<12&&p.x*p.x+p.z*p.z<120?.4f:1.f;
                p.y+=lip*(1.75f*x*d+1.35f*z+.42f*x*z);
                auto vertex=lit(p,x,z);
                vertex.light*=inner*(p.y<4?.77f:1.f);
                return vertex;
            });
        lathe<28>({{62,0,13,25,13},{64,0,13.3f,25,13},{66,0,12.6f,24,13},
            {67.6f,0,10,21,13},{68,0,0,0,13}},0x201b1a,lit);
        if(familyPose && classic()){
            for(int j=0;j<24;++j){
                auto edge=[&](int k,float y,float x,float z,float ahead){
                    float a=tau*k/24.f;
                    return boot({x*std::sin(a),y,ahead+z*std::cos(a)});
                };
                thread(edge(j,1,13.6f,13.6f,0),edge(j+1,1,13.6f,13.6f,0),.87f,0x997051);
                thread(edge(j,61,13.4f,24.7f,12),edge(j+1,61,13.4f,24.7f,12),.75f,0x956e51);
            }
            P loop=boot({0,-4,-15});
            thread(boot({0,9,-11}),loop,1.35f,0x76513e);
            thread(loop,boot({0,1,-12}),1.25f,0xb59770);
            thread(boot({-10,36,3}),boot({-13,54,-2}),.74f,0x996a49);
            thread(boot({-13,54,-2}),boot({-13,60,-2}),.74f,0x996a49);
        }
        // Laces arch across the front of the shaft between recessed eyelets.
        for(int j=0;j<4;++j) {
            float y=8+j*7.1f,w=5.3f-j*.58f,z=12.5f-j*.75f;
            for(int k:{-1,1}){
                P a=boot({k*w,y,z-1.4f}),b=boot({-k*(w-.5f),y+7.1f,z-1.7f});
                P lace=boot({0,y+3.6f,z+.3f*k});
                oval(a,{.98f,.93f,.9f},classic()?0xffdaa2:0x795234);
                if(classic()) {
                    thread(a,lace,.72f,0xd9b784);
                    thread(lace,b,.72f,0xc8a278);
                } else {
                    capsule(a,lace,.49f,.54f,0x775139);
                    capsule(lace,b,.54f,.47f,0x674432);
                }
            }
        }
    }
}

void Model::caseModel(const Handle& frame,float k) {
    if(k<.03f)return;
    auto at=[&](P q) {return frame(q*k);};
    part(dress()?PixelArt::Stage:PixelArt::Box);
    if(nymph()){garland(at,k);return;}
    const unsigned handle=dress()?0x413258:leather;
    float post=classic()?1.06f:1.6f,bar=classic()?1.48f:2.1f;
    for(float d:{-1.f,1.f})capsule(at({d*8,0,0}),at({d*9,15,0}),post*k,(post+.1f)*k,handle);
    capsule(at({-9,0,0}),at({9,0,0}),bar*k,bar*k,handle);
    auto box=[&](float y,float height,float half,unsigned material){
        surface<32>(6,material,[&](int i,float x,float z) {
            float b=(i==0||i==5)?0.f:(i==1||i==4)?.91f:1.f;
            auto bevel=[](float u){return std::copysign(std::sqrt(std::sqrt(std::abs(u))),u);};
            float dy=i<2?0:i==2?1.4f:i==3?height-1.4f:height;
            float light=shade(x,z)+(i<2?.22f:i==2?.12f:i>3?-.2f:0);
            return Mapped{at({b*half*bevel(x),y+dy,b*15*bevel(z)}),0,0,light};
        });
    };
    if(dress()) {
        box(14,43,23,0xbc3b85);box(14,6,24,0xff81b6);box(54,3,23,0x812969);
        for(float d:{-1.f,1.f}) {
            capsule(at({d*13,13,15}),at({d*13,22,16}),2.6f*k,2.2f*k,0x68edff);
            capsule(at({d*21,28,15}),at({d*21,47,15}),1.2f*k,1.1f*k,0xffba8b);
            flower(at({d*20,49,16}),5*k,0xffca69,0xffffff);
            flower(at({d*24,26,2}),6*k,0x65dafa,0xffb56c);
        }
        flower(at({7,42,16}),7*k,0x78eafb,0xffcf74);
        thread(at({-21,50,16}),at({7,45,16}),1.6f*k,0xffcd86);
        return;
    }
    if(classic()) {
        box(18,29,28,0x164641);box(13,10,29,0x265754);box(22,2,29,0x0c262b);
        for(float d:{-1.f,1.f}) {
            thread(at({-27,14,d*14}),at({27,14,d*14}),.7f*k,0x76a59a);
            capsule(at({0,20,d*15}),at({0,28,d*15}),2.5f*k,2.2f*k,0x1d282d);
            thread(at({-2,23,d*17}),at({2,23,d*17}),.91f*k,steel);
            // The white wrench spans the long face of the case at 29 s.
            thread(at({-10,35,d*15}),at({10,35,d*15}),1.65f*k,0xcce0d4);
            for(float sideSign:{-1.f,1.f})for(float h:{-1.f,1.f}) {
                thread(at({sideSign*9,35,d*15}),at({sideSign*11,35+4*h,d*15}),1.45f*k,0xcce0d4);
                thread(at({sideSign*11,35+4*h,d*15}),at({sideSign*15,35+4*h,d*15}),1.38f*k,0xcce0d4);
            }
        }
        return;
    }
    box(18,29,24,0x184942);box(13,10,26,0x236057);box(22,3,26,0x102f2c);
    for(int i:{-1,1}) {
        float x=i*14.f;
        capsule(at({x,19,15}),at({x,27,15}),2*k,1.8f*k,0x58432c);
        oval(at({x,23,16.2f}),{1.45f*k,1.3f*k,.8f*k},brass);
        for(float panelX:{-24.5f,24.5f}) {
            P a=at({panelX,i*5.f+35,-6}),b=at({panelX,35-i*5.f,6});
            capsule(a,b,1.5f*k,1.4f*k,0xc2ceae);
            oval(a,{1.6f*k,2.2f*k,1.8f*k},0xb1c3aa);
        }
    }
}

ArmPose Model::armPose(const Rig& r,int i) {
    const Gait& g=r.gait;
    const auto& arm=r.arm[i];
    float d=i?1.f:-1.f;
    float reach=(arm.wrist-arm.elbow).length();
    float bend=std::sqrt(std::max(0.f,62*62-reach*reach/(ratio*ratio)));
    float forward=g.run?0:r.amount*(i?1.f:1.3f);
    float z=g.run?d*15:d*(8+7*(1-r.amount));
    P shoulder=local(arm.shoulder,d*11),elbow=local(arm.elbow,z+forward*16);
    P wrist=local(arm.wrist,z+forward*(18+.70f*bend));
    P fingers=local(arm.fingers,z+forward*(22+.85f*bend));
    float handlePitch=(57+49*r.liftCase)*r.reach;
    float handleYaw=-10;
    float running=g.run?g.weight:0;
    if(g.weight>0) {
        const float drive=d*g.swing,follow=d*g.trail;
        const float wide=13.f*(1-follow*follow);
        Swing track=g.run?runSwing(i,g.foot[0].phase):
            Swing{-6+24*drive,15+25*follow,6+15*follow,9+wide*.5f,
                  9+wide*1.18f-(i?11.f:8.f),12*follow,-10};
        if(g.freeHands){
            // No toolbox in a chase. Mirror the free arm half a cycle
            // later and carry the elbows a little closer to the waist.
            if(!i)track=runSwing(1,g.foot[0].phase+.5f);
            track.upper=.83f*track.upper+2;
            track.fore=.88f*track.fore+6;
            track.palm=.88f*track.palm+6;
        }
        // Swing the bones in their own planes. Projecting out the
        // lateral excursion keeps arm lengths fixed. Blend directions,
        // not joint positions, through the start and stop turns.
        auto segment=[&](P rest,float degrees,float len,float out) {
            float lenNow=blend(rest.length(),len,g.weight);
            float dx=blend(rest.x,out*d,g.weight);
            float span=std::sqrt(std::max(0.f,lenNow*lenNow-dx*dx));
            float a=blend(std::atan2(rest.z,rest.y),degrees*radians,g.weight);
            return P{dx,span*std::cos(a),span*std::sin(a)};
        };
        P upper=segment(elbow-shoulder,track.upper,62,track.elbowOut);
        P lower=segment(wrist-elbow,track.fore,54,track.wristOut-track.elbowOut);
        P palm=segment(fingers-wrist,track.palm,29,-3-running*(i?4.f:2.f));
        P root=Rotation(g.turn).yaw({d*31,-72+d*3+g.duck,0});
        root.z+=g.chest;
        root=local(r.belt)+P{0,r.breath/ratio,0}+Rotation(g.bank).roll(root);
        shoulder=shoulder+(root-shoulder)*g.weight;
        elbow=shoulder+upper;
        wrist=elbow+lower;
        fingers=wrist+palm;
        handlePitch=g.weight*track.boxPitch;
        handleYaw=blend(handleYaw,track.boxYaw,g.weight);
    }
    return {shoulder,elbow,wrist,fingers,handlePitch,handleYaw};
}

// Keep the hand in the handle's coordinate system. X runs between the
// posts or along the wreath, Y points down, Z goes over the knuckles.
void Model::drawGrip(const Handle& handle,P wrist,P tip,float weight,bool stick,const Rig& r,const Frame& f) {
    const P center=handle.center,delta=tip-wrist;
    P axis=handle.rotate({1,0,0}),down=handle.rotate({0,1,0});
    if(stick) {
        V rod=rodDirection(f.scene,float(f.pose.age));
        axis=Rotation(-r.yaw).yaw({rod.x,rod.y,-54}).normal();
        down=(delta-axis*delta.dot(axis)).normal();
    }
    const P outside=axis.cross(down);
    auto at=[&](float x,float y,float z) {return center+axis*x+down*y+outside*z;};
    auto relax=[&](P open,P closed) {return open+(closed-open)*weight;};
    P rest=wrist+delta*.54f;
    P base=relax(rest,at(0,-3.7f,4.5f));
    P dir=(base-wrist).normal();
    P loose=dir.cross(std::abs(dir.z)<.95f?P{0,0,1}:P{1,0,0}).normal();
    P sideAxis=relax(loose,axis);
    P wide=(sideAxis-dir*sideAxis.dot(dir)).normal();
    P normal=wide.cross(dir);
    const bool bare=nymph() || kitty() || wilis() || chuqing() || tulip();
    const unsigned handColor=bare?0xffdcc7:0xe6e7ee;
    part(bare?PixelArt::Face:PixelArt::Glove);
    // A folded cuff narrows at the wrist. The palm then widens into
    // the four knuckles and thins on the side touching the handle.
    surface<16>(9,handColor,[&](int j,float x,float z) {
        constexpr float t[]{-.13f,-.1f,.12f,.15f,.22f,.64f,.91f,1,1.09f};
        constexpr float width[]{4.7f,6.9f,6.7f,5.5f,5.2f,6.9f,7,6.3f,2.8f};
        constexpr float thick[]{4.8f,6.9f,6.7f,5.4f,4.6f,3.8f,3.2f,2.7f,1.2f};
        float cuff=bare && j<4?5.1f:width[j];
        float palm=bare && j<4?5.f:thick[j];
        P p=wrist+(base-wrist)*t[j]+wide*(cuff*x)+normal*(palm*z);
        P n=turn.yaw(wide*x+normal*z);
        float shade=.94f+.13f*n.z-.12f*n.x-.12f*n.y;
        return Mapped{p,0,0,!bare && j==3?.75f*shade:shade};
    });
    if(stick)part(PixelArt::Grip);
    auto finger=[&](P a,P b,P c,P end,float radius,unsigned colour) {
        capsule(a,b,radius,radius*.98f,colour);
        oval(b,{radius,radius,radius},colour);
        capsule(b,c,radius*.98f,radius*.92f,colour);
        oval(c,{radius*.93f,radius*.93f,radius*.93f},colour);
        capsule(c,end,radius*.92f,radius*.83f,colour);
        oval(end,{radius*.83f,radius*.83f,radius*.83f},colour);
    };
    float squeeze=stick?1.f:std::max(r.reach,r.gait.weight*(r.gait.run?1.f:.78f));
    if(bare)squeeze=.75f+.25f*squeeze;
    for(int j=0;j<4;++j) {
        float x=(j-1.5f)*3.19f,edge=std::abs(j-1.5f);
        P open=rest+loose*x;
        P end=tip+loose*(x*1.28f)-delta*(.07f*edge);
        // The fingertips curl back towards the palm as the load swings.
        // Keep their middle segments below the bar throughout the lift.
        float radius=stick?3.43f:bare?4.1f:3.85f;
        float arc=bare && !stick?x*x/62.f:0.f;
        P a=relax(open,at(x,arc-4.1f+.42f*edge,radius));
        P b=relax(open+(end-open)*.42f,at(x,arc+blend(.7f+.52f*j,2.f,squeeze),radius));
        P c=relax(open+(end-open)*.75f,at(x,arc+radius+.65f*j*(1-squeeze),-1.2f));
        constexpr float lengths[]{6.5f,7.2f,6.8f,4.6f};
        float tipY=blend(.55f+2.24f*j,.8f+.53f*edge,squeeze);
        float tipZ=blend(-lengths[j],-radius,squeeze);
        P e=relax(end,at(x*.98f,tipY,tipZ));
        finger(a,b,c,e,j==3?1.56f:1.76f,j%2?(bare?0xf8c7b6:0xd3d5e1):handColor);
    }
    P start=wrist+(base-wrist)*.29f;
    P open=rest+loose*10+P{0,0,4};
    // Opposing thumb hangs along the inner edge, clear of the posts.
    P root=relax(start+(open-start)*.4f,at(3,-16+4*squeeze,-2.7f));
    P distal=relax(start+(open-start)*.8f,at(4,-11+4*squeeze,-5.8f));
    P thumb=relax(open,at(3.3f,-5.2f+3*squeeze,-6.2f+2.8f*squeeze));
    finger(start,root,distal,thumb,2.18f,handColor);
}

#include "rest_model.inl"
#include "touch_arm.inl"
void Model::arms(const Rig& r,const Frame& f) {
    const auto& action=f.playPose;
    P hands[2]{};
    const Gait& g=r.gait;
    const float running=g.run?g.weight:0;
    // Two-handed purses transfer to the loaded hand before the other
    // elbow rises. Keep this transfer through an interrupted animation.
    const auto& h=f.reaction;
    float release=std::max({h[touch::Raise],h[touch::Reach],h[touch::Bib],h[touch::Outward],h[touch::Clasp]});
    const float carryOver=f.feedingNow()?f.serving.previousWeight(float(f.pose.age)):transitionWeight;
    freePalm=blend(smooth(release*8),previousFreePalm,carryOver);
    const bool fittedGrip=classic() || nymph() || kitty() || wilis() || chuqing() || tulip();
    const bool studyHands=f.scene==Scene::Read;
    const bool holding=studyHands || (fittedGrip && f.scene==Scene::Gift);
    const bool feedingPose=pixel && f.feedingNow();
    const auto meal=feedingPose?f.meal():feeding::Motion{};
    const P center=feedingPose?mealPose(r,f,meal):P{};
    for(int i=0;i<2;++i) {
        float d=i?1.f:-1.f;
        auto [shoulder,elbow,wrist,fingers,handlePitch,handleYaw]=armPose(r,i);
        if(classic()) {
            // At 13.15 s the elbows sit outside the bib and the case
            // hangs clear of the apron. Return to the shared arm tracks
            // when the motion takes over.
            float rest=1-r.amount;
            shoulder=shoulder+P{i?1.f:-6.f,0,i?-1.f:6.f}*rest;
            elbow=elbow+P{i?5.f:-10.f,-1,i?2.f:8.f}*rest;
            wrist=wrist+P{i?10.f:-8.f,-5,i?5.f:7.f}*rest;
            fingers=fingers+P{i?15.f:-7.f,-6,6}*rest;
            handleYaw-=66*rest;
        } else if(tulip()) {
            tulipArm(r,i,shoulder,elbow,wrist,fingers);
            handleYaw*=.26f;
            handlePitch*=.24f;
        } else if(chuqing()) {
            drizzle::arms(r,i,rainAge,breezeAge,chaseAge,stageTime,shoulder,elbow,wrist,fingers);
            handleYaw*=.52f;
            handlePitch*=.37f;
        } else if(wilis()) {
            tide::arms(r,i,bloomAge,stageTime,local(r.belt),shoulder,elbow,wrist,fingers);
            handlePitch*=.49f;
            handleYaw*=.28f;
        } else if(kitty()) {
            kittyArms(r,i,shoulder,elbow,wrist,fingers);
            handleYaw=blend(8.f,.32f*handleYaw,g.weight);
            handlePitch*=.34f;
        } else if(nymph()) {
            float rest=1-r.amount,breeze=std::sin(2.2f*stageTime);
            // The showcase holds the wreath level with the waist, with
            // the free hand open. Blend back to the shared action rig.
            P goal=shoulder+(i?P{23,48,-4}:P{-14,49,21});
            P hand=goal+(i?P{28+breeze,41,12}:P{-38+breeze,8,32});
            P tips=hand+(i?P{19,22,6}:P{-4,21,6});
            elbow=elbow+(goal-elbow)*rest;
            wrist=wrist+(hand-wrist)*rest;
            fingers=fingers+(tips-fingers)*rest;
            // At hip height the second tier of the dress reaches 72
            // units from the waist. Swing around it, easing back into
            // the original stride as the hand rises or moves forward.
            if(g.weight>0) {
                P waist=local(r.belt);
                P gripPoint=wrist+(fingers-wrist)*.745f-waist;
                float low=smooth((gripPoint.y+19)/45);
                float flank=smooth((101-std::abs(gripPoint.z))/57);
                float clear=g.weight*low*flank;
                auto steer=[&](P bone,float lateral) {
                    float length=bone.length();
                    float dx=blend(bone.x,std::clamp(lateral,-.72f*length,.72f*length),clear);
                    float k=std::sqrt(std::max(0.f,length*length-dx*dx)/
                                      std::max(.0001f,bone.y*bone.y+bone.z*bone.z));
                    return P{dx,bone.y*k,bone.z*k};
                };
                P upper=steer(elbow-shoulder,waist.x+d*(i?47.f:51.f)-shoulder.x);
                P lower=steer(wrist-elbow,d*(i?22.f:27.f));
                P palm=steer(fingers-wrist,d*(i?9.f:12.f));
                elbow=shoulder+upper;
                wrist=elbow+lower;
                fingers=wrist+palm;
                // The hoop travels tangent to the skirt instead of
                // swinging its lower half into the fabric.
                handleYaw=blend(handleYaw,-78.f,clear);
                handlePitch=blend(handlePitch,14+.12f*handlePitch,clear);
            }
            summer::arm(summerPose,r,i,local(r.belt),shoulder,elbow,wrist,fingers);
            if(summerPose.weight>0){
                float show=summerPose.weight;
                handleYaw=blend(handleYaw,3.f,show*summer::window(summerPose.t,6.2f,6.91f,7.64f,8.19f));
                handlePitch+=show*(6+6*std::sin(4*summerPose.t));
            }
        } else if(dress()) {
            float w=1-r.amount;
            float ease=std::sin(stageTime*2.2f);
            P goal=shoulder+(i?P{19,48,3}:P{-23,42,12});
            P hand=goal+(i?P{29,40-ease,12}:P{-36,-41+ease,20});
            P tips=hand+(i?P{34,17,3}:P{-28,-11,6});
            elbow=elbow+(goal-elbow)*w;
            wrist=wrist+(hand-wrist)*w;
            fingers=fingers+(tips-fingers)*w;
            handleYaw+=w*1.5f;
            if(idolAge>=0)concert::arm(idolBloom,idolAge,i,shoulder,elbow,wrist,fingers);
        }
        if(studyHands){
            const auto& desk=r.desk;
            P base=local(r.belt);
            deskOrigin=screen(base);
            Rotation unturn(-r.yaw);
            auto at=[&](V v,float z){return base+unturn.yaw({v.x/ratio,v.y/ratio,z});};
            V target=desk.hand[i];
            const bool pen=!i && (desk.mode==study::Notes || desk.mode==study::Tablet || desk.mode==study::Drawing);
            const bool typing=desk.mode==study::Computer;
            V anchor{d*114,typing?-26.f:2.f};
            V direction=anchor-target;
            V approach=direction*(1/std::max(1.f,direction.length()));
            if(pen)approach={-.98f,-.20f};
            if(!i && desk.mode==study::Tablet)
                approach=mix(approach,V{-.54f,.84f},desk.zoom);
            if(typing)approach=i?mix({.87f,-.50f},{.18f,.98f},desk.grasp):V{-.87f,-.50f};
            if(desk.mode==study::Daydream && i)approach={.24f,.97f};
            P point=at(target,81);
            P cuff=at(target+approach*30,73);
            float w=smooth(r.amount);
            float reach=std::max(0.f,-target.x*d);
            P bend=at({d*(100-reach*.44f)+target.x*.19f,14+target.y*.43f},24+reach*.41f);
            if(typing){
                // Keep the elbows outside the shell. The forearms are
                // hidden by the raised lid, only the fingers curl over it.
                bend=at({d*(115+target.x*d*.16f),15+target.y*.42f},38);
                cuff=at(target+V{d*34,-10},67);
            }
            if(!i && desk.mode==study::Tablet){
                P supported=at({-128+target.x*.04f,53+target.y*.18f},34);
                bend=bend+(supported-bend)*desk.zoom;
            }
            if(desk.mode==study::Drawing){
                bend=at(desk.paintingElbow(i),i?29.f:41.f);
                cuff=at(desk.paintingWrist(i),73);
            }
            elbow=elbow+(bend-elbow)*w;
            wrist=wrist+(cuff-wrist)*w;
            fingers=fingers+(cuff+(point-cuff)*(1/.745f)-fingers)*w;
        }else if(holding) {
            // Both hands meet at the flower stems.
            Rotation unturn(-r.yaw);
            auto goal=[&](float x,float y,float z) {
                return local(r.belt)+unturn.yaw({d*x,y+r.breath/ratio,z});
            };
            P gripPoint=goal(10.5f,-4.f,66);
            P cuff=goal(31.f,4.f,54);
            P tips=cuff+(gripPoint-cuff)*(1/.745f);
            float t=smooth(r.amount);
            elbow=elbow+(goal(51.f,-9,10)-elbow)*t;
            wrist=wrist+(cuff-wrist)*t;
            fingers=fingers+(tips-fingers)*t;
        }
        if(feedingPose && meal.reach>0)reachFood(r,meal,center,d,shoulder,elbow,wrist,fingers);
        if(f.scene==Scene::Lookout && !i) {
            float t=float(f.pose.age);
            float back=smooth((t-1.54f)/.79f)*(1-smooth((t-3.99f)/.65f));
            elbow.z-=back*42;wrist.z-=back*87;fingers.z-=back*106;
            handlePitch-=26*back;
        }
        if(f.scene==Scene::Toolbox) {
            // Sweep from the resting arm into the depth axis. Interpolate
            // directions independently to preserve the forearm and wrist.
            shoulder.z-=17*r.leanBack;
            auto sweep=[&](P segment,P goal) {
                P direction=segment*(1-r.reach)+goal*r.reach;
                float a=std::sqrt(segment.x*segment.x+segment.y*segment.y+segment.z*segment.z);
                float b=std::sqrt(goal.x*goal.x+goal.y*goal.y+goal.z*goal.z);
                return direction.normal()*blend(a,b,r.reach);
            };
            float lift=r.liftCase;
            P palm=sweep(fingers-wrist,i?P{4,10,-27}:P{-3,2-14*lift,26});
            P fore=sweep(wrist-elbow,i?P{5,8,-55}:P{-4,5-27*lift,54});
            P upper=sweep(elbow-shoulder,i?P{13,23,-58}:P{-12,10-28*lift,62});
            elbow=shoulder+upper;
            wrist=elbow+fore;
            fingers=wrist+palm;
        }
        if(r.nap.reach>0 || r.nap.lap>0)
            restArm(r,i,local(r.belt),shoulder,elbow,wrist,fingers);
        if(f.scene==Scene::Idle && (tulip() || chuqing()) && i && h[touch::Bag]>0 && release==0)
            reactArm(h,0,r.yaw,shoulder,elbow,wrist,fingers);
        else if(f.scene==Scene::Idle)reactArm(h,i,r.yaw,shoulder,elbow,wrist,fingers);
        const float spreadPalm=familyPose?.66f:blend(i?h[touch::Spread]:0,1-action.close[i],action.weight);
        const float clasp=blend(i?h[touch::Curl]:0,action.close[i],action.weight);
        if(!feedingPose && transitionWeight<=0)previousArm[i]={shoulder,elbow,wrist,fingers,handlePitch,handleYaw};
        const float w=feedingPose?f.serving.previousWeight(float(f.pose.age)):transitionWeight;
        if(w>0) {
            const auto& a=previousArm[i];
            auto joint=[&](P now,P start){return now+(start-now)*w;};
            shoulder=joint(shoulder,a.shoulder);elbow=joint(elbow,a.elbow);
            wrist=joint(wrist,a.wrist);fingers=joint(fingers,a.fingers);
            handleYaw=blend(handleYaw,a.handleYaw,w);handlePitch=blend(handlePitch,a.handlePitch,w);
        }
        if(action.weight>0 && !meeting)playArm(action,r,i,shoulder,elbow,wrist,fingers);
        if(familyPose){
            ArmPose from{shoulder,elbow,wrist,fingers,0,0};
            familyArm(i,shoulder,elbow,wrist,fingers);
            if(meeting){
                shoulder=from.shoulder+(shoulder-from.shoulder)*meeting->pose;
                elbow=from.elbow+(elbow-from.elbow)*meeting->pose;
                wrist=from.wrist+(wrist-from.wrist)*meeting->pose;
                fingers=from.fingers+(fingers-from.fingers)*meeting->pose;
            }
        }
        if(live)displayedArm[i]={shoulder,elbow,wrist,fingers,handlePitch,handleYaw};
        // Rings perpendicular to each bone keep the cloth folds, rolled
        // cuffs, seam and glove attached through every elbow rotation.
        auto lateral=[&](P axis) {
            if((familyPose || f.scene==Scene::Toolbox || g.weight>0 || feedingPose || studyHands || f.scene==Scene::Sleep ||
                summerPose.weight>0) && axis.y>-.98f) {
                // Transport the resting sleeve frame through the forward
                // reach. A fixed reference axis would flip near a pole.
                float k=axis.x/(1+axis.y);
                return P{1-axis.x*k,-axis.x,-axis.z*k};
            }
            return axis.cross(std::abs(axis.z)<.95f?P{0,0,1}:P{1,0,0}).normal();
        };
        auto along=[&](P start,P end,auto paint) {
            P axis=(end-start).normal();
            P across=lateral(axis);
            P forward=across.cross(axis);
            auto ring=[&](float t,float radius,float x,float nz) {
                return start+(end-start)*t+(across*x+forward*nz)*radius;
            };
            auto lighting=[&](float x,float nz) {
                P n=turn.yaw(across*x+forward*nz);
                return .80f+.23f*n.z-.11f*n.x-.15f*n.y;
            };
            paint(ring,lighting);
        };
        const auto task=r.desk.mode;
        // A flat writing surface is below both wrists. A raised cover,
        // screen or card occludes the hand working on the far side.
        inFront=studyHands && (task==study::Notes || (!i && task==study::Drawing) ||
            task==study::Cards || task==study::Cookie);
        if(tulip())tulipSleeve(i,shoulder,elbow,wrist);
        else if(chuqing())chuqingSleeve(i,shoulder,elbow,wrist);
        else if(wilis())wilisSleeve(i,shoulder,elbow,wrist);
        else if(kitty())kittySleeve(shoulder,elbow,wrist);
        else if(dress())dressSleeve(shoulder,elbow,wrist);
        else {
        part(PixelArt::Shirt);
        along(shoulder,elbow,[&](auto ring,auto lighting){
            surface<20>(17,classic()?0xdce7f4:0,[&](int j,float x,float nz) {
                constexpr float t[]{-.22f,-.19f,-.15f,-.08f,0,.11f,.25f,.42f,.51f,.61f,.69f,.75f,.80f,.83f,.86f,.986f,1};
                constexpr float radius[]{0,6,9,12,13,13,12,10,11.2f,10,11.7f,10.7f,11.4f,10.4f,13,12,7};
                float light=lighting(x,nz);
                if(j==9||j==11||j==13)light*=.77f;
                if(j==14||j==15)light*=1.07f;
                float pleat=std::sin(x*4+nz*3)*.65f;
                P p=ring(t[j]+(j>5?.038f*x:0),radius[j]+pleat,x,nz);
                p.x-=d*5*smooth((.11f-t[j])/.3f);
                p.z-=std::sin(t[j]*3.14159f)*2.3f;
                return wardrobe::cloth(p,wardrobe::cotton,128+107*x,26+t[j]*93,light);
            });
            if(classic()) {
                oval(ring(.92f,12,-.12f,1),{1.65f,1.65f,1.3f},steel);
                for(int j=0;j<3;++j) {
                    float t=.016f+j*.061f;
                    P a=ring(t,13,d*.33f,.95f),b=ring(t+.043f,13,d*.05f,1.01f);
                    thread(a,b,1.32f,0x91a2b8);
                    thread(a+P{0,-.5f,.75f},b+P{0,-.5f,.75f},.9f,0xffffff);
                }
            }
        });
        part(PixelArt::Skin);
        oval(elbow,{6.7f,6,6.7f},classic()?0xe7b5b6:skin);
        along(elbow,wrist,[&](auto ring,auto lighting){
            surface<16>(9,classic()?0xf3cbca:0,[&](int j,float x,float nz){
                float t=j*.125f,bulge=std::sin(3.14159f*std::sqrt(t));
                P p=ring(t,6.3f-1.6f*t+bulge,x,nz);
                p.x+=1.5f*d*bulge;p.z+=1.6f*bulge;
                // Follow the exposed strip of skin all the way to the cuff.
                // Its sides border the green bib and the folded shirt.
                return Mapped{p,350+24*t+3.9f*x,410-53*t,lighting(x,nz)};
            });
            for(int j=0;j<5;++j) {
                float t=.16f+j*.14f,b=std::sin(3.14159f*std::sqrt(t));
                float radius=6.5f-1.6f*t+b;
                P offset{1.5f*d*b,0,1.6f*b};
                thread(ring(t-.018f,radius,-.20f,.98f)+offset,
                       ring(t+.016f,radius,.20f,.98f)+offset,classic()?.6f:.34f,classic()?0xb77575:0x684238);
            }
        });
        }
        P delta=fingers-wrist;
        P mid=wrist+delta*.54f;
        P across=lateral(delta.normal());
        if(action.weight>0 || (i && h[touch::Clasp]>0)){
            // Transport the finger spread through a palm facing the viewer.
            // Crossing the camera axis must not swap thumb and little finger.
            const P axis=delta.normal();
            const float k=axis.x/std::max(.01f,1+axis.z);
            const P sideOfHand{1-axis.x*k,-axis.y*k,-axis.x};
            across=(across+(sideOfHand-across)*smooth(3*std::max(action.weight,h[touch::Clasp]))).normal();
        }
        const float swing=f.scene==Scene::Still?0:2.1f*std::sin(float(f.pose.time)*2.06f);
        float handleRoll=swing-7*g.weight*g.swing;
        P grasp=mid+delta*.205f;
        grip[i]=screen(grasp);
        if(action.weight>0)hands[i]=rotate(grasp);
        const auto visible=project({grasp});
        palms.hand[i]={visible.x/side,visible.y/side};
        if(chuqing())qingPalm[i]=grasp;
        if(tulip())tulipPalms[i]=grasp;
        Handle handle{grasp,Rotation(handleRoll-4),Rotation(handlePitch),Rotation(handleYaw)};
        if(summerPose.weight>0){
            summerGrip[i]=grasp;
            if(i && summerPose.scene==Scene::NymphSwing){
                float hold=std::max(summerPose.seat,summerPose.grasp);
                if(hold>0){
                    Handle upright{grasp,Rotation(88),Rotation(0),Rotation(2)};
                    drawGrip(upright,wrist,fingers,hold,false,r,f);
                    continue;
                }
            }
        }
        if(kitty() && i && entryAge>=0)
            kittyBag(wrist,1-smooth((entryAge-welcome::lead-4.49f)/.31f),
                     -10+8*std::sin(5*(entryAge-welcome::lead))+12*welcome::squeeze(entryAge-welcome::lead),0,6);
        if(tulip() && tulipHold(i,wrist,grasp)){inFront=false;continue;}
        if(fittedGrip && !i && (!tulip() || f.scene==Scene::Sparkler || f.scene==Scene::Lantern)) {
            bool stick=(f.scene==Scene::Sparkler || f.scene==Scene::Lantern) && r.amount>.5f;
            float weight=stick?smooth(2*r.amount-1):smooth(r.caseScale);
            if(chuqing()) {
                weight*=1-drizzle::window(chaseAge,0,.55f,16.94f,17.6f);
                weight*=1-drizzle::window(breezeAge,1.72f,2.31f,5.12f,5.79f);
            }
            if(weight>0) {
                drawGrip(handle,wrist,fingers,weight,stick,r,f);
                if(chuqing() || tulip() || (summerPose.scene==Scene::NymphSwing && summerPose.t>=18.1f))continue;
                if(wilis())wilisBag(handle,r.caseScale);
                else if(kitty())kittyBag(grasp,r.caseScale,handleRoll-6,handlePitch,handleYaw);
                else caseModel(handle,r.caseScale);
                continue;
            }
        }
        if(running && !i) {
            across=(across*(1-running)+handle.rotate({1,0,0})*running).normal();
        }
        const P curl=across.cross(delta.normal()).normal();
        part(dress()?PixelArt::Porcelain:PixelArt::Glove);
        const unsigned handColor=chuqing()?0xf4cfbf:kitty()?0xf2c3b5:dress()?0xffdecf:classic()?0xe3e5ee:glove;
        const float fist=action.weight*action.close[i];
        if(fist>0){
            // Fill the heel between the cuff and the curled fingers.
            const P centerOfPalm=grasp-delta*.12f;
            oval(centerOfPalm,P{9.2f,8.5f,7.6f}*fist,handColor);
        }
        along(wrist,mid,[&](auto ring,auto lighting){
            surface<14>(6,pixel?handColor:0,[&](int j,float x,float nz){
                constexpr float t[]{-.06f,0,.31f,.37f,.76f,1.f};
                constexpr float radius[]{5,7.3f,7.7f,6.2f,7.4f,7.1f};
                return Mapped{ring(t[j],radius[j],x,nz),382+6*x,344-18*t[j],
                              (chuqing()?-.02f:.15f)+lighting(x,nz)};
            });
        });

        bool closed=(!i && r.caseScale>.48f && !chuqing() && !tulip()) || (!fittedGrip && (f.scene==Scene::Sparkler || f.scene==Scene::Lantern));
        // The nib is on the far side of the glass. Model the pen and
        // fingers in one depth buffer so they can wrap around each other.
        const float penHold=studyHands && !i && task==study::Tablet?r.desk.zoom:0;
        const float brushHold=studyHands && !i && task==study::Drawing?r.desk.zoom:0;
        const float support=studyHands && i && task==study::Drawing?r.desk.zoom:0;
        Rotation face(-r.yaw);
        auto around=[&](P v){return grasp+face.yaw(v);};
        if(penHold>.025f){
            V nib=r.desk.at(r.desk.tip)-r.desk.at(r.desk.stylusGrip());
            P shaft=face.yaw({nib.x/ratio,nib.y/ratio,-12*penHold});
            auto point=[&](float s){return grasp+shaft*s;};
            part(PixelArt::Stage);
            capsule(point(-1.26f),point(.82f),2.15f*penHold,1.95f*penHold,0xf3fdff);
            capsule(point(.82f),point(1),1.95f*penHold,.48f*penHold,0x7093b8);
            capsule(point(-1.30f),point(-1.15f),2.16f*penHold,2.2f*penHold,0x336392);
            part(dress()?PixelArt::Porcelain:PixelArt::Glove);
        }else if(holding && !(studyHands && task==study::Computer && !(i && r.desk.grasp>.75f)))
            part(PixelArt::Grip);
        for(int j=0;j<4;++j) {
            float spread=(j-1.5f);
            P knuckle=mid+across*(spread*3.15f);
            if(dress())knuckle=knuckle-delta*.068f;
            P end=fingers+across*(spread*4.1f)-delta*(.07f*std::abs(spread));
            if(i && !dress())end.x-=7.f*(1-r.amount);
            if(holding)end=end+(grasp-end)*(.23f*r.amount);
            if(closed)end=mid+delta*.28f+across*(spread*2.6f)+P{0,0,4};
            else if(f.scene==Scene::Photo && i && j<2)end=knuckle+delta*.13f;
            P joint=(knuckle+end)*.5f+P{d*1.9f*(1-r.amount),0,closed?1.8f:-1.5f};
            if(kitty() && entryAge>=0) {
                float t=entryAge-welcome::lead;
                float fold=i?welcome::pulse(t,-3.56f,-3.21f)*(1-welcome::pulse(t,.87f,1.21f))
                            :welcome::grip(t);
                // Wrap the pads over the near edge of the handle or
                // the plush waist without rotating the wrist off its mark.
                joint=joint+face.yaw({0,-1.1f,3.2f})*fold;
                end=end+face.yaw({i?1.6f:-1.5f,1.4f,-4.6f})*fold;
            }
            if(chuqing() && !holding) {
                float k=drizzle::actionWeight(rainAge,breezeAge,chaseAge);
                float flex=k*(.35f+.18f*std::sin(stageTime*2.76f-.3f*j)+j*.12f);
                end=end-curl*(flex*6.3f)-delta*(.083f*flex);
                joint=joint-curl*(1.5f*flex);
                // At 33.25 s just the index finger is extended above
                // the flowers. The three others curl down over the lip.
                float pinch=i?drizzle::window(chaseAge,.48f,.9f,1.63f,2.03f):0;
                if(pinch>0) {
                    auto brim=drizzle::hat(r,chaseAge);
                    float rimX=31+2.9f*j;
                    P bend=brim.at({rimX+3,-3+1.1f*j,66-1.45f*j});
                    P finger=brim.at(j==0?P{22,-7,55}:P{rimX+1,12.f+j,65-1.45f*j});
                    joint=drizzle::lerp(joint,bend,pinch);
                    end=drizzle::lerp(end,finger,pinch);
                }
            }
            if(wilis() && bloomAge>=0) {
                float relax=tide::weight(bloomAge)*(.67f+.33f*std::sin(3.4f*bloomAge-j*.32f));
                end=end-delta*(relax*(.05f+.036f*j))+curl*(relax*(4+1.2f*j));
                joint=joint+curl*(relax*1.2f);
            }
            if(holding)joint.z+=5.5f*r.amount;
            if(meal.hold>0) {
                // Support the lower edge of the snack with the fingertips.
                P arc=Rotation(-r.yaw).yaw({-d*(2.5f-.48f*spread),1.9f*spread,4});
                joint=joint+arc*meal.hold;
                end=end+(arc+P{0,1,1.6f})*meal.hold;
            }
            if(closed)joint=joint+delta*.18f;
            if(running) {
                // Curve the four fingers around the handle, or loosely
                // into the free palm with a little extra pinky flexion.
                float flex=closed?1.f:.60f+.08f*spread+.09f*g.swing;
                P knuckleArc=knuckle+delta*(.24f-.01f*std::abs(spread))+curl*(3*flex);
                P tip=knuckleArc+delta*(.22f-.29f*flex)-curl*(7*flex);
                joint=joint+(knuckleArc-joint)*running;
                end=end+(tip-end)*running;
            }
            if(pixel && pixel->skin==Costume::Idol && !i && j==0) {
                joint=joint+(wrist+P{-12,-12,6}-joint)*(1-r.amount);
                end=end+(wrist+P{-19,-25,8}-end)*(1-r.amount);
            }
            if(pixel && pixel->skin==Costume::Idol && i && !closed) {
                end.x-=(1-r.amount)*std::abs(spread)*3;
                end.y+=(1-r.amount)*spread*3.1f;
            }
            if(spreadPalm>0 || clasp>0){
                // Lift the four fingertips off the palm in sequence. A
                // loose clasp closes over the pointer, thumb last.
                const float flex=clasp*(.85f+.05f*j);
                P open=knuckle+delta*(.47f-.052f*std::abs(spread))+across*(spread*2.6f);
                joint=joint+((knuckle+open)*.5f-joint)*spreadPalm;
                end=end+(open-end)*spreadPalm;
                joint=joint+(knuckle+delta*.24f+face.yaw({0,0,4})-joint)*flex;
                end=end+(knuckle-delta*.04f+face.yaw({0,0,7})-end)*flex;
            }
            if(fist>0){
                // Wrap the fingers around the front edge of the basket or page.
                joint=joint+(around({spread*4.15f,-5,5})-joint)*fist;
                end=end+(around({spread*3.72f,3.7f,6})-end)*fist;
            }
            if(penHold>0){
                // Index over the barrel, middle finger beneath. The
                // two shorter fingers close towards the heel of the palm.
                constexpr P roots[]={{-8,2,0},{-5,4,2},{-3,6,1},{0,7,0}};
                constexpr P bends[]={{-5,-4,4},{-1,3,5},{1,6,4},{3,8,2}};
                constexpr P tips[]={{1,0,4},{4,4,1},{1,8,-1},{2,10,-2}};
                knuckle=knuckle+(around(roots[j])-knuckle)*penHold;
                joint=joint+(around(bends[j])-joint)*penHold;
                end=end+(around(tips[j])-end)*penHold;
            }
            if(brushHold>0){
                // Index curls over the shaft. The middle finger supports it
                // while the last two fingers fold back into the palm.
                constexpr P roots[]={{2,-3,0},{2,1,1},{3,4,0},{5,6,-1}};
                constexpr P bends[]={{-3,-5,4},{-5,2,4},{-3,5,4},{0,8,3}};
                constexpr P tips[]={{-5,-1,4},{-4,3,2},{0,6,1},{3,8,0}};
                knuckle=knuckle+(around(roots[j])-knuckle)*brushHold;
                joint=joint+(around(bends[j])-joint)*brushHold;
                end=end+(around(tips[j])-end)*brushHold;
            }
            if(support>0){
                // Palm up. The four fingers curl under the wooden lip.
                knuckle=knuckle+(around({5,1+spread,spread*2})-knuckle)*support;
                joint=joint+(around({-3,2+spread,spread*2+1})-joint)*support;
                P tip=around({-9+.6f*spread*spread,-1+spread,spread*2+2});
                end=end+(tip-end)*support;
            }
            capsule(knuckle,joint,1.94f,1.82f,handColor);
            capsule(joint,end,1.82f,1.45f,handColor);
            oval(joint,{1.83f,1.83f,1.83f},handColor);
            oval(end,{1.41f,1.41f,1.41f},handColor);
        }
        if(holding)part(nymph()?PixelArt::Porcelain:PixelArt::Glove);
        P thumb=mid+across*(-11*d)+P{0,0,4};
        thumb=thumb+(mid+across*(-8*d)-curl*3+delta*.12f-thumb)*running;
        thumb=thumb+(mid-across*(14*d)+delta*.09f-thumb)*spreadPalm;
        thumb=thumb+(mid-across*(5*d)+face.yaw({0,0,8})-thumb)*clasp;
        if(fist>0){
            thumb=thumb+(around({-8*d,2,7})-thumb)*fist;
            const P pad=thumb+(around({-2*d,1,9})-thumb)*fist;
            capsule(thumb,pad,2.45f*fist,2.2f*fist,handColor);
            oval(pad,P{2.2f,2.2f,2.2f}*fist,handColor);
        }
        if(penHold>0){
            thumb=thumb+(around({5,4,-3})-thumb)*penHold;
            P pad=thumb+(around({4,-1,-2.5f})-thumb)*penHold;
            capsule(thumb,pad,2.45f,2.15f,handColor);
            oval(pad,{2.1f,2.1f,2.1f},handColor);
        }
        if(brushHold>0){
            part(PixelArt::Grip);
            thumb=thumb+(around({6,4,4})-thumb)*brushHold;
            P pad=thumb+(around({1,0,5})-thumb)*brushHold;
            capsule(thumb,pad,2.45f,2.12f,handColor);
            oval(pad,{2.1f,2.1f,2.1f},handColor);
        }
        if(support>0){
            // Only the thumb crosses the outer rim, clear of the pigments.
            part(PixelArt::Grip);
            thumb=thumb+(around({13,-5,4})-thumb)*support;
            P pad=thumb+(around({10,-10,5})-thumb)*support;
            capsule(thumb,pad,2.6f,2.2f,handColor);
            oval(pad,{2.2f,2.2f,2.2f},handColor);
        }
        capsule(wrist+delta*.3f,thumb,3,2.4f,handColor);
        inFront=false;
        if(!i && !kitty() && !wilis() && !chuqing() && !tulip())caseModel(handle,r.caseScale);
    }
    if(action.weight>0 && action.appear>0 && action.prop!=play::Prop::None)playProp(action,hands);
}

// Combine 2 x 2 samples directly into the layered window. SSE2 is part of
// the x64 baseline. Alpha is averaged along with the premultiplied colors.
static void resolve(unsigned* dst,const unsigned* src,int width) {
    for(int y=0;y<width;y++,src+=4*width,dst+=width) {
        int x=0;
        for(;x+3<width;x+=4) {
            auto pair=[&](int offset) {
                auto a=_mm_loadu_si128(reinterpret_cast<const __m128i*>(src+offset));
                auto b=_mm_loadu_si128(reinterpret_cast<const __m128i*>(src+offset+2*width));
                return _mm_shuffle_epi32(_mm_avg_epu8(a,b),_MM_SHUFFLE(3,1,2,0));
            };
            auto l=pair(x*2),r=pair(x*2+4);
            auto result=_mm_avg_epu8(_mm_unpacklo_epi64(l,r),_mm_unpackhi_epi64(l,r));
            _mm_storeu_si128(reinterpret_cast<__m128i*>(dst+x),result);
        }
        for(;x<width;x++) {
            auto a=_mm_loadl_epi64(reinterpret_cast<const __m128i*>(src+2*x));
            auto b=_mm_loadl_epi64(reinterpret_cast<const __m128i*>(src+2*x+2*width));
            auto v=_mm_avg_epu8(a,b);
            dst[x]=unsigned(_mm_cvtsi128_si32(_mm_avg_epu8(v,_mm_srli_si128(v,4))));
        }
    }
}

std::vector<Model::Face> Model::standingMesh() {
    // Run the same mesh builder once, before depth testing and back-face
    // removal. Keep coordinates in the costume's units, with Y down.
    std::vector<Face> faces;
    faces.reserve(21000);
    Frame frame{{},Scene::Still};
    Rig pose=solve(frame);
    scale=1/ratio;
    shift={95-484/ratio,208-453/ratio};
    turn=Rotation(pose.yaw);
    recording=&faces;
    legs(pose,frame);outfit(pose);head(pose);arms(pose,frame);
    recording=nullptr;
    return faces;
}

#include "leo.inl"

void Model::draw(Gdiplus::Graphics& g,const Rig& base,const Frame& f,float px,unsigned* dib,V offset,PixelArt* style) {
    // The pixel renderer owns the sampling grid. Only the standalone
    // smooth model needs an additional pair of samples per axis.
    int width=int(std::round(px));
    pixel=dib && style && width==style->resolution()?style:nullptr;
    int samples=pixel?1:2;
    // The pixel pipeline indexes the depth and part buffers with the
    // same stride. PixelArt::begin has already limited the raster size.
    side=pixel?width:std::clamp(samples*width,192,f.scene==Scene::Still?2160:1200);
    const bool direct=dib && side==samples*width;
    shift=direct?offset*float(samples):V{};
    scale=side/float(canvas);
    rgba.resize(size_t(side)*side);
    depth.resize(rgba.size());
    std::fill(rgba.begin(),rgba.end(),0u);
    std::fill(depth.begin(),depth.end(),-10000.f);
    if(pixel && pixel->skin==Costume::Leo) {
        flight={};seatDrop=0;
        if(familyPose)familyView(true);
        Leo(*this,f).draw();
        std::copy(rgba.begin(),rgba.end(),dib);
        pixel=nullptr;
        return;
    }
    const bool replayKitty=live && kitty() && f.scene==Scene::KittyEntry && f.pose.age+.001<entryAge;
    entryAge=kitty() && f.scene==Scene::KittyEntry && f.pose.age<duration(f.scene)?float(f.pose.age):-1;
    bloomAge=wilis() && f.scene==Scene::WilisBloom && f.pose.age<duration(f.scene)?float(f.pose.age):-1;
    rainAge=chuqing() && f.scene==Scene::ChuqingEntry?float(f.pose.age):-1;
    breezeAge=chuqing() && f.scene==Scene::ChuqingBreeze?float(f.pose.age):-1;
    chaseAge=chuqing() && f.scene==Scene::ChuqingChase?float(f.pose.age):-1;
    const bool performing=pixel && pixel->skin==Costume::Idol && idolScene(f.scene);
    idolAge=performing && f.pose.age<duration(f.scene)?float(f.pose.age):-1;
    idolBloom=f.scene==Scene::IdolBloom;
    Rig r=chuqing()?drizzle::pose(f,base,rainAge,breezeAge,chaseAge):entryAge>=0?welcome::pose(f,entryAge):kitty()?welcome::gesture(f,base):
                wilis()?tide::pose(f,base,bloomAge):performing?concert::pose(f,idolBloom,float(f.pose.age)):base;
    const bool replayTulip=tulip() && f.scene==Scene::TulipEntry && f.pose.age+.001<tulipAge;
    if(live && (f.scene!=lastScene || replayTulip) && tulip())exitFlight=flight;
    flight={};
    if(live && tulip() && (f.scene!=lastScene || replayTulip)){
        leavingTulip=lastScene==Scene::TulipEntry || tulipExit>0;
        tulipExitBend=tulipBend;
        for(int i=0;i<2;++i)tulipExitLegs[i]=tulipLegs[i];
    }
    tulipBend=tulipExit=0;
    if(tulip())tulipPose(f,r);
    // Offline exports have no matching displayedRig or displayedArm.
    // Never let a preview become the starting pose of a live transition.
    const auto savedSummer=summerPose;
    const float savedExit=summerExit;
    const bool replaySummer=live && nymph() && nymphScene(f.scene) && f.pose.age+.001<summerPose.age;
    if(live && nymph() && (lastScene!=f.scene || replaySummer)) {
        previousSummer=summerPose;
        leavingSummer=previousSummer.weight>.001f || summerExit>0;
        if(leavingSummer)for(int i=0;i<2;++i)lastStep[i]=summerStep[i];
    }
    summerExit=0;
    summerPose={};
    if(nymph() && nymphScene(f.scene))summer::pose(f,r,summerPose);
    // Crossfade actual joint positions on an interrupted reach or seated
    // pose. The clock is independent of the age of the incoming action.
    transitionWeight=0;
    if(live && (f.scene!=lastScene || replaySummer || replayTulip || replayKitty)) {
        previousFreePalm=freePalm;
        // The concert solves the legs in 3D after the common rig. Save
        // those actual joints and the dolly on a drag or a manual replay.
        leavingConcert=idolScene(lastScene) && pixel && pixel->skin==Costume::Idol;
        if(leavingConcert) {
            fromZoom=idolZoom;
            for(int i=0;i<2;++i)fromIdol[i]=idolLeg[i];
        }
        const bool interrupt=(chuqing() && (chuqingGesture(lastScene) || lastScene==Scene::ChuqingEntry)) ||
            leavingConcert || (tulip() && leavingTulip) || (nymph() && leavingSummer) ||
            (kitty() && lastScene==Scene::KittyEntry && f.scene!=Scene::Idle) ||
            lastScene==Scene::Eat || lastScene==Scene::Present ||
            lastScene==Scene::Accept || lastScene==Scene::Retract || wasSeated ||
            wasReacting || displayedRig.amount>.02f || transitionStart>=0;
        transitionStart=-1;
        if(interrupt && !f.feedingNow() && f.scene!=Scene::Still) {
            beforeMeal=displayedRig;
            for(int i=0;i<2;++i)previousArm[i]=displayedArm[i];
            transitionStart=f.pose.time;
        } else if(f.feedingNow() && lastScene!=Scene::Offer) {
            beforeMeal=displayedRig;
            for(int i=0;i<2;++i)previousArm[i]=displayedArm[i];
        }
        lastScene=f.scene;
    }
    if(live && transitionStart>=0) {
        const float span=.42f+(f.scene==Scene::Idle?.38f*beforeMeal.seat:0.f);
        transitionWeight=1-feeding::ease(float(f.pose.time-transitionStart)/span);
        if(transitionWeight<=0)transitionStart=-1;
    }
    if(f.feedingNow()) {
        float w=f.serving.previousWeight(float(f.pose.age));
        if(w>0)settle(r,w);
    } else if(transitionWeight>0)settle(r,transitionWeight);
    else beforeMeal=r;
    if(tulip() && live && leavingTulip) {
        tulipExit=f.feedingNow()?f.serving.previousWeight(float(f.pose.age)):transitionWeight;
        tulipBend=blend(tulipBend,tulipExitBend,tulipExit);
        flight.slide=blend(flight.slide,exitFlight.slide,tulipExit);
        flight.zoom=blend(flight.zoom,exitFlight.zoom,tulipExit);
    }
    playSmile=f.playPose.smile*f.playPose.weight;
    if(f.playPose.weight>0){
        playBody(f.playPose,r);
        if(tulip())tulipBasketWeight=r.caseScale;
    }
    if(live){
        displayedRig=r;wasSeated=r.seat>0;
        wasReacting=f.scene==Scene::Idle && (f.reaction!=touch::Sample{} || f.playPose.weight>0);
    }
    if(meeting){
        float weight=std::abs(meeting->turn);
        r.yaw=blend(r.yaw,meeting->turn<0?-70.f:70.f,weight*(1-r.gait.weight));
        r.caseScale*=1-smooth(weight*1.65f);
        if(tulip())tulipBasketWeight=r.caseScale;
        r.gait.chest*=.65f;
        r.nod-=.21f*weight;
        if(familyPose){
            Rig from=r;
            familyBody(r);
            float t=meeting->pose;
            for(auto member:{&Rig::yaw,&Rig::twist,&Rig::amount,&Rig::skirt,&Rig::tilt,&Rig::nod,
                             &Rig::breath,&Rig::look,&Rig::leanBack})r.*member=blend(from.*member,r.*member,t);
            r.belt=mix(from.belt,r.belt,t);
            r.chin=mix(from.chin,r.chin,t);
        }
    }else if(familyPose)familyBody(r);
    turn=Rotation(r.yaw);
    stageTime=f.scene==Scene::Still?0.f:float(std::fmod(f.pose.time,7200.));
    if(nymph()){
        const float w=f.feedingNow()?f.serving.previousWeight(float(f.pose.age)):transitionWeight;
        if(live && leavingSummer && w>0){
            summerExit=w;
            for(auto m:{&NymphMotion::zoom,&NymphMotion::slide,&NymphMotion::drop,&NymphMotion::seat,
                        &NymphMotion::kick,&NymphMotion::lag,&NymphMotion::flare,&NymphMotion::trailing})
                summerPose.*m=blend(summerPose.*m,previousSummer.*m,w);
        }
        if(summerPose.weight>0 || summerPose.seat>0)pixel->translucent=true;
        shift=shift+(V{484,453}*(1-summerPose.zoom)+V{summerPose.slide,summerPose.drop}*ratio)*scale;
        scale*=summerPose.zoom;
    }
    if(tulip()){
        shift=shift+V{484,935}*(scale*(1-flight.zoom));
        scale*=flight.zoom;
    }
    if(idolAge>=0 || (leavingConcert && transitionWeight>0)) {
        idolZoom=idolAge>=0?concert::zoom(idolBloom,idolAge):1;
        if(leavingConcert)idolZoom=blend(idolZoom,fromZoom,transitionWeight);
        shift=shift+V{484,490}*(scale*(1-idolZoom));
        scale*=idolZoom;
        if(idolAge>=0)idolStage(idolAge,idolBloom);
    }
    if(chuqing()) {
        // Leave room for the canopy and the airborne hat. Dolly out
        // about the grounded heel, then return at the end of the shot.
        float zoom=rainAge>=0 && rainAge<8.8f?1:1-.275f*drizzle::window(chaseAge,4.34f,5.98f,9.12f,10.87f)
                    -.226f*drizzle::window(rainAge,0,8.7f,15.4f,16.87f);
        shift=shift+V{484,938}*(scale*(1-zoom));
        scale*=zoom;
    }
    if(familyPose)familyView(false);
    giftRadius=0;
    if(r.seat>0) {
        // Unfold a wooden garden stool under her as she bends her knees.
        const float k=smooth(r.seat*1.55f);
        const float y=blend(471.f,sitting::stoolTop+11,k);
        part(PixelArt::Furniture);
        for(float d:{-1.f,1.f}) {
            capsule({95+35*d*k,y,0},{95+45*d*k,471,3},6*k,4*k,0x825139);
            capsule({95+35*d*k,y,-26},{95+43*d*k,467,-33},6*k,4*k,0x60382a);
        }
        capsule({95-41*k,471-48*k,1},{95+41*k,471-48*k,1},3*k,3*k,0x9f663b);
        oval({95,y,0},{55*k,9*k,41*k},0x824128);
        oval({95,y-5*k,0},{55*k,6*k,41*k},0xf4ba67);
        seatPivot=local(r.belt).y;
        seatReach=sitting::reach(r.seat);
    }
    if(rainAge>=0 && rainAge<8.8f) {
        chuqingScroll(rainAge);
        std::copy(rgba.begin(),rgba.end(),dib);
        pixel=nullptr;
        return;
    }
    legs(r,f);
    seatDrop=r.lowering/ratio;
    outfit(r,f.playPose.weight*f.playPose.bend);
    seatDrop=0;
    head(r);
    faceCenter=screen(local(r.chin,26)+P{0,-44,0});
    // The saved arms already contain the stride. Let the legs plant
    // independently, without applying the run's depth offset a second time.
    if(f.feedingNow())r.gait={};
    arms(r,f);
    if(tulip()){
        tulipProps(r);
        if(flight.zoom!=1){
            auto placed=[&](V p){return V{399,935}+(p-V{399,935})*flight.zoom;};
            faceCenter=placed(faceCenter);
            for(auto& hand:grip)hand=placed(hand);
        }
    }
    if(summerPose.weight>0)nymphStage(r);
    if(nymph() && (summerPose.zoom!=1 || summerPose.slide || summerPose.drop)){
        auto placed=[&](V p){return V{399,453}+(p-V{399,453})*summerPose.zoom+V{summerPose.slide,summerPose.drop}*ratio;};
        faceCenter=placed(faceCenter);
        for(auto& hand:grip)hand=placed(hand);
    }
    if(!live){summerPose=savedSummer;summerExit=savedExit;}
    if(r.nap.table>0)restProps(r);
    if(entryAge>=0)windUpToy(entryAge);
    if(wilis())wilisFlowers(r);
    if(chuqing()){
        chuqingProps(r);
        if(rainAge>=0 && rainAge<9.4f) {
            shift=direct?offset:V{};
            scale=side/float(canvas);
            chuqingScroll(rainAge);
        }
    }
    pixel=nullptr;
    if(samples==1) {std::copy(rgba.begin(),rgba.end(),dib);return;}
    if(direct) {resolve(dib,rgba.data(),width);return;}
    if(dib)g.Clear(Gdiplus::Color(0,0,0,0));
    Gdiplus::Bitmap bmp(side,side,side*4,PixelFormat32bppPARGB,reinterpret_cast<BYTE*>(rgba.data()));
    g.DrawImage(&bmp,0,0,canvas,canvas);
}
}
