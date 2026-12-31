// Draw once on the character's pixel grid. The Grip mask restores visible
// fingers after the props, leaving the palm behind the cover.
void studyProp(Graphics& g,const DeskPose& q,V origin,const Tile& journal){
    using namespace study;
    if(q.zoom<.025f)return;
    Save saved(g);
    g.TranslateTransform(origin.x+q.offset.x,origin.y+q.offset.y);
    g.RotateTransform(q.angle);
    if(q.mode==Drawing)g.TranslateTransform(0,530*(1-q.zoom));
    g.ScaleTransform(q.zoom,q.zoom);
    constexpr unsigned edge=0x2b2338,ivory=0xffedc0,jade=0x297366,berry=0xb65353;
    auto box=[&](F x,F y,F w,F h,unsigned fill,F stroke=0){
        Path(x,y).l(x+w,y).l(x+w,y+h).l(x,y+h).fill(g,fill,stroke,edge);
    };
    auto line=[&](F x,F y,F u,F v,unsigned c,F w){Path(x,y).l(u,v).line(g,c,w);};
    switch(q.mode){
    case Book:{
        g.ScaleTransform(.37f+.63f*q.fold,1);
        // The reader sees the page, the viewer sees only its curled ridge.
        // Paint the rising leaf behind the bound covers in spine coordinates.
        if(q.turn>0 && q.turn<1){
            V e=q.pageEdge;
            float curl=std::sin(q.turn*pi)*28;
            Path(0,-18).c(2,-44-curl,e.x*.6f-10,e.y-12,e.x,e.y)
                .l(e.x,-24).l(0,14).gradient(g,0xfff8db,0xc18f63,2.5f,0x674431);
            Path(0,-24).c(0,-44-curl,e.x*.6f,e.y-4,e.x,e.y).line(g,0xeabf81,2);
        }
        journal.draw(g,0,0,0,1.8f,1.8f);break;}
    case Drawing:{
        // Project the wooden tripod from the floor up. Its feet stay on
        // the ground as the legs unfold, even during the handoff.
        const float foot=530;
        auto wood=[&](F x,F y,F u,F v){
            line(x,y,u,v,edge,19);line(x,y,u,v,0xa85e3c,13);line(x-3,y,u-3,v,0xe4aa69,4);
        };
        {
            Save legs(g);g.TranslateTransform(0,foot);g.ScaleTransform(.34f+.66f*q.fold,1);
            wood(0,-684,9,-13);wood(-22,-616,-105,0);wood(19,-607,92,-7);
            wood(-68,-187,64,-191);
        }
        Path(-87,-124).l(84,-94).l(76,109).l(-88,125).gradient(g,0xba7241,0x70402d,6,edge);
        Path(-75,-111).l(75,-84).l(67,97).l(-76,110).gradient(g,0xfff5d8,0xffe2aa,3,bark);
        wood(-97,127,85,111);
        box(-15,-122,42,22,0xba793c,3);
        const auto& strokes=sketch::sheet(q.picture).lines;
        const auto& pen=q.brush;
        {
            Save paint(g);
            // A clean sheet unrolls from the clamp over the finished work.
            if(q.turn>0){
                float y=blend(-94,95,q.turn);
                g.SetClip(RectF(-70,y,135,110-y),CombineModeIntersect);
            }
            for(size_t i=0;i<strokes.size() && i<=pen.stroke;++i){
                bool drawing=i==pen.stroke;
                if(drawing && !pen.point)break; // travelling with the brush raised
                const auto& s=strokes[i];
                V start=s.points.front().pos;
                Path mark(start.x,start.y);
                size_t count=drawing?pen.point:s.points.size();
                for(size_t j=1;j<count;++j)mark.l(s.points[j].pos.x,s.points[j].pos.y);
                if(drawing)mark.l(pen.tip.x,pen.tip.y);
                auto alpha=unsigned(255*ease((q.phase-s.end)/.18f));
                if(!drawing && s.fill && alpha)mark.fill(g,s.fill|(alpha<<24),s.width,s.ink);
                else mark.line(g,s.ink,s.width);
            }
        }
        if(q.turn>0 && q.turn<1){
            float y=blend(-94,95,q.turn),curl=pulse(q.turn)*13;
            Path(-72,y).c(-36,y+curl,36,y+curl,65,y)
                .l(65,y-curl).c(24,y,-34,y,-72,y-curl).gradient(g,0xfffdf1,0xe1ad65);
        }
        if(q.fold>.05f){
            // The blunt end of the brush trails the wrist.
            V h=(q.hand[0]-q.offset-V{0,530*(1-q.zoom)})*(1/q.zoom);
            V delta=V{47,23}*q.fold;
            V tail=h+delta*.63f;
            line(h.x-delta.x,h.y-delta.y,tail.x,tail.y,edge,8);
            line(h.x-delta.x*.76f,h.y-delta.y*.76f,tail.x,tail.y,0xe29346,4);
            oval(g,h.x-delta.x,h.y-delta.y,7,5,pen.color);
            V pal=(q.palette()-q.offset-V{0,530*(1-q.zoom)})*(1/q.zoom);
            oval(g,pal.x,pal.y+5,50,17,0xa96240,4,edge);
            oval(g,pal.x,pal.y,50,17,0xffcf8d,3,edge);
            for(int i=0;i<3;++i)oval(g,pal.x-28+i*22.f,pal.y,8,6,i==0?berry:i==1?jade:0xffb517);
        }
        break;}
    case Notes:case Tablet:{
        if(q.mode==Notes){
            // From across the lap, the top of the page lies toward
            // the viewer. The writer's right hand is on screen left.
            Path(-71,-31).l(71,-31).l(86,35).l(-86,35).gradient(g,0x89432e,0x46293b,4,edge);
            Path(-65,-27).l(65,-27).l(77,29).l(-77,29).fill(g,ivory,2);
            line(48,-25,48,26,0xe07b6f,2);
            for(int i=0;i<4;++i){
                float y=13-i*9.f;
                line(-61,y-4,58,y-4,0xc7b995,1.8f);
                F done=unit(q.phase-i);
                if(done>.01f)line(39,y,39-81*done,y,0x485067,3);
            }
            for(int i=-2;i<=2;++i)line(72,i*10.f,61,i*10.f,0x573342,4);
        }else{
            // Anodized landscape slate with chamfered corners, a rear
            // camera island, two volume keys and a narrow polished edge.
            // The stylus is part of the hand mesh, behind this opaque shell.
            auto shell=[&](float y,unsigned a,unsigned b){
                Path(-90,y-41).l(-82,y-50).l(82,y-50).l(90,y-42)
                  .l(90,y+42).l(82,y+50).l(-82,y+50).l(-90,y+42)
                  .gradient(g,a,b,3,edge);
            };
            shell(6,0x667188,0x313d55);
            box(-50,-55,26,6,0x697f96,2);box(-16,-55,19,6,0x697f96,2);
            shell(0,0xe4ebf3,0x93a4bd);
            line(-79,-45,77,-45,0xfaffff,3);
            line(-84,-37,-84,35,0xfffcff,2.6f);
            box(49,-41,29,29,0x4b607d,2);
            oval(g,60,-30,9,9,0x182237,2);
            oval(g,60,-30,5,5,0x38588b);
            oval(g,58,-33,2.5f,2.5f,0x9aeaff);
            oval(g,71,-19,3,3,0xfff0b0);
            for(int j=-1;j<=1;++j)oval(g,j*9.f,40,2,2,0x354666);
            for(int j=-1;j<=1;j+=2)line(46.f*j,52,66.f*j,52,edge,2);
            return;
        }
        V a=q.tip,b=a+V{-43,-55};
        line(a.x,a.y,b.x,b.y,edge,10);
        line(a.x-5,a.y-6,b.x,b.y,0xffbe43,5.6f);
        oval(g,b.x,b.y,5,5,0xf77762,1.7f);break;}
    case Computer:{
        auto quad=[&](V a,V b,V c,V d,unsigned fill,F stroke=0){
            Path(a.x,a.y).l(b.x,b.y).l(c.x,c.y).l(d.x,d.y).fill(g,fill,stroke,edge);
        };
        auto deck=[&](F x,F z,F w,F h,unsigned col,F stroke=0){
            quad(q.deck(x,z),q.deck(x+w,z),q.deck(x+w,z+h),q.deck(x,z+h),col,stroke);
        };
        // A frontal laptop is opaque. Keys and trackpad are on the
        // character side, entirely occluded by the opened screen.
        V b=q.deck(-92,72),c=q.deck(92,72),lip{0,11};
        quad(b,c,c+lip,b+lip,0x33445b,3);
        box(-99,b.y+3,198,6,0x98b5cb,2);
        box(62,b.y+4,12,4,0x80ffcb);
        deck(-92,-63,184,135,0xc4dbe0,3);
        V l=q.lid(-92,133),r=q.lid(92,133);
        Path(b.x,b.y).l(c.x,c.y).l(r.x,r.y+8).l(r.x-7,r.y)
            .l(l.x+7,l.y).l(l.x,l.y+8).gradient(g,0x96acc9,0x415577,4,edge);
        line(l.x+9,l.y+5,r.x-9,r.y+5,0xe3eff5,3);
        line(b.x+10,b.y-4,c.x-10,c.y-4,0x304060,4);
        for(float x:{-65.f,44.f})box(x,b.y-5,21,6,0x182b46,1);
        // A pair of enamel leaves on the outer shell.
        V logo=q.lid(0,66);Save emblem(g);g.TranslateTransform(logo.x,logo.y);
        const V side=l-b,across=c-b;
        float projected=std::abs(side.x*across.y-side.y*across.x)/12000;
        g.ScaleTransform(1.18f,std::clamp(projected*.82f,.23f,1.18f));
        Path(0,11).c(-20,8,-18,-7,-17,-11).c(-9,-11,0,-6,0,11).fill(g,ivory,2,0x395369);
        Path(0,11).c(0,-8,13,-16,19,-18).c(18,0,12,8,0,11).fill(g,0xacffcf,2,0x395369);
        line(0,10,-1,17,ivory,3);break;}
    case Cards:{
        const float turn=std::cos(q.phase*pi),height=std::abs(turn);
        if(height<.07f){line(-54,0,54,0,ivory,5);break;}
        g.ScaleTransform(1,height);
        const bool answer=turn<0;
        const unsigned mark=answer?jade:berry;
        Path(-54,-29).l(-49,-34).l(48,-34).l(54,-28).l(54,29)
            .l(49,34).l(-49,34).l(-54,29).fill(g,0xfff5d4,3.6f,edge);
        box(-50,-29,100,8,answer?0x58b792:0xf18271);
        oval(g,-40,-25,3,3,0xfff5d4);
        if(answer){
            Path(-18,3).l(-5,15).l(18,-9).line(g,mark,8);
        }else{
            Path(-12,-5).c(-12,-20,17,-19,12,-4).c(9,4,0,0,0,10).line(g,mark,7);
            oval(g,0,20,4,4,mark);
        }
        break;}
    case Phone:
        box(-29,-48,58,96,0x392d51,5);
        box(-24,-43,48,86,0x9661ad);
        box(-19,-39,17,25,0x332a43);
        oval(g,-11,-33,4,4,0xc8ffff);oval(g,-11,-23,4,4,0x669ad9);
        flower(g,4,10,.79f,0xffb9bc);break;
    case Console:
        box(-61,-30,122,60,edge,3);
        box(-60,-29,24,58,0xf46668);box(36,-29,24,58,0x59dacf);
        for(int i=-2;i<=2;++i)line(i*8.f,-12,i*8.f,10,0x675e79,3);
        break;
    case Cookie:
        oval(g,0,-4,32,32,0xc26d3a,4);oval(g,0,-7,29,27,0xffbb58);
        for(int i=0;i<6;++i)oval(g,19*std::cos(1.1f*i),-7+18*std::sin(1.1f*i),4,4,bark);
        break;
    case Doze:{
        Save z(g);g.TranslateTransform(107,-192-12*std::sin(q.age*2.4f));
        Path(0,0).l(26,0).l(0,25).l(26,25).line(g,edge,10);
        Path(0,0).l(26,0).l(0,25).l(26,25).line(g,0xaedfff,5);break;}
    default:break;
    }
}
