#pragma once
#include "model.h"

// The three tracks start 3.00, 25.55 and 32.35 seconds into the film.
// Head angles are absolute. Hands are palm targets relative to the belt
// in the torso frame. Interpolate in time before solving either elbow.
namespace garden::drizzle {
inline float ramp(float t,float a,float b){return smooth((t-a)/(b-a));}
inline float window(float t,float a,float b,float c,float d){return ramp(t,a,b)-ramp(t,c,d);}
inline P lerp(P a,P b,float w){return a+(b-a)*w;}
template<class K> struct Track {
    const K *keys;
    int n;
    float t;
    template<size_t N> Track(const K (&k)[N],float time):keys(k),n(int(N)),t(time){}
    template<class T> T operator()(T K::*m) const {
        int i=0;
        while(i+2<n && keys[i+1].t<t)++i;
        auto &a=keys[std::max(0,i-1)],&b=keys[i],&c=keys[i+1],&d=keys[std::min(n-1,i+2)];
        float h=c.t-b.t,v=std::clamp((t-b.t)/h,0.f,1.f),u=1-v;
        auto l=(c.*m-a.*m)*(h/(c.t-a.t)),r=(d.*m-b.*m)*(h/(d.t-b.t));
        return b.*m*(u*u*(1+2*v))+c.*m*(v*v*(1+2*u))+(l*u-r*v)*(v*u);
    }
};
struct Key {
    float t,turn,gaze,tilt,nod,hip,lean;
    P left,right;
};
constexpr P L{-13,0,51},R{13,0,51};
constexpr Key rain[]{
    {8.7f,-166,-142,2,8,0,0,{-47,-13,32},{59,45,32}},
    {9.2f,-159,-128,-3,4,-1,-2,{-51,-16,37},{90,22,61}},
    {9.68f,-139,-106,-6,-3,-6,-3,{-58,-18,41},{68,-15,96}},
    {10.23f,-116,-86,-3,-13,-7,-1,{-65,-19,43},{50,-34,103}},
    {10.88f,-108,-82,0,-15,-8,-1,{-64,-18,44},{45,-39,105}},
    {11.45f,-100,-77,1,-12,-5,-2,{-65,-17,45},{43,-34,105}},
    {12.02f,-72,-51,5,0,1,-1,{-67,-15,44},{15,-32,99}},
    {12.52f,-42,-26,4,6,4,2,{-68,-12,42},{-12,-37,80}},
    {12.98f,-23,-5,1,1,6,3,{-62,-16,43},{-8,-65,74}},
    {13.4f,-12,6,-6,-4,6,2,{-63,-16,43},{14,-70,66}},
    {13.85f,-4,12,-9,-8,3,-1,{-72,-13,48},{68,-81,46}},
    {14.27f,3,2,-5,-6,-1,-3,{-76,-11,52},{100,-58,37}},
    {14.68f,7,-9,-2,-6,-5,-2,{-78,13,56},{76,-91,52}},
    {15.05f,0,-7,5,5,-3,0,{-64,27,59},{52,-75,64}},
    {15.46f,-5,-15,6,9,-2,1,{-57,31,62},{31,-12,62}},
    {15.92f,-10,-20,1,14,1,3,{-48,37,54},{29,22,48}},
    {16.25f,-9,-12,-3,9,3,2,{-37,24,52},{23,10,52}},
    {16.62f,-6,1,-7,-3,3,0,L,R},
    {17.6f,-4,0,-4,0,0,1,L,R}
};
constexpr Key breeze[]{
    {0,-4,0,-4,0,0,1,L,R},
    {.54f,21,49,-8,-6,7,4,{-4,1,50},{25,2,49}},
    {1.14f,58,78,0,-10,14,5,{6,-3,48},{32,0,49}},
    {1.8f,64,69,4,2,14,3,{4,-5,47},{30,1,49}},
    {2.26f,37,40,5,2,7,0,{-48,-46,54},{34,0,50}},
    {2.63f,5,8,6,4,-4,-3,{-64,-109,47},{33,-1,53}},
    {3.08f,-29,-40,-3,12,-12,-6,{-46,-122,53},{29,0,51}},
    {3.49f,-39,-52,-7,21,-11,-6,{-62,-72,61},{30,-4,51}},
    {3.94f,-22,-41,-5,14,-5,-3,{-96,-20,64},{31,-3,51}},
    {4.52f,0,9,3,3,3,4,{-63,36,32},{31,-3,51}},
    {5.08f,5,17,7,2,4,2,{-47,50,22},{34,0,50}},
    {5.8f,-4,0,-4,0,0,1,L,R}
};
constexpr Key chase[]{
    {0,-4,0,-4,0,0,1,L,R},
    {.46f,-10,-3,6,12,-4,-3,{-34,26,-11},{51,-93,66}},
    {.95f,-3,0,-1,0,-5,-2,{-31,37,-22},{56,-116,53}},
    {1.55f,-2,0,-2,1,-6,-3,{-32,38,-22},{54,-117,52}},
    {2.08f,10,35,-3,-6,0,0,{-40,40,-14},{91,-87,47}},
    {2.63f,18,54,-4,-17,8,5,{-46,42,-12},{140,-78,22}},
    {2.91f,21,60,-3,-17,8,4,{-49,43,-10},{137,-61,43}},
    {3.26f,22,51,-6,7,7,3,{-55,40,-5},{132,-46,42}},
    {3.68f,-3,-19,7,21,-2,-2,{-80,16,47},{93,-13,63}},
    {4.17f,-18,-9,4,10,-5,-4,{-112,4,29},{116,-26,26}},
    {4.69f,-4,4,1,1,0,0,{-93,21,22},{92,28,19}},
    {5.16f,9,23,-9,-5,4,1,{-66,44,14},{71,39,21}},
    {5.6f,39,62,-10,-19,13,5,{-78,-54,62},{86,-106,42}},
    {6.1f,58,76,0,-23,19,5,{-56,-126,53},{61,-157,51}},
    {6.56f,23,35,-5,-20,14,-1,{-115,-71,32},{117,-89,39}},
    {7.06f,-35,-60,1,-15,-8,-5,{-104,-56,77},{130,-56,6}},
    {7.8f,-81,-96,3,-10,-21,-4,{-76,-28,77},{62,-28,-57}},
    {8.47f,-85,-93,3,-6,-27,0,{-61,-9,75},{54,12,-47}},
    {9.14f,-51,-52,-3,-15,-24,-3,{-75,-34,93},{75,11,-39}},
    {9.76f,-30,-28,-7,-20,-10,-8,{-94,-111,73},{85,13,-12}},
    {10.22f,-12,-10,5,-5,-4,-3,{-95,-90,70},{77,22,12}},
    {10.82f,0,0,3,12,1,1,{-61,-17,64},{66,-8,54}},
    {11.46f,-4,-5,-3,18,0,0,{-51,-18,62},{53,-22,64}},
    {12.1f,1,0,-2,15,0,2,{-52,-12,65},{50,-12,64}},
    {12.7f,2,2,1,-3,3,1,{-25,25,51},{25,25,53}},
    {13.53f,-6,0,-4,2,3,0,{-13,36,42},{13,36,44}},
    {14.24f,-11,-1,-12,1,4,-3,{-13,36,42},{13,36,44}},
    {14.8f,-21,-9,-6,10,0,-4,{-35,32,58},{36,16,55}},
    {15.24f,-36,-26,1,10,-7,-3,{-62,-23,77},{53,-35,74}},
    {15.59f,-36,-31,3,15,-8,-3,{-51,-105,65},{54,-101,56}},
    {15.94f,-32,-26,-2,14,-6,-2,{-53,-124,49},{58,-106,50}},
    {16.42f,-15,-5,-7,0,1,1,{-99,-48,41},{70,-103,43}},
    {16.94f,-8,2,-5,-4,4,2,{-61,19,19},{55,-61,58}},
    {17.6f,-4,0,-4,0,0,1,L,R}
};
inline Track<Key> keys(float t,float b,float c) {
    return t>=0?Track<Key>(rain,t):b>=0?Track<Key>(breeze,b):Track<Key>(chase,c);
}
inline float actionWeight(float t,float b,float c){
    return t>=0?1-ramp(t,16.65f,17.6f):b>=0?window(b,0,.36f,5.14f,5.8f):window(c,0,.48f,16.86f,17.6f);
}
inline float step(float b,float c,int i) {
    return i?window(b,.12f,.79f,2.04f,2.68f)+window(c,5.21f,5.98f,6.33f,7.22f):
        window(b,.61f,1.3f,2.5f,3.21f)+window(c,6.57f,7.49f,9.05f,10.14f);
}
inline float plantTurn(float t,float b,float c,int i) {
    return (-152+76*ramp(t,i?10.46f:11.32f,i?11.46f:12.26f)+
          76*ramp(t,i?12.28f:13.14f,i?13.08f:13.99f))*(t>=0?1.f:0.f)
          +step(b,c,i)*(b>=0?56.f:i?48.f:-66.f);
}
inline float footTurn(const Rig& r,int i,float t,float b,float c){
    return (1-r.amount)*(plantTurn(t,b,c,i)-r.yaw-15-(i?30.f:0.f));
}
inline float lift(float t,float b,float c,int i) {
    float w=step(b,c,i),u=plantTurn(t,-1,-1,i)/76;
    return 4*w*(1-w)*17+11*std::abs(std::sin(3.14159265f*u));
}
inline void plant(const Rig& r,int i,float t,float b,float c,P& knee,P& ankle){
    float w=1-r.amount;
    if(w<=0)return;
    float d=i?1.f:-1.f;
    float stride=step(b,c,i),angle=plantTurn(t,b,c,i);
    P base{95,208,0},p{d*13.8f+10+d*stride*29,ankle.y-208+d*13.f,-d*7+stride*17};
    P target=Rotation(angle).yaw(p);
    if(c>=0 || b>=0)target.x=p.x;
    ankle=lerp(ankle,base+Rotation(-r.yaw).yaw(target),w);
    P hinge=lerp(P{d*14+(r.belt.x-399)/modelScale,knee.y-208,1},ankle-base,.47f);
    knee=lerp(knee,base+hinge+P{0,0,7+.85f*lift(t,b,c,i)},w);
}
inline Rig pose(const Frame& f,Rig r,float t,float b,float c) {
    if(t>=0 || b>=0 || c>=0){auto still=f;still.scene=Scene::Idle;r=solve(still);}
    float rest=1-r.amount;
    r.yaw+=9*rest;
    r.look+=rest*(1+1.1f*r.breath);
    r.tilt+=2.8f*rest;
    r.twist-=2*rest;
    r.chin.x+=4*rest;
    r.chin.y-=15*rest;
    r.belt.y-=15*rest;
    float k=actionWeight(t,b,c);
    if(k<=0)return r;
    auto now=keys(t,b,c),early=keys(t+.075f,b+.075f,c+.075f),late=keys(t-.14f,b-.14f,c-.14f);
    r.yaw=blend(r.yaw,now(&Key::turn),k);
    r.twist=blend(r.twist,now(&Key::lean),k);
    r.look=blend(r.look,early(&Key::gaze)-r.yaw,k);
    r.tilt=blend(r.tilt,early(&Key::tilt),k);
    r.nod=blend(r.nod,early(&Key::nod)/25,k);
    r.skirt+=k*(.14f*(late(&Key::turn)-now(&Key::turn))-.3f*r.twist);
    r.belt.x+=now(&Key::hip)*modelScale*k;
    r.belt.y+=k*(.29f*now(&Key::nod)+8*window(c,6.95f,7.5f,8.45f,9.24f));
    r.chin=mix(r.chin,r.belt+V{-14,-175+r.breath+6*r.nod}.turn(r.twist),k);
    for(int i=0;i<2;++i)r.leg[i].ankle.y-=lift(t,b,c,i)*modelScale*k;
    return r;
}
inline P waist(const Rig& r){return {95+(r.belt.x-399)/modelScale,208+(r.belt.y-453)/modelScale,0};}
inline P head(const Rig& r,P p){
    p=p*.908f;
    P neck{95+(r.chin.x-399)/modelScale,215+(r.chin.y-453)/modelScale,
           3-19*r.leanBack+r.gait.weight*r.gait.chest*1.1f};
    float pitch=-r.nod*(25-15*r.gait.weight);
    return neck+Rotation(r.look).yaw(Rotation(r.tilt).roll(Rotation(pitch).pitch(p)));
}
inline float flying(float c){return window(c,4.88f,5.53f,15.39f,15.99f);}
struct HatKey {float t; P center;float roll,pitch,spin;};
// Coordinates in the camera frame. The same rim is used by the hat
// surface and by the hand targets in the catch and the re-seating.
constexpr HatKey hatKeys[]{
    {4.86f,{95,41,3},14,9,0},{5.36f,{158,11,53},41,-23,40},
    {5.95f,{224,-29,39},15,-20,92},{6.54f,{198,-70,16},-12,22,162},
    {7.4f,{86,-88,0},-19,28,239},{8.21f,{-40,-48,32},-40,-6,322},
    {8.92f,{-80,31,30},-40,-51,369},{9.47f,{-49,6,74},-37,-46,383},
    {9.93f,{-2,37,84},-21,-43,404},{10.33f,{-12,96,81},-43,-55,414},
    {10.97f,{88,204,89},-8,-69,450},{11.65f,{91,216,79},2,-71,456},
    {12.2f,{92,225,72},0,-74,487},{12.87f,{97,292,55},2,-81,494},
    {13.7f,{96,303,51},-5,-87,492},{14.44f,{92,301,52},-6,-87,492},
    {15.04f,{43,211,85},-35,-72,437},{15.44f,{41,103,96},-25,-35,383},
    {15.74f,{55,45,35},-9,6,342},{16.03f,{66,43,14},7,13,341}
};
struct Hat {
    P center,x,y,z;
    P at(P p) const {return center+x*p.x+y*p.y+z*p.z;}
};
inline float brimLift(float radius,float x,float z) {
    return (radius-38)*(.018f-.021f*z+.063f*x*x+.25f*smooth((-x-.56f)/.44f));
}
struct Blossom { P p,n; float radius; };
// Positions relative to the tilted crown. Share the outer petals with
// the parasol clearance calculation and the motion checks.
constexpr Blossom hatFlowers[]{
    {{22,-8.5f,55},{.27f,-.29f,.94f},12.3f},
    {{41,-6.5f,53.5f},{.44f,-.27f,.87f},18.9f},
    {{50,-6,17},{.84f,-.48f,.52f},10.2f},
    {{63,11.7f,45},{.33f,-.25f,.94f},14.9f},
    {{-47,-3,-22},{-.65f,-.73f,.13f},11.9f},
    {{-44,-6,-25},{-.63f,-.73f,-.39f},10.6f},
    {{-52,-3,-31},{-.46f,-.89f,-.02f},15.2f},
    {{-37,-7,-33},{-.68f,-.63f,-.55f},8.4f}
};
inline Hat hat(const Rig& r,float c) {
    float k=flying(c);
    Track<HatKey> a(hatKeys,c);
    Rotation pitch(a(&HatKey::pitch)),roll(a(&HatKey::roll)),spin(a(&HatKey::spin)),unturn(-r.yaw);
    auto at=[&](P p){
        P worn=head(r,P{-2,-66,-3}+Rotation(18).roll(Rotation(16).pitch(p)));
        P loose=P{95,0,0}+unturn.yaw(a(&HatKey::center)-P{95,0,0}+roll.roll(pitch.pitch(spin.yaw(p))));
        return lerp(worn,loose,k);
    };
    P o=at({});
    P x=(at({1,0,0})-o).normal(),z=x.cross(at({0,1,0})-o).normal();
    return {o,x,z.cross(x),z};
}
// Keep the shaft on the outside of the left shoulder. Open the
// canopy behind the brim and swing it to the front around the left
// edge of the hat before folding. All coordinates are in the body frame.
struct Parasol {
    P axis;
    float spin,open,radius,drop,length,scale;
};
inline Parasol parasol(const Rig& r,P grip,float t) {
    struct Rod {float t; P axis;float spin;};
    constexpr Rod rod[]{
        {8.7f,{.48f,-.74f,.50f},-61},{9.5f,{.51f,-.72f,.53f},-57},
        {10.6f,{.56f,-.73f,.41f},-49},{11.6f,{.65f,-.72f,.25f},-33},
        {12.1f,{.68f,-.73f,-.05f},-12},{12.88f,{.65f,-.68f,-.43f},6},
        {13.74f,{.51f,-.67f,-.57f},9},{14.18f,{.19f,-.76f,-.66f},39},
        {14.52f,{-.21f,-.94f,-.32f},76},{14.74f,{-.13f,-.96f,.23f},102},
        {15.04f,{.26f,-.64f,.77f},147},{15.31f,{.61f,-.43f,.73f},169},
        {15.61f,{.77f,.09f,.63f},189},{16.15f,{.52f,.81f,.27f},207}
    };
    Track<Rod> track(rod,t);
    P axis=Rotation(-r.yaw).yaw(track(&Rod::axis).normal());
    float open=1-ramp(t,14.98f,15.55f),radius=16+137*open;
    float drop=std::sqrt(157*157-radius*radius);
    float length=224+50*window(t,11.53f,12.88f,13.47f,14.45f);
    // The apex moves just enough to clear the support plane of the
    // crown, even when she ducks under the revolving canopy.
    auto cap=hat(r,-1);
    float d=axis.dot(cap.y);
    float edge=axis.dot(cap.center-grip)+73*std::sqrt(std::max(0.f,1-d*d))+std::max(0.f,14*d);
    float top=axis.dot(cap.center-cap.y*23-grip)+44;
    // The flowers project past the brim just as the ribs start to fold.
    float support=std::max(edge,top);
    for(const auto& f:hatFlowers)
        support=std::max(support,axis.dot(cap.at(f.p)-grip)+1.1f*f.radius);
    float rise=support+drop+8-length;
    length+=.5f*(rise+std::sqrt(rise*rise+36))*window(t,8.5f,8.8f,15.17f,15.41f);
    return {axis,track(&Rod::spin)*.01745329252f+3.66f,open,radius,drop,length,1-ramp(t,15.59f,16.17f)};
}
inline float purse(float t,float c) {
    return (t<0?1:ramp(t,15.88f,16.36f))*(1-window(c,0,.55f,16.94f,17.6f));
}
inline void arms(const Rig& r,int i,float t,float b,float c,float clock,P& shoulder,P& elbow,P& wrist,P& fingers) {
    float rest=1-r.amount,d=i?1.f:-1.f;
    if(r.gait.weight>0){
        float w=r.gait.weight;
        elbow.x+=d*7*w; wrist.x+=d*11*w; fingers.x+=d*11*w;
    }
    if(rest<=0)return;
    P belt=waist(r);
    P start=belt+Rotation(r.twist).roll({d*28-4,-70+r.breath/modelScale,3});
    float k=actionWeight(t,b,c);
    P palm=belt+P{12*d-3,1+r.breath*.58f+1.1f*std::sin(.96f*clock),53};
    auto key=keys(t,b,c);
    palm=lerp(palm,belt+key(i?&Key::right:&Key::left),k);
    if(!i && t>=0){
        float carry=window(t,8.65f,10.28f,14.05f,14.82f);
        palm.x-=12*carry+20*window(t,13.94f,14.56f,14.89f,15.24f);
        palm.z-=45*carry;
    }
    float touch=i?window(c,.46f,.88f,1.64f,2.05f):window(b,2.34f,2.67f,3.08f,3.45f);
    touch+=i?window(c,15.28f,15.74f,16.36f,16.75f):window(c,15.21f,15.69f,15.96f,16.37f);
    if(touch>0)palm=lerp(palm,hat(r,c).at({d*46,7,54+(i?10.f:0.f)}),touch);
    float catchWeight=i?window(c,10.43f,11.16f,14.9f,15.55f):window(c,9.35f,9.8f,15.03f,15.46f);
    if(catchWeight>0){
        auto brim=hat(r,c);
        auto right=Rotation(-r.yaw).yaw({d,0,0});
        P up={0,-1,0};
        float close=window(c,12.09f,12.92f,14.63f,15.3f);
        P reach=lerp(right*.87f+up*.5f,right*.23f+up*.97f,close);
        reach=lerp(up*(-1)+right*(-.55f),reach,ramp(c,9.95f,10.79f));
        P edge=(reach-brim.y*reach.dot(brim.y)).normal();
        palm=lerp(palm,brim.center+edge*68-brim.y*4,catchWeight);
    }
    float low=ramp(palm.y-belt.y,-14,34);
    float high=ramp(start.y-palm.y,-2,51);
    float open=i?window(t,9.18f,9.76f,12.8f,13.55f):0;
    P direction=lerp({-.92f*d,.39f,.18f},{.12f*d,1,.2f},low);
    direction=lerp(direction,{.3f*d,-1,.09f},high);
    direction=lerp(direction,{-.2f,-.48f,1},open);
    direction=lerp(direction,{-d*.69f,-1,-.19f},touch);
    direction=lerp(direction,{-d*.6f,.84f,.18f},catchWeight);
    if(i && t>=0)direction=lerp(direction,{.84f,-.65f,.18f},window(t,13.45f,14,14.53f,14.92f));
    if(!i && t>=0)direction=lerp(direction,{.6f,-.5f,.76f},1-ramp(t,15.65f,16.27f));
    P hand=direction.normal()*24;
    P v=palm-hand*.745f-start;
    float length=v.length(),gap=111-length;
    float dist=std::max(12.f,111-.5f*(gap+std::sqrt(gap*gap+20)));
    P axis=v.normal(),pole{d*(.46f+.39f*high),.92f,-.77f};
    if(i && touch>0)pole=lerp(pole,{.28f,1,.15f},touch);
    P plane=(pole-axis*axis.dot(pole)).normal();
    float along=.5f*dist+(58*58-56*56)/(2*dist);
    P joint=start+axis*along+plane*std::sqrt(std::max(0.f,58*58-along*along));
    P goal=start+axis*dist;
    shoulder=lerp(shoulder,start,rest);
    elbow=lerp(elbow,joint,rest);
    wrist=lerp(wrist,goal,rest);
    fingers=lerp(fingers,goal+hand,rest);
}
} // namespace garden::drizzle
