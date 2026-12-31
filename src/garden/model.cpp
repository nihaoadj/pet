#include "model.h"
#include "painter.h"
#include "wardrobe.h"
#include "kitty_entry.h"
#include "wilis_motion.h"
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
    if(seatDrop>0) {
        // Bend the dress and both thighs together. The boot and shin
        // advance as a unit, not as an extension of the folded thigh.
        float along=std::clamp((v.p.y-seatPivot)/92.f,0.f,1.f);
        v.p.y-=seatDrop*along;
        v.p.z+=seatReach*along;
    }
    P p=rotate(v.p);
    return {(484+ratio*(p.x-95))*scale+shift.x,(453+ratio*(p.y-208))*scale+shift.y,
            p.z,v.u-texX,v.v-texY,v.light};
}

// Orthographic projection makes screen-space interpolation exact. Zero
// selects the base atlas, and named materials select detail maps or ramps.
void Model::triangle(const Vertex& a,const Vertex& b,const Vertex& c,unsigned material,bool twoSided) {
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
            if(!material || material==videoFace || material==idolFace || material==nymphCloth ||
               material==classicVideo || material==kittyFabric || material==kittySkin ||
               material==wilisSilk || material==wilisFace || material==wilisCollar) {
                const bool wilisMap=material==wilisSilk || material==wilisFace || material==wilisCollar;
                const bool kittyMap=material==kittyFabric || material==kittySkin;
                int width=wilisMap?wilisWidth:kittyMap?kittyWidth:material==classicVideo?classicWidth:
                          material==idolFace?idolSize:material?nymphWidth:texWidth;
                int height=wilisMap?wilisHeight:kittyMap?kittyHeight:material==classicVideo?classicHeight+288:
                           material==idolFace?idolSize:material?nymphHeight:texHeight;
                float u=std::clamp(a.u+v*(b.u-a.u)+w*(c.u-a.u),0.f,width-1.01f);
                float t=std::clamp(a.v+v*(b.v-a.v)+w*(c.v-a.v),0.f,height-1.01f);
                const auto* q=(material?detailMap:texture.data())+int(t)*width+int(u);
                auto lerp=[](unsigned l,unsigned r,int k) {
                    unsigned a1=((l&0xff00ff)*(256-k)+(r&0xff00ff)*k)>>8;
                    unsigned a2=((l&0xff00)*(256-k)+(r&0xff00)*k)>>8;
                    return (a1&0xff00ff)|(a2&0xff00);
                };
                int k=int(256*(u-int(u)));
                rgb=lerp(lerp(q[0],q[1],k),lerp(q[width],q[width+1],k),int(256*(t-int(t))));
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
                    rgb=classicDetail(u+.5f,t+.5f,rgb,pixel->displaySize);
                    // Align the two mouth corners on the moving cheek
                    // mesh. During deceleration the lips close gradually.
                    if(classicSmile>0 && t>282 && t<337 && u>177 && u<263) {
                        float du=u-219.5f,dt=t-308;
                        float lipU=334.6f+.658f*du,lipV=619.8f+.625f*dt;
                        auto s=detailMap+int(lipV)*width+int(lipU);
                        int f=int((lipU-int(lipU))*256);
                        auto smile=lerp(lerp(s[0],s[1],f),lerp(s[width],s[width+1],f),int((lipV-int(lipV))*256));
                        float fade=smooth((43-std::abs(du))/13)*smooth((26-std::abs(dt))/11);
                        rgb=mixRGB(rgb,smile,classicSmile*fade);
                    }
                    jaw=t>260 && u>135 && u<301;
                }
            }
            float light=a.h+v*(b.h-a.h)+w*(c.h-a.h);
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
            rgba[at]=tint(rgb,light);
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
#include "nymph.inl"
#include "classic.inl"
#include "kitty.inl"
#include "wilis.inl"
#include "feeding_model.inl"

void Model::head(const Rig& r) {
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

void Model::outfit(const Rig& r) {
    P waist=local(r.belt),chest=waist+P{0,r.breath/ratio,0};
    Rotation roll(r.twist),flap(r.skirt);
    const float rest=1-r.amount;
    const Gait& g=r.gait;
    const float motion=g.weight;
    Rotation shoulders(motion*g.turn);
    Rotation hips(motion*g.pelvisYaw);
    auto top=[&](P p){
        float h=std::clamp((208-p.y)/84.f,0.f,1.f);
        p.x-=rest*(3*h+3*h*h);
        p.z+=rest*(6*h*h-2*h);
        p.z-=19*h*r.leanBack;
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
    auto skirt=[&](P p){return waist+flap.roll(hips.yaw(p-pivot));};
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

void Model::legs(const Rig& r,const Frame&) {
    const auto& gait=r.gait;
    const float move=gait.weight;
    for(int i=0;i<2;++i) {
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
        P joint{95+15*d,step.jointY,step.jointZ};
        P targetKnee{95+15*d,step.kneeY,step.kneeZ};
        P axis=(joint-targetKnee).normal();
        if(gait.run) {
            auto leg=runLeg(r,i);
            hip=leg.hip;knee=leg.knee;
            axis=(leg.ankle-knee).normal();
            ankle=leg.ankle-(P{0,44,0}*(1-move)+axis*(44*move));
        } else {
            knee=knee+(targetKnee-knee)*move;
            ankle=ankle+(joint-axis*44-ankle)*move;
        }
        if(wilis()) {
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
                float transfer=welcome::pulse(entryAge,2.15f,2.8f)-welcome::pulse(entryAge,3.02f,3.55f);
                knee.x+=together*(8*transfer-3);
                knee.z+=together*(4+6*welcome::pulse(entryAge,3.2f,3.65f));
                ankle.x-=together*turn.s*ankle.z;
            }
        } else if(nymph()) {
            knee.x+=(i?9.f:4.f)*(1-r.amount);
            ankle.x+=(i?13.f:7.f)*(1-r.amount);
        } else if(dress()) {
            knee.x+=(i?8.f:-3.f)*(1-r.amount);
            ankle.x+=(i?17.f:6.f)*(1-r.amount);
        }
        P shin=(ankle-knee).normal();
        P sideAxis=(P{1,0,0}-shin*shin.x).normal(),front=sideAxis.cross(shin);
        float kick=i?24*r.reach:42*r.heelKick;
        float turnout=d*5-8+18*(1-r.amount);
        if(wilis() && bloomAge>=0)turnout-=r.yaw*tide::weight(bloomAge);
        if(kitty() && entryAge>=0)
            turnout=blend(turnout,(i?-3.f:-42.f)-r.yaw,welcome::weight(entryAge));
        Rotation roll(l.foot),point(-std::min(44.f,raise*.86f)-kick),out(turnout);
        auto rest=[&](P p){return roll.roll(point.pitch(out.yaw(p)));};
        Rotation toe(step.pitch);
        P cuff=(P{1,0,0}-axis*axis.x).normal(),instep=cuff.cross(axis);
        auto shaft=[&](P p){return cuff*p.x+axis*p.y+instep*p.z;};
        auto orient=[&](P p){return rest(p)*(1-move)+shaft(p)*move;};
        // Blend the lower shaft into the foot around the ankle, so that
        // rolling over the toe never pitches the whole calf with the shoe.
        auto boot=[&](P p){
            if(dress() && move<1) {
                // Let the instep ease the shin into the heel. Both toes
                // retain the same contact height throughout the blend.
                float bend=(1-move)*(1-r.amount)*(1-smooth((p.y-24)/36));
                p.x+=bend*p.y*shin.x;
            }
            if(!move)return ankle+rest(p);
            float flex=smooth((p.y-20)/27);
            P v=p-P{0,44,0};
            P bent=shaft(p)+(toe.pitch(v)-shaft(v))*flex;
            return ankle+rest(p)*(1-move)+bent*move;
        };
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
            P axis=knee+(ankle-knee)*t+P{1.9f*d*flex,0,-5*flex};
            P radial=around*(1-tuck)+orient({x,0,z})*tuck;
            P p=axis*(1-tuck)+boot({0,(t-1)*80,0})*tuck+radial*(radius[j]+.55f*wrinkle);
            p=p+shin*(wrinkle*1.1f);
            float light=.63f+.32f*lit+.10f*smooth(t*4)-.25f*smooth((t-.91f)/.1f);
            return wardrobe::cloth(p,wardrobe::denim,128+108*x*d,82+83*std::min(1.07f,t),light);
        });
        part(PixelArt::Boot);
        auto lit=[&](P p,float x,float z) {
            float u=451+x*(p.y>43?19:14);
            float v=std::clamp(823+p.y*1.81f,823.f,939.f);
            float glint=smooth((p.y-48)/9.f)*smooth((.57f-std::abs(x+.26f))/.57f);
            return Mapped{boot(p),u,v,.72f+.39f*z-.13f*x+.25f*glint};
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
    const bool bare=nymph() || kitty() || wilis();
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

void Model::arms(const Rig& r,const Frame& f) {
    const Gait& g=r.gait;
    const float running=g.run?g.weight:0;
    const bool fittedGrip=classic() || nymph() || kitty() || wilis();
    const bool holding=fittedGrip && (f.scene==Scene::Read || f.scene==Scene::Gift);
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
        }
        if(holding) {
            // Approach the two sides of the cover or the stems. The
            // grips stay in the same plane as the projected prop.
            bool book=f.scene==Scene::Read;
            Rotation unturn(-r.yaw);
            auto goal=[&](float x,float y,float z) {
                return local(r.belt)+unturn.yaw({d*x,y+r.breath/ratio,z});
            };
            P gripPoint=goal(book?44.f:10.5f,book?-17.f:-4.f,66);
            P cuff=goal(book?62.f:31.f,book?-4.f:4.f,54);
            P tips=cuff+(gripPoint-cuff)*(1/.745f);
            float t=smooth(r.amount);
            elbow=elbow+(goal(book?57.f:51.f,-9,10)-elbow)*t;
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
        if(!feedingPose)previousArm[i]={shoulder,elbow,wrist,fingers,handlePitch,handleYaw};
        else if(float w=f.serving.previousWeight(float(f.pose.age));w>0) {
            const auto& a=previousArm[i];
            auto joint=[&](P now,P start){return now+(start-now)*w;};
            shoulder=joint(shoulder,a.shoulder);elbow=joint(elbow,a.elbow);
            wrist=joint(wrist,a.wrist);fingers=joint(fingers,a.fingers);
            handleYaw=blend(handleYaw,a.handleYaw,w);handlePitch=blend(handlePitch,a.handlePitch,w);
        }
        // Rings perpendicular to each bone keep the cloth folds, rolled
        // cuffs, seam and glove attached through every elbow rotation.
        auto lateral=[&](P axis) {
            if((f.scene==Scene::Toolbox || g.weight>0 || feedingPose) && axis.y>-.98f) {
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
        if(wilis())wilisSleeve(i,shoulder,elbow,wrist);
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
        const float swing=f.scene==Scene::Still?0:2.1f*std::sin(float(f.pose.time)*2.06f);
        float handleRoll=swing-7*g.weight*g.swing;
        P grasp=mid+delta*.205f;
        grip[i]=screen(grasp);
        Handle handle{grasp,Rotation(handleRoll-4),Rotation(handlePitch),Rotation(handleYaw)};
        if(kitty() && i && entryAge>=0)
            kittyBag(wrist,1-smooth((entryAge-4.49f)/.31f),-10+8*std::sin(5*entryAge),0,6);
        if(fittedGrip && !i) {
            bool stick=(f.scene==Scene::Sparkler || f.scene==Scene::Lantern) && r.amount>.5f;
            float weight=stick?smooth(2*r.amount-1):smooth(r.caseScale);
            if(weight>0) {
                drawGrip(handle,wrist,fingers,weight,stick,r,f);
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
        const unsigned handColor=dress()?0xffdecf:classic()?0xe3e5ee:glove;
        along(wrist,mid,[&](auto ring,auto lighting){
            surface<14>(6,pixel?handColor:0,[&](int j,float x,float nz){
                constexpr float t[]{-.06f,0,.31f,.37f,.76f,1.f};
                constexpr float radius[]{5,7.3f,7.7f,6.2f,7.4f,7.1f};
                return Mapped{ring(t[j],radius[j],x,nz),382+6*x,344-18*t[j],
                              .15f+lighting(x,nz)};
            });
        });

        bool closed=(!i && r.caseScale>.48f) || (!fittedGrip && (f.scene==Scene::Sparkler || f.scene==Scene::Lantern));
        if(holding)part(PixelArt::Grip);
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
            capsule(knuckle,joint,1.94f,1.82f,handColor);
            capsule(joint,end,1.82f,1.45f,handColor);
            oval(joint,{1.83f,1.83f,1.83f},handColor);
            oval(end,{1.41f,1.41f,1.41f},handColor);
        }
        if(holding)part(nymph()?PixelArt::Porcelain:PixelArt::Glove);
        P thumb=mid+across*(-11*d)+P{0,0,4};
        thumb=thumb+(mid+across*(-8*d)-curl*3+delta*.12f-thumb)*running;
        capsule(wrist+delta*.3f,thumb,3,2.4f,handColor);
        if(!i && !kitty() && !wilis())caseModel(handle,r.caseScale);
    }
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

void Model::draw(Gdiplus::Graphics& g,const Rig& base,const Frame& f,float px,unsigned* dib,V offset,PixelArt* style) {
    // The pixel renderer owns the sampling grid. Only the standalone
    // smooth model needs an additional pair of samples per axis.
    int width=int(std::round(px));
    pixel=dib && style && width==style->resolution()?style:nullptr;
    int samples=pixel?1:2;
    side=std::clamp(samples*width,192,f.scene==Scene::Still?2160:1200);
    const bool direct=dib && side==samples*width;
    shift=direct?offset*float(samples):V{};
    scale=side/float(canvas);
    rgba.resize(size_t(side)*side);
    depth.resize(rgba.size());
    std::fill(rgba.begin(),rgba.end(),0u);
    std::fill(depth.begin(),depth.end(),-10000.f);
    entryAge=kitty() && f.scene==Scene::KittyEntry?float(f.pose.age):-1;
    bloomAge=wilis() && f.scene==Scene::WilisBloom && f.pose.age<duration(f.scene)?float(f.pose.age):-1;
    Rig r=entryAge>=0?welcome::pose(f,entryAge):kitty()?welcome::gesture(f,base):
                wilis()?tide::pose(f,base,bloomAge):base;
    if(!f.feedingNow())beforeMeal=r;
    else if(float w=f.serving.previousWeight(float(f.pose.age));w>0)settle(r,w);
    turn=Rotation(r.yaw);
    stageTime=f.scene==Scene::Still?0.f:float(std::fmod(f.pose.time,7200.));
    giftRadius=0;
    if(r.seat>0) {
        // Unfold a wooden garden stool under her as she bends her knees.
        const float k=smooth(r.seat*1.8f);
        const float y=471-153*k;
        part(PixelArt::Box);
        for(float d:{-1.f,1.f}) {
            capsule({95+35*d*k,y,0},{95+45*d*k,471,3},6*k,4*k,0x825139);
            capsule({95+35*d*k,y,-26},{95+43*d*k,467,-33},6*k,4*k,0x60382a);
        }
        capsule({95-41*k,471-48*k,1},{95+41*k,471-48*k,1},3*k,3*k,0x9f663b);
        oval({95,y,0},{55*k,9*k,41*k},0x824128);
        oval({95,y-5*k,0},{55*k,6*k,41*k},0xf4ba67);
        seatPivot=local(r.belt).y+22;
        seatDrop=r.lowering/ratio;
        seatReach=92*std::sin(1.3f*r.seat);
    }
    legs(r,f);
    outfit(r);
    seatDrop=0;
    head(r);
    faceCenter=screen(local(r.chin,26)+P{0,-44,0});
    // The saved arms already contain the stride. Let the legs plant
    // independently, without applying the run's depth offset a second time.
    if(f.feedingNow())r.gait={};
    arms(r,f);
    if(entryAge>=0)windUpToy(entryAge);
    if(wilis())wilisFlowers(r);
    pixel=nullptr;
    if(samples==1) {std::copy(rgba.begin(),rgba.end(),dib);return;}
    if(direct) {resolve(dib,rgba.data(),width);return;}
    if(dib)g.Clear(Gdiplus::Color(0,0,0,0));
    Gdiplus::Bitmap bmp(side,side,side*4,PixelFormat32bppPARGB,reinterpret_cast<BYTE*>(rgba.data()));
    g.DrawImage(&bmp,0,0,canvas,canvas);
}
}
