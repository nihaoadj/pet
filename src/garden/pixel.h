#pragma once
#include "motion.h"
#include "costume.h"
#include <vector>

namespace garden {
// The pixel edition uses the same scene and depth test. A material ID
// survives shading so a brown boot never turns into skin or straw.
struct PixelArt {
    static constexpr int size=252;
    enum Part : unsigned char {
        None,Hat,Band,Hair,Face,Shirt,Apron,Belt,Tools,Bottle,Jeans,Boot,
        Skin,Glove,Box,Effect,Stage,Porcelain,Yarn,Blonde,Filigree,Jaw,Grip,Neck,Furniture
    };
    Part current=None;
    std::vector<Part> samples;
    std::vector<unsigned> source,result;
    bool props=false,desk=false,translucent=false;
    Costume skin=Costume::Classic;
    int grid=size,displaySize=size;
    int resolution() const {return grid;}
    void begin(int width);
    void finish();
    void blit(unsigned* dst,int width) const;
};
}
