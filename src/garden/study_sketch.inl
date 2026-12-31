// Shared board coordinates for the wrist, the brush and the growing ink.
namespace sketch {
struct Point { V pos; float distance; };
struct Stroke {
    unsigned ink,fill;
    float width,start=0,end=0;
    std::vector<Point> points;
    Stroke& line(float x,float y){
        V p{x,y};
        const auto& last=points.back();
        points.push_back({p,last.distance+(p-last.pos).length()});
        return *this;
    }
    Stroke& curve(float x1,float y1,float x2,float y2,float x,float y){
        V a=points.back().pos;
        for(int i=1;i<=10;++i){
            float t=i*.1f,u=1-t;
            V p=a*(u*u*u)+V{x1,y1}*(3*u*u*t)+V{x2,y2}*(3*u*t*t)+V{x,y}*(t*t*t);
            line(p.x,p.y);
        }
        return *this;
    }
};
constexpr V rest{81,-12};
struct Sheet {
    std::vector<Stroke> lines;
    Stroke& begin(unsigned ink,float width,float x,float y,unsigned fill=0){
        lines.push_back({ink,fill,width,0,0,{{{x,y},0}}});
        return lines.back();
    }
    void dot(unsigned ink,float width,float x,float y){
        begin(ink,width,x,y).line(x+.5f,y);
    }
    void prepare(float firstMark=0){
        // Resample curves once. Longer strokes take longer, and a pen lift
        // has its own travel time with no connecting mark on the paper.
        V prev=rest;
        float total=0;
        for(auto& s:lines){
            V first=s.points.front().pos;
            if(s.fill && (first-s.points.back().pos).length()>.01f)s.line(first.x,first.y);
            s.start=total+17+(first-prev).length()*.64f;
            total=s.end=s.start+18+s.points.back().distance;
            prev=s.points.back().pos;
        }
        const float offset=firstMark>0?lines.front().start:0;
        const float scale=(study::paintedAt-firstMark)/(total-offset);
        for(auto& s:lines){
            s.start=firstMark+(s.start-offset)*scale;
            s.end=firstMark+(s.end-offset)*scale;
        }
        lines.back().end=study::paintedAt;
    }
};

inline const Sheet& sheet(study::Picture picture){
    using study::Picture;
    // Only initialized on the first drawing, shared by all windows.
    static const auto album=[](){
        std::array<Sheet,study::pictureCount> pages;
        constexpr unsigned leaf=0x257353,green=0x79bc55,rose=0xab344b,
            pink=0xff7776,cocoa=0x683848,blue=0x27416a,gold=0xe58a24;
        auto& flower=pages[int(Picture::Flower)];
        flower.begin(leaf,7,3,2).curve(15,36,-6,55,5,79);
        flower.begin(leaf,5,3,63,green).curve(-20,64,-41,48,-42,31).curve(-18,29,5,38,3,63);
        auto& petals=flower.begin(rose,5,0,-49,pink);
        for(int i=0;i<5;++i){
            V a=V{1,-66}.turn(72.f*i),b=V{63,-22}.turn(72.f*i),c=V{0,-26}.turn(72.f*(i+1));
            petals.curve(a.x,a.y-23,b.x,b.y-23,c.x,c.y-23);
        }
        flower.dot(gold,33,0,-23);flower.dot(0xffdc4e,24,0,-23);

        auto& berry=pages[int(Picture::Strawberry)];
        berry.begin(rose,6,0,-37,0xf05258).curve(-92,-63,-51,49,0,69)
            .curve(50,52,84,-66,0,-37);
        berry.begin(leaf,5,0,-41,green).line(-38,-63).line(-28,-40).line(-53,-21)
            .line(-13,-25).line(1,-5).line(11,-25).line(45,-22).line(24,-42)
            .line(31,-62).line(9,-50).line(11,-74).line(-2,-74);
        for(V p:{V{-30,-6},V{25,-6},V{-14,16},V{13,17},V{-1,42}})
            berry.begin(0xffed9e,8,p.x,p.y).line(p.x-1,p.y+5);

        auto& rabbit=pages[int(Picture::Rabbit)];
        rabbit.begin(cocoa,6,-32,-10,0xfffdf4).curve(-65,-95,-6,-98,-9,-21)
            .line(7,-21).curve(13,-99,67,-78,33,-10)
            .curve(74,17,57,68,0,66).curve(-57,68,-77,17,-32,-10);
        rabbit.begin(pink,10,-30,-57).line(-23,-28);
        rabbit.begin(pink,10,31,-54).line(21,-28);
        rabbit.dot(cocoa,12,-23,15);rabbit.dot(cocoa,12,22,15);
        rabbit.dot(pink,12,-37,30);rabbit.dot(pink,12,36,30);
        rabbit.begin(cocoa,5,-13,34).curve(-10,41,-2,39,0,30).curve(2,39,10,41,13,34);

        auto& moon=pages[int(Picture::Moon)];
        moon.begin(blue,6,6,-68,0xffc445).curve(-81,-58,-71,76,14,63)
            .curve(37,59,49,44,54,25).curve(-15,53,-45,-25,6,-68);
        moon.begin(blue,4,25,-48,0x79cfd1).line(34,-28).line(55,-26).line(39,-12)
            .line(43,9).line(25,-2).line(8,9).line(11,-12).line(-5,-26).line(17,-28);
        moon.begin(blue,5,-42,6).curve(-37,13,-31,13,-28,6);
        moon.dot(pink,11,-39,23);
        moon.dot(gold,8,44,-59);moon.dot(gold,7,-48,-57);

        auto& cottage=pages[int(Picture::Cottage)];
        cottage.begin(cocoa,6,-41,-10,0xffcd76).line(-41,56).line(41,56).line(41,-10);
        cottage.begin(cocoa,6,-57,-7,0xea5251).line(-1,-67).line(57,-7);
        cottage.begin(cocoa,5,-28,54,0x9b563e).line(-28,16).line(-4,16).line(-4,54);
        cottage.begin(blue,5,10,10,0x7cdded).line(30,10).line(30,32).line(10,32);
        cottage.dot(0xfff5cb,13,0,-29);
        cottage.begin(leaf,8,-56,60).curve(-21,53,18,69,52,57);

        // BB / a single red heart / 艾玛, in handwriting order.
        auto& name=pages[int(Picture::Beibei)];
        constexpr float nib=7;
        for(float x:{-48.f,9.f}){
            name.begin(blue,nib,x,-79).line(x,-31);
            name.begin(blue,nib,x,-79).line(x+14,-79)
                .curve(x+36,-79,x+35,-56,x+14,-56).line(x,-56)
                .line(x+15,-56).curve(x+40,-56,x+39,-31,x+14,-31).line(x,-31);
        }
        name.begin(0xc51f42,3,-2,21,0xf43250).curve(-46,-8,-17,-30,-2,-14)
            .curve(13,-30,42,-8,-2,21);
        name.begin(blue,nib,-61,39).line(-10,39);
        name.begin(blue,nib,-48,29).line(-46,49);
        name.begin(blue,nib,-22,29).line(-25,49);
        name.begin(blue,nib,-18,53).curve(-26,66,-44,79,-60,83);
        name.begin(blue,nib,-52,55).curve(-42,65,-23,79,-10,83);
        name.begin(blue,nib,3,35).line(21,35);
        name.begin(blue,nib,4,54).line(20,54);
        name.begin(blue,nib,12,35).line(12,74);
        name.begin(blue,nib,2,78).line(21,71);
        name.begin(blue,nib,29,32).line(52,32).line(48,56);
        name.begin(blue,nib,32,43).line(29,56).line(57,56)
            .line(54,77).curve(53,85,50,85,42,82);
        name.begin(blue,nib,28,69).line(44,69);
        for(auto& page:pages)page.prepare(&page==&name?study::firstMark:0.f);
        return pages;
    }();
    return album[int(picture)];
}

struct Cursor {
    V tip=rest;
    unsigned color=0xab344b;
    size_t stroke=0,point=0;
};
inline Cursor sample(const Sheet& page,float time){
    Cursor pen;
    float from=0;
    for(const auto& s:page.lines){
        pen.color=s.ink;
        if(time<s.start){
            float u=smooth((time-from)/(s.start-from));
            pen.tip=mix(pen.tip,s.points.front().pos,u);
            pen.tip.y-=32*u*(1-u);
            return pen;
        }
        if(time<s.end){
            float d=s.points.back().distance*smooth((time-s.start)/(s.end-s.start));
            size_t i=1;
            while(i+1<s.points.size() && s.points[i].distance<d)++i;
            const auto& a=s.points[i-1];const auto& b=s.points[i];
            pen.point=i;
            pen.tip=mix(a.pos,b.pos,(d-a.distance)/std::max(.001f,b.distance-a.distance));
            return pen;
        }
        pen.tip=s.points.back().pos;from=s.end;++pen.stroke;
    }
    pen.tip=mix(pen.tip,rest,smooth((time-from)/.55f));
    return pen;
}
}
