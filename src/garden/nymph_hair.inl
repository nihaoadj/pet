// Local coordinates on the head, Y down. The plaits, buds and laurel are
// rigid relative to the skull. Build the paths and normals once per process.
namespace {
class SummerHair {
    static constexpr int sides=8;
    struct Point { P p,normal; float tone; };
    struct Section {
        std::array<Point,sides> ring;
        unsigned color;
        bool start;
    };
    std::vector<Section> sections;

    // Transport the section frame along the strand. A tilted groove travels
    // around it, so its highlight stays on the twist even at a profile angle.
    template<class Path>
    void plait(Path at,int steps,float radius,float tone=1,float taper=.22f,
               unsigned color=nymphBraid) {
        P right{},prev=at(0.f);
        float distance=0;
        for(int i=0;i<=steps;++i) {
            float t=float(i)/steps;
            P p=at(t),next=at(std::min(1.f,float(i+1)/steps));
            P axis=(next-prev).normal();
            distance+=(p-prev).length();
            prev=p;
            if(!i)right=axis.cross(std::abs(axis.z)<.85f?P{0,0,1}:P{1,0,0});
            right=(right-axis*right.dot(axis)).normal();
            P forward=right.cross(axis);
            float scale=smooth(t*8+.19f)*smooth((1-t)/taper);
            Section row{{},color,i==0};
            for(int k=0;k<sides;++k) {
                float a=tau*k/sides;
                P radial=right*std::sin(a)+forward*std::cos(a);
                float phase=distance*(2.62f/radius)+2*a;
                float groove=color==nymphBraid?.5f+.5f*std::cos(phase):0.f;
                float seam=groove*groove*groove;
                P n=radial+axis*(.46f*groove*std::sin(phase)+.65f*(1-scale)*(t>.5f?1:-1));
                row.ring[k]={p+radial*(radius*scale*(1-.13f*seam)),n.normal(),tone*(1-.28f*seam)};
            }
            sections.push_back(row);
        }
    }
    void curl(std::initializer_list<P> points,float radius,float tone=1) {
        const int count=int(points.size())-1;
        auto point=[&](int j){return points.begin()[std::clamp(j,0,count)];};
        plait([&](float t) {
            float u=t*count;
            int j=std::min(int(u),count-1);
            P a=point(j),b=point(j+1);
            return cubic(a,a+(b-point(j-1))*(1.f/6),b-(point(j+2)-a)*(1.f/6),b,u-j);
        },count*3,radius,tone,1.24f/count);
    }
    // Lens-shaped petal with a folded centre, aligned to the local stem.
    void petal(P base,P end,P out,float width,unsigned color,bool pointed=true) {
        P axis=(end-base).normal(),across=axis.cross(out).normal(),up=across.cross(axis);
        for(int i=0;i<=4;++i) {
            float t=.25f*i;
            float r=pointed?std::sin(t*3.141593f)*(1.35f-.66f*t):std::sqrt(4*t*(1-t));
            P center=base+(end-base)*t+up*(width*r*.39f);
            Section row{{},color,i==0};
            for(int k=0;k<sides;++k) {
                float x=std::sin(tau*k/sides),z=std::cos(tau*k/sides);
                P n=(across*(x*.63f)+up*z+axis*(t*2-1)).normal();
                row.ring[k]={center+(across*x+up*(z*.46f))*(width*r),n,
                            pointed?1.f-.11f*x:.83f+.27f*t};
            }
            sections.push_back(row);
        }
    }
    void bloom(P center,P out,float r) {
        out=out.normal();
        P x=P{0,1,0}.cross(out).normal(),y=out.cross(x);
        for(int j=0;j<5;++j) {
            float a=tau*j/5+.34f;
            P v=x*std::sin(a)+y*std::cos(a);
            petal(center,center+v*r+out*(r*.26f),out,.47f*r,ivory,false);
        }
        petal(center-y*(.35f*r)+out*(.31f*r),center+y*(.35f*r)+out*(.31f*r),
              out,.35f*r,0xd1d845,false);
    }
    // Bake contact shading at the roots and between overlapping plaits.
    // Test the outward side of each vertex against nearby section spheres.
    void shadeRoots() {
        struct Sphere {P center;float r;};
        std::vector<Sphere> bounds;
        bounds.reserve(sections.size());
        for(const auto& row:sections) {
            P a=row.ring[2].p,b=row.ring[6].p;
            bounds.push_back({(a+b)*.5f,(a-b).length()*.5f});
        }
        for(size_t i=0;i<sections.size();++i) {
            auto& row=sections[i];
            if(row.color!=nymphBraid)continue;
            float shadow[sides]{};
            for(auto sphere:bounds) {
                P d=bounds[i].center-sphere.center;
                if(d.dot(d)>256)continue;
                float range=sphere.r+4;
                for(int k=0;k<sides;++k) {
                    auto& p=row.ring[k];
                    P v=sphere.center-p.p;
                    float cover=std::min(1.f,.25f*p.normal.dot(v)+.57f);
                    if(cover>0)shadow[k]=std::max(shadow[k],cover*(1-v.dot(v)/(range*range)));
                }
            }
            for(int k=0;k<sides;++k)row.ring[k].tone*=1-.58f*shadow[k];
        }
    }
    void crown();
    void fringe();
    void wreath();
public:
    SummerHair() {
        sections.reserve(1240);
        crown();
        fringe();
        wreath();
        shadeRoots();
    }
    template<class Project,class Emit> void draw(P key,P view,Project project,Emit emit) const {
        Model::Vertex rows[2][sides];
        P halfVector=(key+view).normal();
        int i=0;
        for(const auto& row:sections) {
            auto& a=rows[i];
            i=1-i;
            auto& b=rows[i];
            for(int j=0;j<sides;++j) {
                const Point& p=row.ring[j];
                float diffuse=std::max(0.f,p.normal.dot(key));
                float fill=std::max(0.f,p.normal.dot(view));
                float spec=std::max(0.f,p.normal.dot(halfVector));
                spec*=spec;spec*=spec;
                float light=row.color==nymphBraid?.44f+.34f*diffuse+.24f*fill+.21f*spec*spec:
                                                  .73f+.26f*diffuse+.13f*fill+.09f*spec;
                b[j]=project(p.p,light*p.tone);
            }
            if(row.start)continue;
            for(int j=0;j<sides;++j) {
                int k=(j+1)%sides;
                emit(a[j],a[k],b[j],row.color);
                emit(b[j],a[k],b[k],row.color);
            }
        }
    }
};

void SummerHair::crown() {
    // The raised ribs fan out from the centre part, then converge
    // on the knot below the circlet at the back (5.7 s).
    for(int j=-5;j<=5;++j) {
        plait([=](float t){
            float a=-1.33f+3.2f*t;
            float x=j*7.42f*(.54f+.46f*std::cos(a))+1.8f*std::sin(7*t+j);
            float k=std::sqrt(std::max(0.f,1-x*x/2116));
            float crest=(j==0?3.25f:1.62f*std::cos(j*3.f))*std::max(0.f,1-16*(t-.39f)*(t-.39f));
            return P{x,-68-44.f*k*std::cos(a)-crest,-4-42.3f*k*std::sin(a)};
        },36,5.2f,1.03f,.13f);
    }
    for(float s:{-1.f,1.f}) {
        for(int j=0;j<7;++j) {
            plait([=](float t){
                float a=.43f+2.59f*t;
                float y=-100+7.15f*j+29*t+2.4f*std::sin(a*2+.5f*j);
                float k=std::sqrt(1-(y+66)*(y+66)/2250);
                return P{s*44.f*k*std::sin(a),y,-5+44*k*std::cos(a)};
            },32,4.75f,.98f,.14f);
        }
        // Small loops below the band overlap the tucked ends of the fan.
        for(int j=0;j<5;++j) {
            float a=j*.35f+.13f,x=s*std::sin(a),z=-std::cos(a);
            curl({{22*x,-68,-20+22*z},{32*x+s*3,-51,-19+31*z},
                  {34*x-s*3,-40,-19+33*z},{33*x+s*2,-26,-19+31*z},
                  {25*x-s*2,-17,-20+23*z},{14*x,-18,-18+18*z}},4.6f,.97f);
        }
        curl({{s*39,-56,-11},{s*42,-45,-13},{s*39,-35,-12},
              {s*34,-25,-8},{s*29,-18,-15},{s*32,-20,-20}},4.5f);
        curl({{s*40,-55,-19},{s*40,-42,-17},{s*37,-33,-22},
              {s*33,-26,-18},{s*29,-15,-22},{s*34,-16,-22}},4.15f);
        curl({{s*36,-53,-26},{s*39,-41,-24},{s*36,-34,-27},
              {s*36,-24,-25},{s*29,-16,-30},{s*33,-13,-34}},3.5f);
        curl({{s*36,-58,9},{s*43,-48,5},{s*40,-41,-4},
              {s*38,-34,-6},{s*34,-29,-2}},4.8f,.94f);
    }
    plait([](float t){
        float a=(t-.5f)*3.1f;
        return P{44*std::sin(a),-54-4*std::cos(a*2),-8-45*std::cos(a)};
    },30,1.45f,1,.04f,gilt);
    for(int j=-6;j<7;++j) {
        float a=.19f*j;
        P base{45*std::sin(a),-54-4*std::cos(a*2),-8-46*std::cos(a)};
        for(float s:{-1.f,1.f}) {
            P tip=base+P{8*std::cos(a),5*s,8*std::sin(a)};
            petal(base,tip,{std::sin(a),0,-std::cos(a)},1.8f,0xffda76);
        }
    }
}

void SummerHair::fringe() {
    // The upper arch, hooked tip and smaller right temple curl follow
    // the supplied three-quarter portrait. Leave the near eyebrow clear.
    curl({{-26,-78,24},{-14,-81,37},{-4,-88,38},{12,-86,36},
          {22,-76,35},{30,-68,27}},8.4f,.82f);
    curl({{18,-76,35},{11,-76,40},{4,-80,43},{-1,-78,44},
          {-3,-70,45},{-4,-63,46}},3.7f,.81f);
    curl({{19,-83,35},{15,-78,42},{10,-81,45},{5,-84,46},
          {0,-83,47},{-3,-77,49},{-1,-69,50},{0,-62,50},
          {-4,-58,50},{-11,-57,49},{-21,-61,44}},4.3f,1.05f);
    curl({{12,-87,34},{1,-89,40},{-9,-84,43},{-14,-77,45},
          {-13,-68,46},{-12,-61,47},{-19,-57,43},{-25,-61,41}},4.5f,1.01f);
    curl({{-6,-88,35},{-17,-81,39},{-21,-73,41},{-21,-64,42},
          {-26,-57,41},{-33,-58,38},{-36,-63,35}},4.45f,1.04f);
    curl({{-16,-83,30},{-24,-78,35},{-28,-70,36},{-30,-62,35},
          {-35,-61,34},{-38,-65,33}},4.32f);
    curl({{10,-85,33},{20,-80,37},{24,-73,39},{23,-64,41},
          {23,-57,42},{27,-54,42},{31,-58,40}},3.5f,1.02f);
    curl({{17,-87,28},{28,-79,32},{29,-68,35},{27,-60,39},
          {31,-55,38},{37,-58,36}},4.25f,.99f);
    curl({{22,-84,23},{31,-75,28},{33,-66,32},{33,-60,34},
          {37,-57,33},{42,-60,28}},4.3f);
    for(float s:{-1.f,1.f}) {
        curl({{s*26,-85,14},{s*34,-70,24},{s*32,-57,30},{s*37,-51,27},
              {s*43,-53,24}},5.1f);
        curl({{s*36,-67,14},{s*39,-53,17},{s*34,-43,22},
              {s*31,-35,26},{s*30,-26,28},{s*34,-21,29},
              {s*39,-22,28},{s*43,-26,23}},3.15f,1.02f);
        curl({{s*38,-52,15},{s*39,-41,15},{s*35,-37,18},
              {s*38,-31,17},{s*44,-31,13}},3.25f);
        curl({{s*41,-52,14},{s*39,-43,23},{s*35,-40,25},
              {s*36,-35,25},{s*31,-32,27}},3.45f,.92f);
    }
}

void SummerHair::wreath() {
    auto band=[](float a) {
        float c=std::cos(a),s=std::sin(a);
        return P{48*s,-66-31*std::max(0.f,c)+2.1f*std::sin(a*3),-4+44*c};
    };
    plait([&](float t){return band((t-.5f)*4.2f);},46,1.7f,1,.03f,0x558438);
    for(int j=-11;j<11;++j) {
        float a=.175f*j;
        P out{std::sin(a),-.38f,std::cos(a)};
        P base=band(a)+out*1.1f;
        for(float s:{-1.f,1.f}) {
            P tip=band(a+.228f)+P{0,s*5.3f,0}+out*1.7f;
            petal(base,tip,out,3.05f,s<0?0x97cb58:0x55a34a);
        }
    }
    for(float s:{-1.f,1.f}) {
        P out{s*.77f,0,.64f};
        // A gold wire passes over the foliage. The two curved blades
        // point in opposite directions, just above the white flowers.
        plait([&](float t){
            float a=.35f+1.24f*t;
            return band(s*a)+P{s*std::sin(a),0,std::cos(a)}*5.4f;
        },18,1.05f,1,.06f,gilt);
        for(int j=0;j<3;++j) {
            float a=.46f+.46f*j;
            P n{s*std::sin(a),0,std::cos(a)};
            P q=band(s*a)+n*5.8f;
            P tip=j==2?q+P{-s*2,-9,-5}:q+P{s*5,-11,-3}+n*3;
            petal(q,tip,n,4.35f,0xffd554);
            petal(q,tip-P{s*1,1,0}+n*2.8f,n,1.17f,0xfff8b7);
            petal(q,q+P{-s*6,9,4}+n*3,n,3.55f,0xffda64);
        }
        P center{s*47,-62,19};
        petal(center,center+P{-5*s,14,5},out,4.35f,0x4cb343);
        petal(center,center+P{s*4,12,-7},out,4.45f,0x78bf48);
        petal(center,center+P{-7*s,-4,13},out,3.15f,0x8ad536);
        petal(center,center+P{6*s,-5,-14},out,3.35f,0x3e9d38);
        bloom(center+out*3,out,11.3f);
        bloom({s*39,-76,33},{s*.54f,-.1f,.83f},8.2f);
        bloom({s*52,-69,7},{s*.9f,0,.42f},7.8f);
        bloom({s*43,-84,24},out,3.4f);
        bloom({s*39,-80,29},out,3.1f);
        P ear{s*42,-38,20};
        plait([&](float t){
            return cubic(center,{s*45,-52,18},ear,{s*39,-30,14},t);
        },8,1.66f,1,.08f,0x478930);
        petal(ear,{s*40,-53,25},out,3.6f,0x60b83c);
        petal(ear,{s*34,-34,24},out,2.7f,0x7bcf47);
        petal(ear,{s*40,-28,17},out,3.25f,0x72bd3e);
        bloom(ear,out,5.8f);
        bloom({s*43,-34,14},out,3.5f);
    }
}
} // namespace
