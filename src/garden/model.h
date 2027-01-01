#pragma once
#include "motion.h"
#include "pixel.h"
#include "family_approach.h"
#include <windows.h>
#include <objidl.h>
#include <gdiplus.h>
#include <array>
#include <vector>

namespace garden {
namespace feeding { struct Sprite; }
// Coordinates in the costume reference (192 x 500). Z points toward the
// viewer. All meshes are built from cross sections in the local bone frame.
struct P {
    float x,y,z;
    P operator+(P p) const {return {x+p.x,y+p.y,z+p.z};}
    P operator-(P p) const {return {x-p.x,y-p.y,z-p.z};}
    P operator*(float k) const {return {x*k,y*k,z*k};}
    float dot(P p) const {return x*p.x+y*p.y+z*p.z;}
    float length() const {return std::sqrt(dot(*this));}
    P cross(P v) const {return {y*v.z-z*v.y,z*v.x-x*v.z,x*v.y-y*v.x};}
    P normal() const {
        return *this*(1.f/std::sqrt(std::max(1.e-9f,x*x+y*y+z*z)));
    }
};
struct LegPose {P hip,knee,ankle;};
LegPose runLeg(const Rig& r,int side);
struct ArmPose {
    P shoulder,elbow,wrist,fingers;
    float handlePitch,handleYaw;
};
struct Rotation {
    float c,s;
    explicit Rotation(float degrees=0):c(std::cos(degrees*.01745329252f)),s(std::sin(degrees*.01745329252f)){}
    P yaw(P p) const {return {c*p.x+s*p.z,p.y,c*p.z-s*p.x};}
    P pitch(P p) const {return {p.x,c*p.y-s*p.z,c*p.z+s*p.y};}
    P roll(P p) const {return {c*p.x-s*p.y,c*p.y+s*p.x,p.z};}
};
struct Mapped {P p;float u=0,v=0,light=1;};

// The hips are the common origin of the swing, hand targets and costume.
struct NymphMotion {
    Scene scene=Scene::Idle;
    float t=0,age=0,weight=0,zoom=1,slide=0,drop=0;
    float seat=0,kick=0,flare=0,lag=0,pendulum=0,hoop=0,grasp=0,trailing=0;
    P palm[2]{},tip[2]{};
};

class Model {
public:
    struct Vertex {float x,y,z,u,v,h;};
    struct Face {Vertex a,b,c; unsigned material;};
    static constexpr int texWidth=512,texHeight=1024;
    static constexpr int leoWidth=320,leoHeight=368+128;
    static constexpr int classicWidth=448,classicHeight=1008;
    static void prepareClassicMap(std::vector<unsigned>& pixels);
    static constexpr int wilisWidth=416,wilisSide=416,wilisBack=wilisSide+416;
    static constexpr int wilisBodice=wilisBack+180,wilisTrain=wilisBodice+560;
    static constexpr int wilisPearls=wilisTrain+280,wilisHeight=wilisPearls+240;
    static void prepareWilisMap(std::vector<unsigned>& pixels);
    static constexpr int tulipWidth=720,tulipHeight=1920;
    static void prepareTulipMap(std::vector<unsigned>& pixels);
    static constexpr int qingWidth=512,qingSide=1024,qingPaper=qingSide+320,qingHeight=qingPaper+1056;
    static void prepareQingMap(std::vector<unsigned>& pixels);
    static constexpr int kittyWidth=320,kittyHeight=1818;
    static void prepareKittyMap(std::vector<unsigned>& pixels);
    static constexpr int nymphWidth=272,nymphHeight=1364;
    static constexpr int nymphProfileWidth=381,nymphProfileHeight=333;
    static constexpr int cheeks=280,bodice=396,skirtUV=644,braids=900,templeUV=1052;
    static constexpr int idolSize=208;
    static constexpr int expressionWidth=240,expressionHeight=133;
    static void prepareNymphMap(std::vector<unsigned>& pixels,const std::vector<unsigned>& profile);
    static void prepareIdolMap(std::vector<unsigned>& pixels,const std::vector<unsigned>& expression);
    const unsigned* detailMap=nullptr;
    const auto& texels() const {return texture;}
    std::vector<Face> standingMesh();
    static ArmPose armPose(const Rig& r,int side);
private:
    struct Leo;
    const family::Motion* familyPose=nullptr;
    const family::Step* meeting=nullptr;
    void familyView(bool father);
    void familyBody(Rig& r);
    void familyLeg(int i,P& hip,P& knee,P& ankle,float& angle);
    void familyArm(int i,P& shoulder,P& elbow,P& wrist,P& fingers);
    std::vector<Face>* recording=nullptr;
    PixelArt* pixel=nullptr;
    bool inFront=false;
    void part(PixelArt::Part id){if(pixel)pixel->current=inFront?PixelArt::Grip:id;}
    struct Profile {float y,x,rx,rz,z=0;};
    std::vector<unsigned> texture,rgba;
    std::vector<float> depth;
    Rotation turn;
    float scale=1;
    float seatDrop=0,seatReach=0,seatPivot=0;
    LegPose seatLegs[2]{};
    V shift{};
    int side=0;
    static constexpr float ratio=modelScale;
    static constexpr P pivot{95,208,0};
    static P local(V v,float z=0) {return pivot+P{(v.x-399)/ratio,(v.y-453)/ratio,z};}
    struct Flight {float slide=0,zoom=1;} flight,exitFlight;
    bool tulip() const {return pixel && pixel->skin==Costume::Tulip;}
    bool leavingTulip=false;
    float tulipExit=0,tulipFlowerWeight=0,tulipBasketWeight=0,tulipTogether=0;
    bool tulipHold(int i,P wrist,P grasp);
    float tulipAge=-1,tulipSpin=0,tulipBlink=0,tulipBend=0,tulipExitBend=0;
    LegPose tulipLegs[2]{},tulipExitLegs[2]{};
    P tulipPalms[2]{};
    void tulipPose(const Frame& f,Rig& r);
    void tulipPlant(const Rig& r,int i,P& hip,P& knee,P& ankle);
    void tulipArm(const Rig& r,int i,P& shoulder,P& elbow,P& wrist,P& fingers);
    void tulipHead(const Rig& r);
    template<class Top> void tulipNeck(Top top,const Rig& r);
    void tulipSleeve(int i,P shoulder,P elbow,P wrist);
    template<class Boot> void tulipLeg(Boot boot,int i,P hip,P knee,P ankle);
    template<class Top,class Skirt> void tulipDress(Top top,Skirt skirt,const Rig& r);
    void tulipBud(P base,P tip,float radius);
    void tulipFlower(P grip,P tip,float amount);
    void tulipMeadow(float age);
    void tulipProps(const Rig& r);
    void plume(P a,P b,P bend,P width,unsigned color,float gleam=1);
    void curl(P a,P guide,P b,float radius,unsigned color,float taper=.18f);
    void glow(P p,float rx,float ry,float power,unsigned color);
    P rotate(P p) const {
        return pivot+turn.yaw(p-pivot)+P{flight.slide,0,0};
    }
    V screen(P p) const {
        p=rotate(p);return {399+(p.x-95)*ratio,453+(p.y-208)*ratio};
    }
    Vertex project(Mapped v) const;
    void triangle(const Vertex& a,const Vertex& b,const Vertex& c,unsigned material,bool twoSided=false);
    template<int sides=16,bool autoLight=true,class Fn>
    void surface(int n,unsigned material,Fn point,int arc=sides,bool lined=false);
    template<int sides=16,class Fn> void lathe(std::initializer_list<Profile> crossSections,unsigned material,Fn point);
    void capsule(P a,P b,float r,float endRadius,unsigned material);
    void oval(P center,P radius,unsigned material);
    void thread(P a,P b,float radius,unsigned material);
    bool dress() const {return pixel && pixel->skin!=Costume::Classic;}
    bool classic() const {return pixel && pixel->skin==Costume::Classic;}
    bool nymph() const {return pixel && pixel->skin==Costume::Nymph;}
    NymphMotion summerPose{},previousSummer{};
    struct NymphStep {P knee,ankle; float pitch,heading;};
    NymphStep summerStep[2]{},lastStep[2]{};
    float summerExit=0;
    P summerGrip[2]{},hover[2]{};
    bool leavingSummer=false;
    void nymphStage(const Rig& r);
    void nymphVines(P waist);
    void nymphShield(float t);
    void nymphLights(float t);
    bool wilis() const {return pixel && pixel->skin==Costume::Wilis;}
    float bloomAge=-1,wilisProfile=0;
    void wilisHead(const Rig& r);
    void wilisFlowers(const Rig& r);
    struct Armhole {
        Mapped edge[16];
        P center,out,front;
    } armhole[2];
    void wilisSleeve(int index,P shoulder,P elbow,P wrist);
    template<class Boot,class Tube> void wilisLeg(Boot boot,Tube at,int i);
    template<class Top,class Skirt> void wilisDress(Top top,Skirt skirt,const Rig& r);
    bool chuqing() const {return pixel && pixel->skin==Costume::Chuqing;}
    LegPose chuqingLegs[2]{};
    float qingProfile=0,rainAge=-1,breezeAge=-1,chaseAge=-1;
    P qingPalm[2]{};
    void chuqingScroll(float t);
    void chuqingHead(const Rig& r);
    void chuqingDaisy(P center,P normal,float radius,bool golden=false);
    void chuqingHat(const Rig& r);
    void chuqingProps(const Rig& r);
    void chuqingSleeve(int index,P shoulder,P elbow,P wrist);
    template<class Boot,class Tube> void chuqingLeg(Boot boot,Tube at,int i);
    template<class Top,class Skirt> void chuqingDress(Top top,Skirt skirt,const Rig& r);
    bool kitty() const {return pixel && pixel->skin==Costume::Kitty;}
    float entryAge=-1,kittyProfile=0;
    auto kittyPose(const Rig& r) const;
    void kittyHead(const Rig& r);
    void kittyHair(const Rig& r);
    void ribbon(P center,P right,P down,float span,unsigned fabric,unsigned highlight,bool tails=false);
    template<class Top,class Skirt> void kittyDress(Top top,Skirt skirt,const Rig& r);
    template<class Boot,class Tube> void kittyLeg(Boot boot,Tube at);
    void kittySleeve(P shoulder,P elbow,P wrist);
    void kittyArms(const Rig& r,int index,P shoulder,P& elbow,P& wrist,P& fingers);
    void kittyBag(P anchor,float amount,float roll,float pitch,float yaw);
    void windUpToy(float time);
    float stageTime=0,classicSmile=0,classicProfile=0,classicLookUp=0,playSmile=0;
    auto classicPose(const Rig& r) const;
    void classicHead(const Rig& r);
    template<class Top> void classicShirt(Top top,const Rig& r);
    void flower(P center,float size,unsigned color,unsigned jewel);
    void rosette(P center,P normal,float size,unsigned shadow,unsigned light);
    void facet(P a,P b,P c,unsigned color,float light=1.f);
    template<class Transform> auto strand(Transform face);
    auto idolPose(const Rig& r) const;
    float idolAge=-1;
    bool idolBloom=false;
    struct IdolLeg {P knee,ankle;float toes;};
    IdolLeg idolLeg[2]{},fromIdol[2]{};
    float idolZoom=1,fromZoom=1;
    bool leavingConcert=false;
    void idolStage(float t,bool flower);
    void idolHead(const Rig& r);
    template<class Top,class Skirt> void idolOutfit(Top top,Skirt skirt,const Rig& r);
    template<class Boot> void dressLeg(Boot boot,int index,P hip,P knee,P ankle);
    void dressSleeve(P shoulder,P elbow,P wrist);
    void leaf(P base,P tip,P width,unsigned color);
    void fairy(P center,float size,float beat,float bank=0);
    auto nymphPose(const Rig& r) const;
    void nymphHead(const Rig& r);
    template<class Top,class Skirt> void nymphOutfit(Top top,Skirt skirt,const Rig& r);
    template<class Transform> void garland(Transform at,float k);
    void head(const Rig& r);
    void outfit(const Rig& r,float crouch=0);
    void legs(const Rig& r,const Frame& f);
    void arms(const Rig& r,const Frame& f);
    void playArm(const play::Pose& pose,const Rig& r,int i,P& shoulder,P& elbow,P& wrist,P& fingers);
    void playProp(const play::Pose& pose,const P (&hands)[2]);
    void restProps(const Rig& r);
    P mouth{},trayCenter{},trayHand{},toolHand{};
    V giftCenter{};
    float giftRadius=0,handSpread=0;
    bool holdTray=false;
    Rig beforeMeal{},displayedRig{};
    ArmPose displayedArm[2]{};
    Scene lastScene=Scene::Still;
    double transitionStart=-1;
    float transitionWeight=0;
    bool wasSeated=false,wasReacting=false;
    float freePalm=0,previousFreePalm=0;
    ArmPose previousArm[2]{};
    void settle(Rig& r,float weight) const;
    P mealPose(const Rig& r,const Frame& f,const feeding::Motion& m);
    void foodSprite(P camera,float span,float degrees,const feeding::Sprite& icon);
    void reachFood(const Rig& r,const feeding::Motion& m,P center,float d,
                   P shoulder,P& elbow,P& wrist,P& fingers);
    struct Handle {
        P center;
        Rotation roll,pitch,yaw;
        P rotate(P p) const {return roll.roll(pitch.pitch(yaw.yaw(p)));}
        P operator()(P p) const {return center+rotate(p);}
    };
    void tulipBasket(const Handle& handle,float amount);
    void wilisBag(const Handle& handle,float amount);
    void caseModel(const Handle& handle,float amount);
    void drawGrip(const Handle& handle,P wrist,P tip,float weight,bool stick,const Rig& r,const Frame& f);
public:
    void init(Gdiplus::Bitmap& image);
    bool embrace(Model& father,PixelArt& child,PixelArt& parent,unsigned* dst,int width,float age,bool fromRight,family::View camera);
    void approach(PixelArt& style,unsigned* dst,const family::Step& step);
    bool ready() const {return !texture.empty();}
    V grip[2]{},deskOrigin{},faceCenter{};
    play::Palms palms{};
    bool live=false;
    const ArmPose& freeArm() const {return displayedArm[1];}
    int contact(float x,float y) const;
    void draw(Gdiplus::Graphics& g,const Rig& r,const Frame& f,float px,unsigned* dib,V offset,PixelArt* style);
};
}
