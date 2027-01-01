#pragma once
#include "animation.h"
#include "costume.h"
#include "family.h"
#include <windows.h>
#include <objidl.h>
#include <gdiplus.h>
#include <memory>
#include <string>

namespace garden {
namespace family {struct Step;}
class Painter {
    struct Art;
    std::unique_ptr<Art> art;
    void scene(Gdiplus::Graphics& g,const Frame& frame,unsigned* dib);
public:
    explicit Painter(const wchar_t* reference=nullptr);
    bool ready() const;
    ~Painter();
    // When supplied, dib is the tightly packed, square PARGB window buffer.
    void draw(Gdiplus::Graphics& g,const Frame& frame,unsigned* dib=nullptr);
    bool embrace(Painter& father,unsigned* dib,int width,float seconds,bool fromRight=false,family::View camera={});
    bool approach(unsigned* dib,const family::Step& step);
    bool load(const std::wstring& file);
    bool custom() const;
    // Last rendered square, normalized coordinates. Head, cheek, hand, gift or -1.
    int contact(float x,float y) const;
    touch::Hit target(float x,float y) const;
    play::Palms palms() const;
    // Stable height above the hair, following the seat, not breathing or head tilt.
    float studyTop() const;
    void pixelStyle(bool enabled);
    void costume(Costume skin);
    void reset();
};
}
