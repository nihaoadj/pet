#pragma once

#include "pet.h"
#include "pool.h"
#include <windows.h>
#include <objidl.h>
#include <gdiplus.h>

// The same drawing code supplies the layered window, app icon and preview.
class Artist {
    Gdiplus::Bitmap shell, face, shoe, eye, cookie;
public:
    Artist();
    void draw(Gdiplus::Graphics& graphics, const Pose& pose);
    void eight(Gdiplus::Graphics& g,float radius,float angle);
    void eightShell(Gdiplus::Graphics& g,float radius);
};
void drawNumber(Gdiplus::Graphics& g,float radius,float angle);
void drawPower(Gdiplus::Graphics& g,double charge);
constexpr int canvas = 224;
struct CueShape {
    pool::Vec center;
    double length, thickness, angle;
    explicit CueShape(const pool::Table& table);
};
void drawCue(Gdiplus::Graphics& g,const CueShape& cue);
void drawRails(Gdiplus::Graphics& g,const pool::Table& table,int strip=-1);
