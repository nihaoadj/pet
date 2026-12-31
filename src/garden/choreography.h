#pragma once
#include "animation.h"

namespace garden::actions {
// Screen-space landmarks in portrait units. X is distance from the
// centerline toward the outside of the arm, Y is measured from the top.
// Elbow/wrist/fingertip positions encode foreshortening as well as angles.
struct Reach {float ex,ey,wx,wy,fx,fy;};
constexpr Reach
    caseHand {59,431, 94,497,108,561},
    freeHand {79,434, 98,511,127,572},
    atChest  { 53,423, 17,355,  1,289},
    loose { 76,420,108,520,116,578},
    offer {100,405,168,475,218,492},
    shrug { 92,411,165,463,217,445},
    fold  { 80,407, 35,346,  4,312},
    clasp {104,390, 51,380,  2,376},
    lips  { 62,391, 24,309, 11,259},
    cheek { 78,389, 68,298, 57,244},
    kiss  { 82,337, 93,288,136,273},
    reach {120,334,171,300,220,286},
    wide  {158,336,258,370,312,387},
    side  {165,309,266,311,319,293},
    down  {133,387,195,460,212,518},
    lift  {156,260,225,190,261,146},
    up    {139,230,144,131,136, 75},
    high  {120,229,106,129, 74, 80},
    ear   {144,310,114,218, 76,180},
    shade {137,316,108,228, 54,191},
    chin  { 52,422,  6,335,-10,282},
    hip   {134,392, 81,462, 53,495},
    tuck  { 82,417, 28,430,-27,413},
    point { 66,356, 83,310, 88,290},
    draw  { 83,395, 61,334, 74,286},
    front { 71,368, 79,409, 87,441},
    lantern{137,378,223,399,272,403},
    drape {115,401,173,467,184,522},
    touch { 73,426, 38,402,  5,399},
    photo {126,370,125,282,103,229},
    chin2 { 72,407, 51,339,  9,315},
    greet {103,348, 88,273, 44,249},
    heart {100,397, 57,342,  1,338},
    hat   {139,306,115,211,106,153};

struct Foot {float dx=0,rise=0,angle=0;};
constexpr Foot stepIn{27,0,0},closeIn{-23,0,0},toe{-26,16,-14},kick{-54,88,-25},back{48,87,24};
struct Key {
    float time;
    Reach left,right;
    float hipX=0,hipY=0,lean=0,head=0,pitch=0,skirt=0;
    Foot l{},r{};
};
// Shape-preserving cubic Hermite interpolation. At a key, each joint
// carries its velocity through the pose unless it actually changes direction.
struct Curve {
    float before,span,after,k;
    static float speed(float p,float q,float left,float right) {
        if(left<=0 || right<=0 || p*q<=0)return 0;
        float v=p/left,w=q/right;
        return 3*(left+right)*v*w/((left+2*right)*w+(right+2*left)*v);
    }
    float operator()(float prev,float a,float b,float next) const {
        float v=speed(a-prev,b-a,before,span),w=speed(b-a,next-b,span,after);
        return a+(b-a)*k*k*(3-2*k)+span*k*(1-k)*((1-k)*v-k*w);
    }
    Reach operator()(Reach p,Reach a,Reach b,Reach n) const {
        auto f=[&](float Reach::*m){return (*this)(p.*m,a.*m,b.*m,n.*m);};
        return {f(&Reach::ex),f(&Reach::ey),f(&Reach::wx),f(&Reach::wy),f(&Reach::fx),f(&Reach::fy)};
    }
    Foot operator()(Foot p,Foot a,Foot b,Foot n) const {
        return {(*this)(p.dx,a.dx,b.dx,n.dx),(*this)(p.rise,a.rise,b.rise,n.rise),
                (*this)(p.angle,a.angle,b.angle,n.angle)};
    }
};
template<size_t N> Key sample(const Key (&track)[N], float seconds) {
    static_assert(N>=2);
    size_t j=1;
    while(j+1<N&&seconds>track[j].time)++j;
    auto& a=track[j-1];auto& b=track[j];
    auto& p=track[j>1?j-2:0];auto& n=track[j+1<N?j+1:j];
    float k=std::clamp((seconds-a.time)/(b.time-a.time),0.f,1.f);
    Curve curve{a.time-p.time,b.time-a.time,n.time-b.time,k};
    auto f=[&](auto m){return curve(p.*m,a.*m,b.*m,n.*m);};
    return {seconds,f(&Key::left),f(&Key::right),f(&Key::hipX),f(&Key::hipY),f(&Key::lean),
        f(&Key::head),f(&Key::pitch),f(&Key::skirt),f(&Key::l),f(&Key::r)};
}

// Timings and asymmetries traced from the user's first clip. These are
// projected poses of the green-apron model, independent of render rate.
inline bool pose(Scene scene,float a,Key& out) {
    constexpr Key start{0,caseHand,freeHand};
    switch(scene) {
    case Scene::Lookout: {
        // Character guide, 4.5–11.6 s. Wipe with the rolled sleeve, touch
        // the cheek, look left then right, and lower the hand past the bib.
        constexpr Reach sweep{104,367,5,362,-53,349},wipe{93,329,7,282,-44,259},
            temple{105,336,70,242,20,226},face{94,357,63,276,26,232},
            cheekSide{94,369,69,284,43,236},collar{104,365,29,319,-24,312},
            caseBack{63,407,103,459,111,506},caseIn{56,425,63,504,58,558};
        constexpr Foot cross{21,1,-12};
        constexpr Key keys[]{start,
            {.42f,caseHand,loose,6,1,2,-2,.03f,1,cross},
            {.84f,caseHand,sweep,14,6,-7,-15,.15f,3,cross},
            {1.32f,caseIn,wipe,13,16,-6,-8,1.30f,1,cross},
            {1.61f,caseIn,temple,8,13,-8,-12,.88f,-3,cross},
            {2.12f,caseHand,face,13,4,-4,-11,.11f,3,cross},
            {2.54f,caseBack,cheekSide,15,-4,4,2,-.14f,2,cross},
            {3.07f,caseBack,face,12,-4,6,6,-.15f,4,cross},
            {3.51f,caseBack,cheekSide,9,-1,2,4,-.16f,0,cross},
            {4.12f,caseBack,cheekSide,7,1,0,3,-.05f,1,cross},
            {4.61f,caseIn,face,4,0,-2,-1,-.06f,1,cross},
            {5.06f,caseIn,face,6,-3,-3,-5,-.21f,-3,cross},
            {5.52f,caseHand,collar,9,1,1,-5,.01f,-2,cross},
            {5.99f,caseHand,sweep,11,3,5,8,.10f,2,cross},
            {6.39f,caseHand,touch,11,2,3,-10,.08f,2,cross},
            {6.72f,caseHand,loose,7,0,3,-5,.01f,1},
            {7.1f,caseHand,freeHand}};
        out=sample(keys,a);return true;}
    case Scene::Nod: { // 5.2 s, palms together near one cheek
        constexpr Key keys[]{start,{.41f,heart,cheek,15,0,6,12,.18f,3,toe},
            {.63f,fold,shrug,26,2,2,6,.39f,-5,toe},
            {.83f,heart,cheek,28,-6,7,14,.2f,1,toe},
            {1.25f,fold,cheek,18,0,4,9,.34f,4,toe},{1.9f,caseHand,freeHand}};
        out=sample(keys,a);return true;}
    case Scene::Puzzled: { // 6.25 s
        constexpr Key keys[]{start,{.36f,loose,loose,1,19,3,-6,.37f,4},
            {.78f,shrug,shrug,-9,31,-1,-14,.19f,-1},
            {1.28f,offer,shrug,-6,25,4,8,.28f,4},{1.95f,caseHand,freeHand}};
        out=sample(keys,a);return true;}
    case Scene::Forward: { // 7.3 s, two short pushes toward the camera
        constexpr Key keys[]{start,{.41f,draw,draw,0,26,-2,-4,.64f,-4},
            {.73f,point,point,-12,39,-6,-6,.78f,4},
            {1.01f,draw,draw,-9,31,-4,-4,.51f,-5},
            {1.34f,point,point,-15,39,-8,-6,.75f,5},
            {1.86f,front,front,3,16,-3,-6,.4f,-2},{2.3f,caseHand,freeHand}};
        out=sample(keys,a);return true;}
    case Scene::Beckon: { // 8.9 s
        constexpr Key keys[]{start,{.36f,offer,offer,0,26,3,5,.48f},
            {.7f,shrug,shrug,6,39,4,5,.77f,-4},{1.02f,front,front,1,33,2,5,.45f},
            {1.32f,shrug,shrug,2,46,3,4,.67f,4},{1.68f,front,front},{2.16f,caseHand,freeHand}};
        out=sample(keys,a);return true;}
    case Scene::Kiss: { // 9.94–12.83 s, cover lips, rise on one foot, open
        constexpr Key keys[]{start,{.34f,loose,loose,-5,4,-3,-3,.05f,-2},
            {.85f,lips,lips,-11,13,-7,-12,.35f,8,stepIn,closeIn},
            {1.32f,lips,lips,-16,20,0,7,.53f,12,stepIn,closeIn},
            {1.78f,kiss,reach,17,0,5,2,-.2f,7,{23,62,-13},closeIn},
            {2.19f,kiss,reach,26,-8,5,7,-.46f,2,{43,99,-7},closeIn},
            {2.65f,cheek,reach,24,-2,3,9,-.25f,-4,{38,86,-6},closeIn},
            {3.14f,loose,offer,-5,8,-4,-5,.05f,-7},{3.6f,caseHand,freeHand}};
        out=sample(keys,a);return true;}
    case Scene::Call: { // 13.28–15.50 s
        constexpr Key keys[]{start,{.32f,hip,loose,-11,21,-4,-6,.23f},
            {.61f,lift,down,33,0,13,10,-.11f,3,{7,13,-7},{-10,38,12}},
            {1.05f,cheek,ear,38,12,6,9,.09f,-11,kick,closeIn},
            {1.47f,up,high,7,0,4,12,-.22f,8,stepIn,closeIn},
            {1.95f,high,up,-18,3,-5,-9,.06f,11,{},back},
            {2.34f,up,ear,23,0,7,9,-.15f,-9,kick,closeIn},
            {2.75f,loose,loose,0,9,-4,2,.1f},{3.1f,caseHand,freeHand}};
        out=sample(keys,a);return true;}
    case Scene::Mourn: { // 16.9–20.6 s
        constexpr Key keys[]{start,{.55f,fold,fold,0,0,0,-2,-.22f,3,stepIn,closeIn},
            {1.36f,atChest,atChest,0,3,0,2,.14f,0,stepIn,closeIn},
            {2.35f,heart,heart,0,6,-2,-1,.55f,-1,stepIn,closeIn},
            {3.55f,clasp,clasp,0,11,-1,-3,.85f,0,stepIn,closeIn},
            {4.21f,clasp,clasp,0,12,0,-1,.93f,1,stepIn,closeIn},{4.9f,caseHand,freeHand}};
        out=sample(keys,a);return true;}
    case Scene::Cheer: { // 21.25–24.15 s
        constexpr Key keys[]{start,{.36f,wide,wide,2,0,0,-10,-.16f,1},
            {.76f,fold,fold,8,37,5,9,.35f,-4},
            {1.23f,lift,side,-32,0,-15,-14,-.24f,11,{},back},
            {1.61f,wide,wide,-23,-3,-5,-8,-.36f,10,{},back},
            {2.12f,shrug,hip,-9,24,-7,-6,.64f,-9},
            {2.52f,fold,fold,2,2,-4,-7,.05f,9},{3.12f,caseHand,freeHand}};
        out=sample(keys,a);return true;}
    case Scene::Photo: {
        constexpr Key keys[]{start,{.64f,hip,photo,26,6,-4,12,-.09f,-9,toe},
            {1.3f,hip,photo,29,3,-5,7,.06f,-5,toe},
            {1.75f,offer,draw,13,0,-3,-3,.16f,6},{2.35f,caseHand,freeHand}};
        out=sample(keys,a);return true;}
    case Scene::Jump: { // 38.63–40.25 s
        constexpr Key keys[]{start,{.22f,loose,front,-14,32,-7,-4,.38f,3},
            {.5f,lift,draw,12,0,7,11,-.14f,5,{6,38,-14},back},
            {.65f,up,draw,6,2,6,8,-.15f,-3,{4,54,-21},{17,65,23}},
            {.85f,wide,front,0,4,-3,-6,.17f,-6,toe},{1.04f,caseHand,freeHand}};
        out=sample(keys,a);return true;}
    case Scene::Think: { // 41.33 s
        constexpr Key keys[]{start,{.55f,tuck,hip,-25,8,1,-6,.23f,6,{},closeIn},
            {1.1f,chin,tuck,-23,1,5,10,.25f,3,{},closeIn},
            {1.81f,chin,tuck,-24,2,4,4,.13f,4,{},closeIn},
            {2.38f,chin,tuck,-17,5,-2,-10,.26f,6,{},closeIn},
            {2.99f,touch,loose,0,5,3,-4,.22f,-4},{3.4f,caseHand,freeHand}};
        out=sample(keys,a);return true;}
    case Scene::Shy: { // 60.60 s, fidget, then scratch the side of the hat
        constexpr Key keys[]{start,{.5f,touch,touch,19,8,5,10,.65f,7,stepIn},
            {.84f,clasp,touch,21,7,4,9,.81f,6,stepIn},{1.13f,touch,clasp,21,8,4,10,.82f,6,stepIn},
            {1.49f,clasp,touch,22,7,5,11,.77f,6,stepIn},{1.97f,ear,shrug,-6,0,3,15,.07f,4},
            {2.25f,shade,offer,-5,1,3,12,.16f,2},{2.53f,ear,shrug,-5,0,2,14,.04f,1},
            {2.87f,front,loose},{3.3f,caseHand,freeHand}};
        out=sample(keys,a);return true;}
    case Scene::Bow: { // 68.78 s
        constexpr Key keys[]{start,{.56f,offer,offer,0,0,-1,-3,-.12f,1},
            {1.07f,heart,heart,22,0,0,0,.11f,6,stepIn,closeIn},
            {1.65f,clasp,clasp,22,41,-1,3,1.36f,4,stepIn,closeIn},
            {2.25f,clasp,clasp,21,42,0,1,1.41f,2,stepIn,closeIn},
            {2.91f,heart,heart,12,3,1,3,.14f,0,stepIn,closeIn},{3.5f,caseHand,freeHand}};
        out=sample(keys,a);return true;}
    case Scene::Dance: { // 76.10–82.18 s
        constexpr Key keys[]{start,{.53f,wide,side,-15,1,-6,-9,-.13f,8,{},back},
            {1.02f,shade,shade,-5,7,1,-6,.53f,10,toe},
            {1.54f,wide,lift,11,0,13,19,-.09f,11,kick},
            {2.03f,hip,tuck,7,18,-1,-5,.15f,-12,stepIn,closeIn},
            {2.52f,fold,fold,19,0,4,11,.17f,2,stepIn,closeIn},
            {3.01f,cheek,cheek,11,16,-3,-9,.36f,7,stepIn,closeIn},
            {3.58f,down,hip,-12,1,6,7,.06f,-6,{},back},
            {4.1f,hip,draw,-13,23,-9,-14,.55f,10,toe},
            {4.69f,wide,lift,1,0,-14,17,-.16f,11,kick},
            {5.18f,down,offer,-9,9,-9,-16,.1f,-5,toe},{5.6f,caseHand,freeHand}};
        out=sample(keys,a);return true;}
    case Scene::Lantern: { // 83.06–86.00 s
        constexpr Key keys[]{start,{.58f,loose,loose,7,5,1,-8,.48f,-3},
            {1.15f,offer,down,0,5,2,-1,.29f,4},{1.83f,front,offer,0,0,7,12,.09f,5},
            {2.57f,front,loose,0,0,-1,-5,.32f,1},{3.33f,lantern,offer,4,4,-4,-13,.26f,-8},
            {3.9f,lantern,offer,4,0,-6,-10,.31f,-3},{4.6f,loose,loose,0,7,-2,-5,.22f,2},
            {5.1f,caseHand,freeHand}};
        out=sample(keys,a);return true;}
    default:return false;
    }
}
}
