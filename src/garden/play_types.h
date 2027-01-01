#pragma once

namespace garden::play {
enum class Mode {None,Ball,Hands,Petals,Portrait,Flower,Butterfly,Gift,Hug};
inline bool game(Mode m){return m>=Mode::Ball && m<=Mode::Petals;}
inline bool theatre(Mode m){return m>=Mode::Portrait && m<=Mode::Butterfly;}

// Screen axes in the rendered square, before conversion to desktop pixels.
struct Point {float x=0,y=0;};
struct Palms {Point hand[2]{};}; // 0 screen left, 1 screen right
enum class Prop {None,Ball,Strawberry,Basket,Petals,Bouquet,Letter,Wreath,Drawing,Album,Portrait,Sketch};
struct Pose {
    float weight=0; // blend with the normal rig
    Point hand[2]{{.36f,.48f},{.64f,.48f}};
    float close[2]{}; // 0 open, 1 fist
    float gaze=0,nod=0,tilt=0,bend=0,smile=0; // gaze right, nod down, tilt right [-1,1], others [0,1]
    float walk=0,stride=0; // signed running intensity, cyclic phase [0,1)
    bool chase=false; // free arms and forward gait, including the return trip
    bool jog=false; // shorter, more upright recovery stride
    float approach=0; // signed turn toward a low ball, before bending
    Prop prop=Prop::None;
    int side=0; // hand for one-handed props
    float appear=1,behind=0;
    int petals=0,gold=0,detail=-1; // portrait costume or saved drawing recipe (-1 for flowers)
};
}
