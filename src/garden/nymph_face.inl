// The portrait, smile, bodice, skirt, knot and side plaits are packed
// at native resolution. See tools/nymph_atlas.ps1 for the source frames.
void Model::prepareNymphMap(std::vector<unsigned>& pixels,const std::vector<unsigned>& profile) {
    constexpr int w=nymphWidth;
    const auto src=pixels;
    // Register the 381 x 333 close-up once, in face coordinates. The
    // inlay, nose and lip each have a different depth in the side view.
    // Restrict the samples to clear skin inside the jaw and eye rim.
    const bool hasProfile=profile.size()==nymphProfileWidth*nymphProfileHeight;
    auto detail=[&](float x,float y) {
        constexpr int stride=nymphProfileWidth;
        x=std::clamp(x-.5f,0.f,stride-1.01f);
        y=std::clamp(y-.5f,0.f,nymphProfileHeight-1.01f);
        const auto* p=profile.data()+int(y)*stride+int(x);
        return mixRGB(mixRGB(p[0],p[1],x-int(x)),mixRGB(p[stride],p[stride+1],x-int(x)),y-int(y));
    };
    // The vine casts a shadow over the nose and lips in the front view.
    // Register the unobscured smile by the centres of the button eyes.
    auto smile=[&](float x,float y) {
        float u=135.8f+.84f*x-.022f*y;
        float v=cheeks+27.9f+.84f*y+.017f*x;
        u=std::clamp(u,1.f,w-2.f);
        v=std::clamp(v,cheeks+1.f,bodice-2.f);
        const auto* p=src.data()+int(v)*w+int(u);
        return mixRGB(mixRGB(p[0],p[1],u-int(u)),mixRGB(p[w],p[w+1],u-int(u)),v-int(v));
    };
    // Only the lower face is unobscured at 15.933 s. Reconstruct the
    // skin under the plaits and across the temple, so turning the head
    // never projects an eyelash, stem or braid onto the cheek.
    for(int y=87;y<cheeks;++y)for(int x=41;x<226;++x) {
        float u=x+.5f-132.4f,v=y+.5f-183,side=std::abs(u);
        float dx=side-39.75f;
        auto sq=[](float a){return a*a;};
        float dy=v+(u<0?1.6f:-1.5f);
        float eye=std::sqrt(sq(dx)+sq(dy));
        unsigned skinTone=mixRGB(0xf6c9a7,0xffdabc,smooth((v+69)/72));
        skinTone=mixRGB(skinTone,0xffb097,.42f*smooth(1-sq(dx/29)-sq((v-31)/22)));
        skinTone=mixRGB(skinTone,0xd28d7b,.46f*smooth((side-44)/22));
        skinTone=mixRGB(skinTone,0xb0674d,.48f*smooth((36-eye)/20));
        float hairline=-77+13*smooth((u-2)/27)+20*smooth((-u+5)/25);
        skinTone=mixRGB(skinTone,0x9d5e49,.63f*smooth((hairline-v+7)/14));
        skinTone=mixRGB(skinTone,0xcb8758,.36f*smooth((-v-50)/26));
        float lip=std::max(0.f,v-40);
        float limit=56.f-.47f*lip-.009f*lip*lip;
        float blendWeight=smooth((v-8)/19)*smooth((std::max(1.f,limit)-side)/18);
        if(blendWeight>0) {
            unsigned colour=smile(u,std::min(v,89.f));
            float shadow=smooth((16-std::abs(u-3))/9)*smooth((21-std::abs(v-31))/10);
            colour=mixRGB(colour,0xffceb7,shadow*.91f);
            skinTone=mixRGB(skinTone,colour,blendWeight*(.74f+.24f*smooth((v-41)/16)));
        }
        if(hasProfile) {
            // The bridge leans across the picture. Remove that lean in
            // the atlas, then let the mesh supply it for any viewing angle.
            float nose=smooth((55-v)/10);
            float px=blend(125.1f,116.f+.26f*(42-v),nose);
            float py=201.9f+v*1.25f+.116f*u+(1-nose)*(1.12f-.089f*u);
            float aperture=blend(24.f,13.f+.10f*(v-28),nose);
            float weight=smooth((aperture-side)/7)*smooth((v-16)/10)*smooth((76-v)/9);
            if(weight>0) {
                // Stop inside the far cheek. Its silhouette turns sharply
                // after the lip, with black background to the left of it.
                float sx=px+blend(1.17f,1.28f,nose)*u;
                weight*=smooth((sx-96-.81f*(py-280))/6);
                skinTone=mixRGB(skinTone,detail(sx,py),weight);
            }
        }
        // Reflected warmth on the jaw, outside the lower lip.
        float jaw=smooth((v-43)/22)*smooth((side-14)/12);
        skinTone=mixRGB(skinTone,0xffc2ab,.35f*jaw);
        // Keep the corners delicate. The crease itself is resolved at
        // the final pixel footprint by nymphDetail.
        float lips=smooth((24-side)/7)*smooth((12-std::abs(v-61))/6);
        skinTone=mixRGB(skinTone,0xffd4b0,.12f*lips);
        // The slim eyebrows follow the upper rim, with a small break
        // before the outer stitch visible in the 24.7 s close-up.
        if(side>11 && side<55 && v<-25) {
            float h=v+37-.012f*sq(side-30);
            float end=smooth((side-11)/8)*smooth((54-side)/15);
            float gap=1-.68f*smooth((2.25f-std::abs(side-24))/1.7f);
            skinTone=mixRGB(skinTone,0x9d5e43,.7f*end*gap*smooth((5.7f-std::abs(h))/3));
            skinTone=mixRGB(skinTone,0xffda98,end*gap*smooth((3.3f-std::abs(h+1))/1.8f));
        }
        int i=y*w+x;
        unsigned enamel=src[i];
        if(hasProfile && eye<24)enamel=detail(174.2f+1.30f*dx-.10f*dy,204.9f+1.33f*dy+.10f*dx);
        pixels[i]=mixRGB(skinTone,enamel,smooth((24-eye)/3));
    }
}

auto Model::nymphPose(const Rig& r) const {
    P neck=local(r.chin,4-21*r.leanBack+r.gait.weight*r.gait.chest*1.13f);
    const float rest=1-r.amount;
    // Let the chest lead on a stride. The head looks along the path
    // with a small counter-turn, like the 17.47 s three-quarter view.
    float travel=r.gait.weight;
    float look=r.look+rest*(13+2.2f*std::sin(stageTime*1.16f));
    const float lead=-std::clamp(r.yaw/28.f,-1.f,1.f);
    if(travel>0) {
        look+=travel*(lead*(r.gait.run?14.f:6.f)-.13f*r.gait.turn);
        // The shoulders roll farther than the face. Ease out the final
        // degrees of the turn where the far button becomes edge-on.
        float angle=std::abs(std::remainder(r.yaw+look,360.f));
        look+=travel*lead*9.f*smooth((angle-31)/16);
    }
    // The close-up has 10.8 px rise in 90.6 px eye separation. Allow the
    // head to counter the shoulder lean without changing either stride.
    float bearing=std::remainder(r.yaw+r.look,360.f);
    float angle=std::abs(bearing);
    float counterTilt=smooth((angle-8)/17)*smooth((74-angle)/32)*(1-travel)*(1-r.nap.fold);
    float balance=-5.86f*std::clamp(bearing/24,-1.f,1.f);
    float strideTilt=travel*(lead*4.1f-.30f*r.tilt);
    Rotation roll((r.tilt+.65f*rest)*(1-.84f*counterTilt)+balance*counterTilt+strideTilt);
    Rotation pitch(-r.nod*(35-29*travel-24*counterTilt-18*r.liftCase)),yaw(look);
    return [=](P q){return neck+roll.roll(pitch.pitch(yaw.yaw(q)));};
}

#include "nymph_hair.inl"

void Model::nymphHead(const Rig& r) {
    const auto pose=nymphPose(r);
    const float slant=std::abs(project({pose({1,0,0})}).z-project({pose({0,0,0})}).z);
    // At 17.30 s the cheek tapers almost straight past the smile, then
    // rolls under the chin. Correct the foreshortening during that turn
    // without moving the frontal portrait or the fully side-on nose.
    const float oblique=smooth((slant-.46f)/.24f)*smooth((1.f-slant)/.22f);
    auto map=[&](float x,float y,float z) {
        float lower=std::max(0.f,(y-214)/59.5f);
        float drop=1.88f*lower*std::sqrt(lower);
        drop+=oblique*1.84f*smooth((y-217)/57);
        // Give the cheek a little breadth below the eye rim. Carry its
        // weight around to the underside, leaving the lip and chin free.
        float dx=x-132.4f;
        float cheek=oblique*smooth((y-201)/36)*smooth((274-y)/18);
        float breadth=1+.082f*cheek*smooth((std::abs(dx)-8)/22);
        drop+=2.95f*cheek*smooth((35-z)/10);
        return pose({dx*.459f*breadth,(y-275)*.454f+1.25f+drop,z});
    };
    // Ease the mandibular angle into the chin. Keep the front of each
    // ring at the lip depth, allowing the underside to extend back to
    // the ear. This surface also defines the silhouette in profile.
    struct Ring {float y,width,axis,front,back;};
    static constexpr Ring rings[]{
        {85,32,0,26,28},{101,52,0,35,34},{119,66,0,39,37},
        {133,72,0,41,39},{145,74,0,42,40},{157,74,0,42,39},
        {167,73,1,41,38},{175,72,2,39.7f,37},{183,71,2,39.4f,37},
        {190,71,2,39.6f,36},{197,70,2,40,35},{204,69,3,39.5f,34},
        {211,68,4,38.7f,32},{217,66.5f,5,37.7f,31},{222,64,6,36.5f,28},
        {225,62,7,35.3f,27},{228,60,8.6f,33.3f,26},{235,53.8f,14.4f,26.6f,23},
        {242,46.9f,19.7f,19.9f,19.7f},{247,41.6f,21.5f,17.4f,18},
        {252,35.8f,23.3f,14.6f,16.f},{258,27.8f,24.9f,12.85f,12.1f},
        {263,21.1f,26.2f,11.25f,9.4f},{267,15.3f,27.1f,9.25f,7.1f},
        {270,10.35f,28.65f,6.4f,4.9f},{272,6.5f,29.65f,4.3f,3.5f},
        {273.25f,3.45f,30.4f,2.35f,1.95f},{274.25f,0,30.9f,0,0}
    };
    part(PixelArt::Face);
    surface<72>(int(std::size(rings)),videoFace,[&](int j,float x,float z){
        auto h=rings[j];
        float dx=h.width*x,side=std::abs(dx),v=h.y;
        auto bell=[](float a,float b){float q=std::max(0.f,1-a*a-b*b);return q*q;};
        // Carry the curvature of the forehead down through both temples.
        // Set each button on its own bevel with a near-flat enamel centre.
        float fullness=.32f+.2f*smooth((v-192)/29);
        // Ease only the bulge beside the smile. The centre line and the
        // seam with the underside stay at the original ring depths.
        fullness-=oblique*.22f*smooth((v-205)/30)*smooth((264-v)/11);
        float depth=h.axis+h.front*z*(1+fullness*(1-z));
        float ex=side-39.75f,ey=v-183;
        float disk=std::max(0.f,1-(ex*ex+ey*ey)/676);
        depth=blend(depth,37.3f-.168f*ex+.72f*disk,smooth(3.35f*disk));
        depth+=2.4f*bell(dx/16,(v-211)/37)+1.48f*bell(dx/13.5f,(v-222)/10);
        depth+=.82f*bell(dx/23,(v-243)/9);
        float edge=smooth((.89f-z)/.81f);
        float light=1.02f-edge*(.31f-.14f*smooth((v-210)/25));
        light+=.10f*bell(dx/29,(v-258)/18)-.06f*smooth((v-264)/9);
        float u=132.4f+dx;
        return Mapped{map(u,v,depth),texX+u-.5f,texY+v-.5f,light};
    },18);
    part(PixelArt::Jaw);
    surface<36>(int(std::size(rings)),nymphSkin,[&](int j,float x,float z){
        auto h=rings[j];
        // Let the warm cheek turn into the underside of the jaw
        // progressively. A flat dark strip here reads as a second edge.
        float tone=.925f-.30f*smooth(z/.82f);
        return Mapped{map(132.4f-x*h.width,h.y,h.axis-h.back*z),0,0,tone};
    },9);
    // Keep the last row of the cheek lit. Darkening both sides of the
    // boundary used to take a whole pixel out of the lower jaw. Cast the
    // shadow down the neck with a falloff in model units.
    const auto middle=project({pose({0,-9,26})});
    // A frontal chin casts soft shade across the throat. Turning reveals
    // the darker edge on the near side, including during the spinning pose.
    const float contrast=.18f+.82f*smooth(slant/.41f);
    const float falloff=1.f/(1.f+2.3f*scale*ratio);
    const float extent=42*scale*ratio;
    int x0=std::max(0,int(middle.x-extent)),x1=std::min(side-1,int(middle.x+extent));
    int y0=std::max(0,int(middle.y-extent)),y1=std::min(side-2,int(middle.y+extent));
    for(int y=y0;y<=y1;++y)for(int x=x0;x<=x1;++x) {
        int i=y*side+x;
        if(pixel->samples[i]!=PixelArt::Jaw || pixel->samples[i+side]!=PixelArt::Neck)continue;
        float weight=contrast*smooth((depth[i]-depth[i+side]-1)/10);
        if(weight<=0)continue;
        rgba[i]=0xff000000|mixRGB(rgba[i],0xa0665f,.21f*weight);
        for(int j=i+side,k=0;y+1+k<side && k*falloff<1;j+=side,++k) {
            if(pixel->samples[j]!=PixelArt::Neck)break;
            float shade=weight*smooth(1-k*falloff);
            rgba[j]=0xff000000|mixRGB(rgba[j],0x97595b,.85f*shade);
        }
    }
    // A single continuous underlayer closes the spaces between raised
    // twists. It is hidden behind the hairline in the front view.
    part(PixelArt::Face);
    lathe<40>({{-114,0,0,0,-4},{-111,0,14,16,-4},{-104,0,25,28,-5},
               {-94,0,34,34,-5},{-82,0,40,40,-5},{-70,0,43,42,-5},
               {-58,0,43,40,-6},{-48,0,41,38,-8},{-38,0,37,35,-10},
               {-29,0,32,30,-14},{-21,0,27,24,-18},{-14,0,17,16,-21},{-11,0,0,0,-22}},
               nymphBraid,[&](P p,float x,float z){
        float seam=smooth((p.y+90)/20)*smooth((z-.29f)/.53f);
        p.z-=seam*14;
        return Mapped{pose(p),0,0,.46f+.085f*z-.11f*x};
    });
    // Woven knot below the laurel in the rear view at 5.7 s.
    surface<32>(15,videoFace,[&](int j,float x,float z){
        float y=j/7.f-1,k=std::sqrt(std::max(0.f,1-y*y));
        return Mapped{pose({31*x*k,-38+y*25,-31+20*k*z}),
                      texX+130+50*x*k,texY+braids+108+32*y,.91f};
    });

    static const SummerHair hair;
    const P root=pose({0,0,0});
    P key=Rotation(-r.yaw).yaw({-.37f,-.66f,.65f});
    P camera=Rotation(-r.yaw).yaw({0,0,1});
    auto localLight=[&](P v) {
        return P{(pose({1,0,0})-root).dot(v),(pose({0,1,0})-root).dot(v),(pose({0,0,1})-root).dot(v)};
    };
    hair.draw(localLight(key),localLight(camera),[&](P p,float brightness){
        return project({pose(p),0,0,brightness});
    },[&](Vertex a,Vertex b,Vertex c,unsigned material){
        triangle(a,b,c,material,false);
    });

    for(float s:{-1.f,1.f}) {
        auto at=[&](float x,float y,float z){return pose({s*x,y,z});};
        part(PixelArt::Face);
        // Helix, filigree wing, coloured stone and the trailing sprig
        // share their anchor immediately below the small temple flower.
        oval(at(36,-37,6),{5.5f,8,5.5f},0xf5b297);
        oval(at(40,-37,6),{2.3f,5.7f,3.3f},0xc57b61);
        P base=at(38,-39,14),tip=at(61,-60,-15),dent=at(50,-46,-1);
        leaf(base,tip,at(0,3.3f,-1)-root,0xefbd41);
        thread(base,tip,.78f,0xffec81);
        thread(base,dent,.88f,0xfcd164);
        thread(dent,tip,.8f,0xffdb51);
        oval(at(47,-46,4),{1.5f,1.7f,1.6f},0x56cbb6);
        oval(at(52,-50,-5),{1.23f,1.3f,1.3f},0x2eac97);
        P pin=at(40,-29,14);
        oval(pin,{2.25f,2.5f,2.3f},0xe99174);
        float drift=1.7f*std::sin(stageTime*2.3f+s)+r.gait.weight*2;
        P end=at(41+drift,3,18-6*r.gait.weight);
        P mid=(pin+end)*.5f+P{3*s,0,0};
        thread(pin,mid,.95f,fern);
        thread(mid,end,1.1f,fern);
        oval(mid+P{2*s,-5,2},{2.4f,1.85f,2},0xff7ca7);
        oval(mid+P{1*s,-1,2},{2.2f,1.8f,2.1f},0xff9183);
        leaf(mid,mid+P{10*s,12,2},{-4*s,2,-2},0x81ce4d);
        leaf(mid,mid+P{-6*s,15,5},{4*s,1,3},fern);
        leaf(mid,mid+P{s,11,6},{3*s,2,-3},0x69bd3f);
        leaf(end,end+P{-6*s,3,4},{2*s,2,-2},fern);
        leaf(pin,pin+P{-3*s,10,1},{2*s,1,0},celadon);
    }
}
