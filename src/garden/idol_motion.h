#pragma once
#include "model.h"

namespace garden::concert {
// All tracks are relative to the first visible frame of their shot. A
// monotone Hermite curve carries velocity through a key, but never beyond
// the measured extremes (in particular at toe contact and raised wrists).
template<size_t N> struct Key {float at;std::array<float,N> v;};
template<size_t N,size_t M>
inline auto sample(const Key<N> (&track)[M],float time) {
    size_t j=1;
    while(j+1<M && time>track[j].at)++j;
    auto& a=track[j-1];auto& b=track[j];
    float dt=b.at-a.at,u=std::clamp((time-a.at)/dt,0.f,1.f);
    auto out=a.v;
    for(size_t i=0;i<N;++i) {
        auto slope=[&](size_t k) {
            return (track[k].v[i]-track[k-1].v[i])/(track[k].at-track[k-1].at);
        };
        auto tangent=[&](size_t k){
            if(k==0 || k+1==M)return 0.f;
            float l=slope(k),r=slope(k+1);
            return l*r<=0?0.f:2*l*r/(l+r);
        };
        out[i]=blend(a.v[i],b.v[i],smooth(u))+dt*u*(1-u)*((1-u)*tangent(j-1)-u*tangent(j));
    }
    return out;
}
inline float window(float t,float a,float b,float c,float d) {
    return smooth((t-a)/(b-a))*smooth((d-t)/(d-c));
}
inline float weight(bool flower,float t) {
    return flower?window(t,0,.81f,17.29f,19.2f):smooth((13.6f-t)/1.17f);
}
inline float zoom(bool flower,float t) {
    if(flower)return 1-.18f*window(t,0,1.9f,16.93f,19.2f)
                        -.18f*window(t,6.6f,8.1f,13.21f,14.45f);
    return 1-.09f*window(t,0,.65f,12.75f,13.6f)-.20f*window(t,3.28f,3.93f,4.45f,5.62f);
}

// Yaw (unwrapped), shoulder roll, head roll, gaze relative to torso,
// nod, hip shift and lift. Source 3.20–16.00. The camera cuts overhead
// at 6.7 s. Pull back here instead, keeping the feet on the same stage.
inline constexpr Key<7> stage[]{
    {0,     { -8,  0, -4,  8,-.10f,  0, 0}},
    {.53f,  {  7,  4,  7, -7, .03f, -5, 4}},
    {.94f,  { 30,  2,  1, -8, .08f, -9, 0}},
    {1.28f, { 57, -6, -6,-21,-.05f,  8, 5}},
    {1.76f, { 22, -3,  4,-17, .03f, 12, 0}},
    {2.12f, {-23,  5,  9, 17, .15f,  4, 6}},
    {2.49f, {-32, -2, -6, 12, .09f,-13, 1}},
    {2.93f, {  5,  1,  3, -6,-.04f, -6, 3}},
    {3.41f, {  8, -4, -7, -4, .13f,  2, 0}},
    {4.04f, {-12, -6, -3,  8, .36f,  5, 3}},
    {4.59f, { -4,  3,  9,  7, .12f,  1, 6}},
    {4.96f, { 12,  7, 14, -7,-.14f, -6,10}},
    {5.56f, { -9,  1, -5, 10,-.21f,  2, 4}},
    {6.02f, {  1, -2, -1,  4, .01f,  0, 0}},
    {6.65f, {-11,  4,  6,  4, .04f, -5, 5}},
    {7.16f, {-24, 11, 15, -7,-.09f,-12, 8}},
    {7.72f, { -5,  5, -6,-11, .06f,  2, 0}},
    {8.01f, { 38, -4,-11, 18, .17f,  8, 5}},
    {8.35f, {181,  2,  6, 26, .04f,  0,10}},
    {8.73f, {339,  5,  9, 13,-.04f, -9, 5}},
    {9.01f, {352, -7, -5,  4, .02f, -3, 0}},
    {9.58f, {378,-14,-17,  8,-.32f,  9, 4}},
    {10.43f,{385,-11,-14,  5,-.24f, 12, 4}},
    {11.08f,{373, -7, -5,-10,-.09f,  4, 3}},
    {11.59f,{358, -2,  6, -4, .04f, -2, 0}},
    {12.47f,{351,  4, 10,  9,-.04f, -8, 0}},
    {13.6f, {347,  3, -2, 13,    0,  7, 0}}
};
// Source 19.70–38.90. Bridge the empty forest cut with a continuous
// descent to the branch. The last shot looks down into the flower.
inline constexpr Key<7> garden[]{
    {0,    {-13,  3, -2, 14,    0,  7,  0}},
    {1.3f, {-39,  4, 10, 14,-.03f,  0, 22}},
    {2.7f, {-61, -6, -3,  8, .07f, -9, 38}},
    {3.6f, {-27,-11,-13,-13,-.23f, -8, 59}},
    {4.45f,{ 28,  7, 11, -9,-.15f,  8, 63}},
    {5.68f,{ 12,  4,  8, -7, .25f, -2, 14}},
    {6.4f, {  4,  2, -3, -6, .12f,  0,  1}},
    {7.21f,{ 26, -4, -9, -8,-.05f,  9,  5}},
    {7.9f, {  4,  3,  8, -5, .12f,  4,  0}},
    {8.55f,{-17, 11, 16, 15,-.15f, 16, 10}},
    {9.3f, { -3, -5, -8, -4, .03f,  1,  1}},
    {10.1f,{-54,-12, -9, -9,-.12f,-15,  9}},
    {11.1f,{-24, -6,  6, 15, .08f,  0,  3}},
    {12.3f,{  9,  2,  9, -6,-.24f,  8, 22}},
    {13.1f,{ 20,  6,  3, -8, .18f,  6, 10}},
    {13.6f,{  1,  4, -4,  4,-.14f,  3, 38}},
    {14.55f,{-7,-15,-19, 10,-.16f, -6, 12}},
    {15.5f,{-14,-29,-32,  4, .04f,  0, -7}},
    {16.4f,{-10,-33,-36,  9,-.08f,  4,-12}},
    {17.3f,{-14,-31,-32,  5,-.04f,  1, -8}},
    {18.44f,{-6, -8, -5, 10, .12f,  1,  7}},
    {19.2f,{-13,  3, -2, 14,    0,  7,  0}}
};
inline Rig pose(const Frame& f,bool flower,float t) {
    Frame rest=f;rest.scene=Scene::Idle;
    Rig r=solve(rest);
    float w=weight(flower,t);
    if(w<=0)return r;
    auto [yaw,roll,tilt,look,nod,x,lift]=flower?sample(garden,t):sample(stage,t);
    float lag=flower?sample(garden,t-.13f)[1]:sample(stage,t-.13f)[1];
    float turn=flower?0:window(t,7.91f,8.47f,8.56f,9.21f);
    r.yaw+=std::remainder(yaw-r.yaw,360.f)*w;
    // Keep the support heel on the branch as the free leg sweeps.
    if(flower)lift*=1-window(t,5.67f,6.4f,12.4f,13.2f);
    r.belt=mix(r.belt,{399+x,453-lift},w);
    r.twist=blend(r.twist,roll,w);
    r.skirt=blend(r.skirt,.81f*lag+8*turn,w);
    r.tilt=blend(r.tilt,tilt+3,w);
    r.look=blend(r.look,look-14.4f,w);
    r.nod=blend(r.nod,nod,w);
    r.caseScale=1-w;
    r.breath*=1-.7f*w;
    auto upper=[&](V p){return r.belt+(p-V{399,453}).turn(r.twist)+V{0,r.breath};};
    r.chin=upper({381,278})+V{0,6*r.nod};
    for(int i=0;i<2;++i)r.arm[i].shoulder=upper(home[i].shoulder)-V{8,0};
    return r;
}

// For each arm, angle out from the vertical and forward swing of the
// humerus, then the same pair for the forearm, and flexion of the hand.
// The source alternates extended palms, hands on hips and a solo flourish.
inline constexpr Key<10> gestures[]{
    {0,     {83,  3, 93,  9, 16,    81,  5, 90,  7, 16}},
    {.37f,  {61, -5, 74, 14, 20,    64, -5, 70, 12, 22}},
    {.66f,  {65,  6, 77, 13,-19,    62,  9, 74,  8,-17}},
    {1.22f, {23,-15, 34, -4, -9,    21, 14,  2, 49,-26}},
    {1.72f, {31, -9,-34, 31,-18,    32, -7,-38, 19,-16}},
    {2.45f, {37, -6,-51, 34,-27,    35,-12,-53, 21,-30}},
    {3.38f, {25, -8,-31, 47, -8,    27,  2,-38, 32,-12}},
    {3.93f, {24, 17,-99, 58,-32,    31, 19,-96, 46,-31}},
    {4.32f, {74, 24,136, 47, 28,    69, 27,142, 41, 21}},
    {4.78f, {141, 3,165,  7,-52,   134, -4,158,  4,-47}},
    {5.12f, {117, 7,148, 10,-43,   116,  8,138,  7,-45}},
    {5.51f, {76,  1,113, 19,-28,    73,  5,111, 12,-29}},
    {5.86f, {62, -5, 86,  7, 22,    60,  5, 86, 10, 19}},
    {6.43f, {48,  4, 61, 14,-23,    56, -3, 71, 12,-19}},
    {6.82f, {108,23,137, 25, 32,    58, -7, 65, -8,-12}},
    {7.19f, {158, 1,174,  3,-59,    65,-12, 75,  1,-14}},
    {7.59f, {133,17,177, 14,-27,    72, -5, 84,  1,  9}},
    {7.95f, {71, 29,128, 43, 22,    45,  6, 59,  7,-12}},
    {8.33f, {51,-19, 67,  2,-16,    52, 19, 78, 19,  9}},
    {8.79f, {32,  4, 65, 17,-32,    61,  9, 97, 24, 29}},
    {9.26f, {65,-13, 88, -4,-13,    98, 21,129, 12, 15}},
    {9.8f,  {72, -5, 87,  1,-11,   137,  1,132,  5, 16}},
    {10.6f, {75, -8, 91,  2,-19,   133,  5,141,  1, 18}},
    {11.2f, {70, -2, 78, 12,-15,    86, 12,123, 18, 26}},
    {11.7f, {86,  3, 91,  3, -9,    48, -6, 62,  4,-21}},
    {12.5f, {89,  2, 97,  6, 10,    51, -4, 62,  1,-12}},
    {13.17f,{34,  7,126, 20,-13,    26,  3, 38, 12, 16}}
};
inline constexpr Key<10> petals[]{
    {0,     {29,  7,133, 23,-23,    17,  4, 38,  8, 14}},
    {1.35f, {38,  4,108, 27, 16,    32,  4,-43, 35, -9}},
    {2.67f, {45,  6, 98, 38, 13,    21, 12,-62, 41,-26}},
    {3.7f,  {98, -5,119,  4,-29,    65,  6,107, 21, 26}},
    {5.2f,  {49, -7, 72,-12, -6,    51,-12, 78,  2,  5}},
    {6.13f, {27,  6, 34, 16,-14,    32, -7, 57, -7,-21}},
    {7.16f, {38,-13, 52, -2,-14,    48, 14, 99, 27, 31}},
    {7.98f, {56,  5, 68,  8,-17,    67, -9, 71,  2,-22}},
    {8.59f, {82, 11,101,  8, 17,    52,-13, 77,-11,-13}},
    {9.66f, {62, -7, 86, 12,  7,    94, 11,113, 14,-21}},
    {10.4f, {46, 13, 91, 32, 16,    69,-12, 92,-18,-10}},
    {11.3f, {91,  6,100,  6,-25,    76,  9,103,  9,-32}},
    {12.26f,{121, 6,143,  5,-26,    53, -9, 71,  4,-16}},
    {13.35f,{37, 18,-84, 47,-49,    28, 23,-74, 33,-38}},
    {14.12f,{67,  7, 89, 17,-14,    92,  9,115, 11,  9}},
    {14.96f,{61,  8, 94,  7, -9,    58, -4, 93,  8, 11}},
    {15.72f,{38,  6, 72, 15, 16,    49, 11,116, 11, 21}},
    {16.8f, {33, 12, 64, 11, 18,    62,  9,121, 21,  5}},
    {17.58f,{39, 11, 78,  6,  7,    53, 10,109, 21,  9}},
    {18.74f,{27, 11,127, 23,-19,    24,  5, 43, 16, 24}}
};
inline void arm(bool flower,float t,int i,P shoulder,P& elbow,P& wrist,P& fingers) {
    auto angles=flower?sample(petals,t):sample(gestures,t);
    auto a=angles.data()+5*i;
    auto bone=[&](float angle,float forward) {
        return Rotation(i?-angle:angle).roll(Rotation(forward).pitch({0,1,0}));
    };
    float w=weight(flower,t);
    auto swing=[&](P start,P end,float length) {
        return (start.normal()*(1-w)+end*w).normal()*blend(start.length(),length,w);
    };
    P palm=swing(fingers-wrist,bone(a[2]+a[4],a[3]+6),34);
    P lower=swing(wrist-elbow,bone(a[2],a[3]),54);
    elbow=shoulder+swing(elbow-shoulder,bone(a[0],a[1]),52);
    wrist=elbow+lower;
    fingers=wrist+palm;
}

// Ankle offsets relative to each hip, in model units. At the crossing
// keys the passing shoe travels in depth, clear of the supporting shin.
inline constexpr Key<6> feet[]{
    {0,     {  5,  0, 19,   -7,  8,-22}},
    {.44f,  { -4, 17,-29,   -7,  0, 13}},
    {.84f,  {  4,  0,-17,    4,  3, 13}},
    {1.21f, { -9,  7,-40,   14,  0, 29}},
    {1.62f, { 32, 15, 31,    4,  0,-10}},
    {1.92f, { 31,  0, 20,   -1,  8,-23}},
    {2.29f, {  3,  0, 12,  -32, 13, 34}},
    {2.57f, { -3,  7,-21,  -20,  0, 14}},
    {3.06f, {  4,  0, 13,   -5,  3,-12}},
    {3.52f, {  8,  1, 14,  -21, 15,-29}},
    {4.46f, {  8,  0, 10,  -18, 10,-24}},
    {5.27f, {  1,  9,-16,   -7,  0, 16}},
    {5.91f, {  2,  0,-10,   -6,  2, 11}},
    {6.55f, {  8,  0, 13,   -1, 14,-14}},
    {7.14f, {  5,  0,  6,   15, 52,-51}},
    {7.77f, { -3,  0,  8,   11,  0, -8}},
    {8.35f, { 11, 33,-38,   -7,  0,  3}},
    {8.86f, { -1,  0, 11,   35, 15,-33}},
    {9.51f, {  1,  0,  2,   43, 13,-26}},
    {10.8f, {  4,  0,  1,   38, 11,-19}},
    {11.59f,{  0,  0,  7,   51, 12, -7}},
    {12.65f,{  0,  0,  8,   44, 11, -9}},
    {13.38f,{ -4,  0,  8,   15,  7,-11}}
};
inline constexpr Key<6> balance[]{
    {0,     { 0,  0,  9,   13,  6,-11}},
    {2.7f,  { 4, 14,-33,    2,  0,  8}},
    {4.7f,  { 3,  9,-16,   -5,  0,  6}},
    {6.4f,  { 9,  0, 11,  -10,  3,-12}},
    {7.8f,  { 0,  0,  4,   -4,  0, -5}},
    {8.5f,  {-63,29,-32,   -8,  0,  1}},
    {9.5f,  { 4,  0,  7,    3, 11,-23}},
    {10.27f,{ 6,  0,  4,   18, 33,-35}},
    {11.45f,{ 3,  9,-24,   -6,  0, 13}},
    {12.36f,{ 4,  0,  3,    2, 48,-59}},
    {13.34f,{ 6, 19,-33,   -3,  2, 13}},
    {14.35f,{13, 55, 38,   22, 44, 12}},
    {15.57f,{85, 20, 15,  100, 30, -8}},
    {16.8f, {96, 25, 16,   91, 23, -2}},
    {17.58f,{91, 23, 14,   89, 22, -6}},
    {18.7f, { 0,  0, 11,    7,  7,-11}}
};
inline void plant(bool flower,float t,int i,P hip,P& knee,P& ankle,float& point) {
    auto track=flower?sample(balance,t):sample(feet,t);
    auto v=track.data()+i*3;
    P span{v[0],184-v[1],v[2]};
    float reach=std::min(186.f,span.length());
    P down=span.normal(),bend=(P{0,0,1}-down*down.z).normal();
    // Two bone IK, thigh 98, calf 89. Avoid a locked knee at full reach.
    float d=(reach*reach+98*98-89*89)/(2*reach);
    P thigh=down*d+bend*std::sqrt(std::max(0.f,98*98-d*d));
    float w=weight(flower,t);
    knee=knee+(hip+thigh-knee)*w;
    ankle=ankle+(hip+down*reach-ankle)*w;
    point=blend(point,std::clamp(.67f*v[1]-.28f*v[2],0.f,43.f),w);
}
}
