// Keep the eye stitching and lip line of the 33.25 s portrait.
// The hatless close-up supplies the bridge, tip and undershadow.
void Model::prepareQingMap(std::vector<unsigned>& map) {
    auto source=map;
    // The hanging silk cord is modelled separately. Fill its footprint
    // from either edge of the vine so a second cord never shows on turns.
    for(int y=521;y<=608;++y){
        float t=smooth((y-521.f)/13)*smooth((609.f-y)/7);
        int row=y*qingWidth;
        for(int x=75;x<=100;++x){
            int j=row+x;
            float a=smooth((x-75.f)/26);
            auto cloth=mixRGB(source[row+75],source[row+101],a);
            source[j]=mixRGB(source[j],cloth,t*smooth((13.f-std::abs(x-87))/5));
        }
    }
    // Unwrap the two close-ups against the pearl strand and the centre
    // of the five-petal flower. The seam falls in the plain silk between
    // them. Return to the waist shot below the two embroidered flowers.
    auto texel=[&](float x,float y){
        int j=int(y)*qingWidth+int(x);
        float u=x-int(x);
        return mixRGB(mixRGB(source[j],source[j+1],u),
                      mixRGB(source[j+qingWidth],source[j+qingWidth+1],u),y-int(y));
    };
    for(int y=0;y<=284;++y)for(int x=0;x<220;++x){
        float dx=x-110.f;
        int j=(qingSide+y)*qingWidth+x;
        float ty=std::clamp(7+(y-164.f)*.86f,1.f,106.f);
        // Both shots show a dark gap between sleeve and waist. Stay
        // inside the seam as the frame narrows towards the lower edge.
        float tx=111+dx*.97f-.095f*ty;
        float inside=smooth((tx-19-.28f*ty)/14)*smooth((211-.23f*ty-tx)/13);
        tx=std::clamp(tx,1.f,217.f);
        auto silk=mixRGB(0xd6bba5,0xe8ceba,.48f+.09f*std::sin(dx*.28f+ty*.19f));
        auto c=texel(tx,qingSide+208+ty);
        // Remove the photographed tassel under the separate moving one.
        float cord=smooth((ty-47)/12)*smooth((16-std::abs(tx-64))/7);
        c=mixRGB(silk,c,inside*(1-cord));
        float edge=8+22*smooth((y-96.f)/81);
        auto front=mixRGB(silk,source[j],smooth((x-edge)/12));
        // Keep the jade collar in the shadow of the head. The pale
        // shoulder fabric sits outside the embroidered triangle.
        float collar=smooth((y-2.f)/24)*smooth((176.f-y)/74);
        collar*=smooth((66-std::abs(dx+std::max(0.f,y-81.f)*.26f))/24);
        front=mixRGB(front,0x274532,.22f*collar);
        c=mixRGB(front,c,smooth((y-163.f)/15));
        // Register both petals to the stalks in the waist shot. The
        // right-hand blossom sits higher than the five-pointed one.
        float right=smooth((dx-5)/54);
        float waist=smooth((y-231.f+13*right)/24);
        float registerFlower=smooth((280.f-y)/47);
        float u=132+dx*.77f-(9-3*right)*registerFlower;
        float v=570+(y-280.f)*.81f+10*right*registerFlower;
        c=mixRGB(c,0x6e574f,.135f*smooth((y-159.f)/42));
        float border=smooth((std::abs(dx)-81)/18)*smooth((y-134.f)/53);
        map[j]=mixRGB(mixRGB(c,silk,border),texel(u,v),waist);
    }
    // The cuff lies outside the sampled cheek. Straighten its sloping
    // sleeve axis and retain the original satin between the motifs.
    for(int y=0;y<202;++y)for(int x=0;x<120;++x) {
        float q=y/201.f;
        float sx=std::clamp(99-58*q+(x-60)*(.34f+.42f*q),3.f,117.f);
        float sy=std::clamp(40+144*q+(x-60)*.22f,2.f,195.f);
        auto c=texel(392+sx,100+sy);
        // Follow the long satin fold of the resting sleeve into the new
        // embroidery. Narrow the sample at the shoulder to exclude the set.
        float s=smooth(y/104.f);
        float fold=383-12*s+(x-60)*(.16f+.26f*s);
        auto shoulder=texel(fold,854+77*s);
        map[(100+y)*qingWidth+392+x]=mixRGB(shoulder,c,smooth((y-45.f)/40));
    }
    // Bring out the embroidery of the chest, cuffs and hem. Keep the silk
    // grain and pearl shadows in the 55.95 s photograph between the motifs.
    for(int y=413;y<1021;++y)for(int x=3;x<415;++x) {
        if(y>=840 && x>=180 && x<296)continue;
        int j=y*512+x;
        auto channel=[&](int s) {
            int value=(source[j]>>s)&255,sum=0;
            for(int n:{-2,2,1024,-1024})sum+=(source[j+n]>>s)&255;
            int contrast=std::clamp((value*4-sum)/7,-17,17);
            return unsigned(std::clamp(value+contrast,0,255))<<s;
        };
        map[j]=channel(16)|channel(8)|channel(0);
    }
    // Keep the close-up and the waist continuous at their shared row.
    // Sharpen the silk after registration so the thread highlights do
    // not disappear in the two passes of bilinear resampling.
    const auto front=map.data()+qingSide*qingWidth;
    std::vector<unsigned> silkPatch(front,front+285*qingWidth);
    for(int y=4;y<=280;++y)for(int x=4;x<216;++x){
        int j=y*qingWidth+x;
        auto channel=[&](int shift){
            int c=(silkPatch[j]>>shift)&255,sum=0;
            for(int n:{-2,2,-2*qingWidth,2*qingWidth})sum+=(silkPatch[j+n]>>shift)&255;
            int contrast=std::clamp((c*4-sum)/6,-19,17);
            return unsigned(std::clamp(c+contrast,0,255))<<shift;
        };
        auto c=channel(16)|channel(8)|channel(0);
        map[j+qingSide*qingWidth]=mixRGB(silkPatch[j],c,.84f*smooth((280.f-y)/7));
    }
    // Blend into a common silk ground only along the hip seam.
    for(int y=738;y<908;++y)for(int x=0;x<512;++x) {
        if(y<840 || x<180) {
            float k=y<840?smooth((y-752.f)/35):smooth((882.f-y)/26);
            unsigned silk=mixRGB(0xcbb29f,0xe5cbb4,.54f+.11f*std::sin(x*.35f));
            map[y*512+x]=mixRGB(map[y*512+x],silk,k);
        }
    }
    for(int y=0;y<400;++y)for(int x=0;x<392;++x){
        int j=y*512+x;
        float dx=x-256.f;
        unsigned c=source[j];
        // Preserve the original embroidery, individual freckles and lip.
        // Mask the actual outline of the loose curls and the hand shadow.
        // A single wide falloff follows the cheek instead of a vertical seam.
        float a=std::abs(dx);
        float sideEdge=111-17*smooth((y-269.f)/30)-21*smooth((y-308.f)/39)
                          -37*smooth((y-353.f)/41);
        float keep=smooth((sideEdge-a)/17)*smooth((y-174.f)/34)*smooth((398.f-y)/19);
        float button=smooth((48-std::abs(a-69))/11)*smooth((52-std::abs(y-243.f))/11);
        float detail=std::max(button,smooth((53-a)/17)*smooth((20-std::abs(y-346.f))/11));
        if(detail>0){
            auto channel=[&](int s){
                int value=(c>>s)&255,sum=0;
                for(int n:{-1,1,512,-512})sum+=(source[j+n]>>s)&255;
                return unsigned(std::clamp(int(value+(value*4-sum)*.22f*detail),0,255))<<s;
            };
            c=channel(16)|channel(8)|channel(0);
        }
        unsigned edge=mixRGB(0xefd0bc,0xd99e8a,smooth((a-32)/83));
        edge=mixRGB(edge,0xb57b69,.54f*smooth((y-364.f)/42));
        map[j]=mixRGB(edge,c,std::max(keep,button));
    }
    // Register the 44.02 s portrait to the eye line. The shadow sits
    // beneath the tip. Keep only the outer falloff from the umbrella shot.
    for(int y=232;y<=339;++y)for(int x=0;x<=80;++x) {
        float sx=328+81.3f+(x-40)*.442f,sy=qingSide+73+(y-244)*.442f;
        const auto* p=source.data()+int(sy)*qingWidth+int(sx);
        float u=sx-int(sx),v=sy-int(sy);
        unsigned soft=mixRGB(mixRGB(p[0],p[1],u),mixRGB(p[512],p[513],u),v);
        sx=48+(x-40)*.418f; sy=28+(y-244)*.421f;
        p=source.data()+int(sy)*qingWidth+int(sx);
        u=sx-int(sx);v=sy-int(sy);
        unsigned tip=mixRGB(mixRGB(p[0],p[1],u),mixRGB(p[512],p[513],u),v);
        map[y*512+x]=mixRGB(soft,tip,.92f*smooth((39.f-std::abs(x-40))/15));
    }
}
namespace drizzle {
inline Mapped uv(P p,float x,float y,float light=1) {return {p,x+texX,y+texY,light};}
}
void Model::chuqingHead(const Rig& r) {
    auto at=[&](P p){return drizzle::head(r,p);};
    mouth=at({0,-13,32.6f});
    part(PixelArt::Face);
    auto forward=turn.yaw(at({0,0,1})-at({}));
    qingProfile=smooth((.89f-std::abs(forward.z))/.38f);
    struct Slice {float v,r,base,depth,tip;};
    constexpr Slice rows[]{
        {94,3,-3,5,0},{110,60,-2,17,0},{132,93,-1,28,0},{162,111,0,33,0},
        {193,115,0,35,0},{210,114,0,35.1f,0},{230,111,0,35,0},
        {243,110,0,34.8f,.35f},{260,109,0,34.7f,1.8f},{275,107.5f,1,34.8f,3.5f},
        {290,105,2,35,5.8f},{297,103.5f,2,35,7.16f},{300,102.8f,2.3f,35,7.52f},
        {302,102.3f,2.5f,35,7.58f},{305,101.5f,2.8f,35,7.25f},{308,100.6f,3,35,6.24f},
        {312,99.4f,3.3f,35,4.2f},{316,97.9f,3.6f,35,2.58f},{320,96.3f,4,35,1.62f},
        // The corners narrow slowly until below the lower lip, then roll
        // into a broad chin. Do not stretch the mouth UVs with the jaw.
        {326,93.8f,4.5f,35,1.45f},{333,90.7f,5.2f,34.9f,1.88f},{341,86.5f,6,34.8f,2.54f},
        {345,84.1f,6.6f,34.7f,2.63f},{348,82.2f,7,34.6f,2.33f},{352,79.6f,7.5f,34.5f,2.36f},
        {358,75.2f,8.4f,34.3f,1.82f},{365,69.5f,10,34,.95f},{373,61.8f,12,33.6f,.56f},
        {380,53.8f,14,33,.24f},{387,44.1f,16.5f,31.85f,0},{392,35.6f,19,30.55f,0},
        {395,28.9f,20,29.1f,0},{397,23.1f,21,27.7f,0},{399,13.6f,22,25.6f,0},{400,0,23,23,0}
    };
    surface<96,false>(int(std::size(rows)),qingFace,[&](int i,float x,float z){
        auto q=rows[i];
        float u=x*q.r,v=q.v;
        float eye=smooth((46-std::abs(std::abs(u)-69))/20)*smooth((56-std::abs(v-244))/22)*smooth((z-.11f)/.53f);
        float nz=std::max(z,0.f);
        float depth=q.base+(q.depth-q.base)*nz*(1+.52f*(1-nz));
        depth=blend(depth,32.8f-.101f*(std::abs(u)-69),eye*.83f);
        // The bridge widens towards the alae. Keep a soft ridge even
        // when the projected edge of the nose is less than a pixel.
        float slope=u/(18+12*smooth((v-282)/29));
        float bell=std::max(0.f,1-slope*slope);
        depth+=q.tip*bell*bell*(1+.275f*smooth((v-265)/36)*smooth((320-v)/16));
        // Round out the cheek below the eye, then return towards the
        // corner of the mouth without a shelf under the lower lip.
        depth+=1.55f*smooth((v-269)/40)*smooth((356-v)/46)*smooth((43-std::abs(std::abs(u)-59))/32);
        depth-=.43f*smooth((v-352)/14)*smooth((390-v)/19)*smooth((58-std::abs(u))/40);
        depth-=2.2f*smooth((v-255)/41)*smooth((385-v)/46)*smooth((std::abs(u)-13)/36);
        // Narrow the plane beside the nose. Pull the chin back under
        // the lower lip, keeping a single fixed profile as she turns.
        depth-=2.6f*smooth((v-265)/44)*smooth((375-v)/30)*smooth((std::abs(u)-14)/21);
        if(z<0)depth=q.base+z*24*smooth(q.r/65);
        // One rounded section from the lower lip to the neck, fitted to
        // the 34.80 and 35.25 s silhouettes. The centre keeps its depth
        // longer than the corners. Both meet at the same bottom vertex.
        float jaw=smooth((v-345)/23);
        float cheekSide=smooth((std::abs(u)-10)/28);
        float roll=std::max(0.f,v-386);
        float chinFront=30.74f-.048f*(v-365)-.012f*roll*roll;
        float chinBase=7.5f+.32f*(v-361);
        float chin=chinBase+(chinFront-chinBase)*nz*(1+.36f*(1-nz));
        if(z<0)chin=chinBase+z*21*smooth(q.r/66);
        chin-=2.2f*cheekSide*nz;
        depth=blend(depth,blend(chin,20.3f,smooth((v-394)/6)),jaw);
        // Preserve the round front silhouette. Sweep the underside up
        // towards the ears only behind the cheek, away from the chin.
        float y=(v-400)*.282f-8*smooth((v-308)/70)*smooth((21-depth)/25);
        y-=1.05f*smooth((v-266)/28)*smooth((323-v)/19)*bell*bell;
        y-=2.06f*smooth((v-352)/46);
        float mouthWidth=smooth((v-326)/17)*smooth((370-v)/17)*smooth((56-std::abs(u))/24);
        float fringe=smooth((239-v)/37)*smooth((v-147)/35);
        return drizzle::uv(at({.282f*u,y,depth}),256+u*(1+.057f*mouthWidth),std::min(399.f,v+fringe*4),depth);
    });
    part(PixelArt::Hair);
    // A knitted cap under the individual strands protects the scalp when
    // the hat flies off. The back curls turn outward just above the neck.
    struct Row {float y,w,d,center;};
    constexpr Row shell[]{
        {-93,1,1,-3},{-91,15,17,-2},{-84,27,28,-3},{-76,34,34,-4},
        {-68,38,40,-4},{-60,39,41,-4},{-50,39,41,-4},{-41,38,39,-5},
        {-32,36,36,-6},{-24,33,31,-9},{-15,30,24,-12},{-9,24,16,-14},{-7,1,1,-15}
    };
    surface<60>(int(std::size(shell)),0x573830,[&](int j,float x,float z){
        auto q=shell[j];float a=std::atan2(x,z);
        float groove=std::sin(24*a-.43f*j);
        float pull=smooth((z-.04f)/.64f)*smooth((j-3.f)/3);
        float y=blend(q.y,-69+15*x*x,pull);
        return Mapped{at({(q.w+1.2f*groove)*x,y,q.center+q.d*z-pull*6-5*std::max(0.f,z)*smooth((6.f-j)/3)}),0,0,.89f+.13f*groove};
    });
    float crown=drizzle::window(chaseAge,4.96f,5.66f,15.28f,15.93f);
    float swing=1.2f*std::sin(2.71f*stageTime)+r.gait.weight*2*std::sin(tau*r.gait.foot[0].phase);
    float lag=drizzle::actionWeight(rainAge,breezeAge,chaseAge)*
        (drizzle::keys(rainAge-.1f,breezeAge-.1f,chaseAge-.1f)(&drizzle::Key::gaze)-r.look-r.yaw);
    auto yarn=[&](std::initializer_list<P> knots,float size,unsigned hue,float loose=0.f){
        const int n=int(knots.size())-1,steps=n*(side>680?6:3)+1;
        const P* k=knots.begin();
        P p[55],across[55],front[55];float rad[55],arc[55]{};
        for(int j=0;j<steps;++j){
            float t=float(j)/(steps-1),u=t*n;int i=std::min(n-1,int(u));
            P a=k[std::max(0,i-1)],b=k[i],c=k[i+1],d=k[std::min(n,i+2)];
            P v=cubic(b,b+(c-a)*(1.f/6),c-(d-b)*(1.f/6),c,u-i);
            v=v+P{swing+.25f*lag,.52f*swing,-5*r.gait.weight}*(loose*t*t);
            float upper=1-smooth((v.y+83)/16);
            float height=upper*(2-17*crown);
            float tip=smooth((v.y+61)/23);
            p[j]=at({v.x*(1-.05f*upper),v.y+height,v.z*(1-.06f*upper)});
            if(j)arc[j]=arc[j-1]+(p[j]-p[j-1]).length();
            float ripple=1+.049f*std::sin(.55f*arc[j]+k[1].x)*(.73f+.27f*tip);
            float tail=.29f+.106f*loose;
            rad[j]=size*ripple*(.42f+.58f*smooth(t*5))*(1-.956f*smooth(1-(1-t)/tail));
        }
        for(int j=0;j<steps;++j){
            P axis=(p[std::min(j+1,steps-1)]-p[std::max(j-1,0)]).normal();
            P dir=j?across[j-1]:axis.cross(std::abs(axis.z)>.91f?P{1,0,0}:P{0,0,1});
            across[j]=(dir-axis*dir.dot(axis)).normal();
            front[j]=across[j].cross(axis);
        }
        surface<12,false>(steps,qingYarn,[&](int j,float x,float z){
            P v=across[j]*x+front[j]*z,norm=turn.yaw(v);
            float diffuse=std::max(0.f,.79f*norm.z-.39f*norm.x-.47f*norm.y);
            float twist=.44f*arc[j]+.23f*k[1].x;
            float band=std::cos(twist+1.35f*x+.61f*z);
            float fill=std::max(0.f,norm.z);
            float shine=std::max(0.f,.91f*norm.z-.25f*norm.x-.33f*norm.y);
            float shade=.22f+.42f*diffuse+.27f*fill+.31f*shine*shine*shine+.075f*band;
            return drizzle::uv(p[j]+v*(rad[j]*(1+.05f*band)),arc[j]+x*1.21f+z*.76f,float(hue>>16),shade);
        });
    };
    for(int i=-7;i<=7;++i){
        float a=i*.232f;
        auto back=[&](float radius,float y,float dx){
            return P{radius*std::sin(a+dx),y,-6-radius*std::cos(a+dx)};
        };
        yarn({back(6,-91,.24f),back(31,-81,.21f),back(39,-59,.13f),back(37,-40,.06f),
            back(32,-26,0),back(27,-20,-.11f),back(28,-13,-.19f),back(29,-15,-.23f)},
            5.35f,i%2?0x704b3c:0x674337,.42f);
    }
    // The exposed crown at 44.02 s has a part above the left brow.
    // Each lock fans from the parting before tucking behind the ear.
    for(int j=0;j<8;++j){
        float f=j/7.f;
        yarn({{-14,-82-9*f,20-26*f},{-13+3*f,-80-12*f,30-27*f},
              {-8+6*f,-72-22*f,36-32*f},{7+5*f,-67-25*f,36-30*f},
              {23+2*f,-62-22*f,31-28*f},{34,-55-20*f,22-25*f},
              {38,-49-19*f,10-28*f},{36,-40-14*f,5-26*f},
              {34,-33-8*f,4-28*f}},5.38f,j%2?0x80533f:0x794c3a);
    }
    for(int j=0;j<5;++j) {
        float f=j/4.f;
        yarn({{-13,-78-12*f,24-17*f},{-21,-73-13*f,30-23*f},
            {-28-7*f,-63-14*f,28-28*f},{-31-8*f,-51-9*f,24-27*f},
            {-32-9*f,-44-6*f,21-26*f},{-35-4*f,-37-4*f,15-23*f},
            {-33-3*f,-29,11-15*f}},4.35f,0x784d39);
    }
    // A pair of narrow eyebrows peeks through the hooked forelocks.
    for(float d:{-1.f,1.f}) {
        P a=at({d*11,-57,35}),b=at({d*15,-58.8f,34.5f}),c=at({d*20,-57,33});
        capsule(a,b,1.22f,1.94f,0x553328);
        capsule(b,c,1.94f,.96f,0x5f3c2e);
    }
    yarn({{-17,-81,24},{-10,-71,36},{-2,-66,39},{7,-62,39},{9,-57,40},{6,-54,40},{1,-55,39},{0,-59,38}},1.97f,0x79503c);
    yarn({{-21,-80,22},{-22,-72,31},{-19,-67,37},{-12,-63,38},{-10,-60,39},{-13,-58,39},{-16,-60,38}},1.87f,0x80533f);
    yarn({{-25,-71,25},{-26,-62,31},{-26,-56,34},{-23,-54,35},{-22,-58,36}},1.76f,0x6b4333);
    for(float d:{-1.f,1.f}){
        float farSide=smooth((-turn.yaw(at({d,0,0})-at({})).z-.22f)/.39f);
        // Tuck the trailing end behind the jaw with the rest of the
        // far lock. Its tip must not trace a stray line below the chin.
        auto point=[&](float x,float y,float z){
            float tuck=farSide*smooth((y+29)/23);
            return P{d*(x-5*tuck),y-9*tuck,z-farSide*20*smooth((z-9)/9.f)-12*tuck};
        };
        yarn({point(30,-64,15),point(35,-54,20),point(34,-42,19),point(32,-33,20),
              point(29,-26,22),point(26,-26,24),point(25,-30,24)},2.18f,0x694336,.39f);
        yarn({point(34,-59,14),point(38,-45,12),point(36,-34,13),point(34,-25,15),
              point(37,-18,22),point(33,-12,26),point(30,-5,22),point(32,.8f,24),point(36,1.6f,31)},3.83f,0x714936,1);
        part(PixelArt::Skin);
        oval(at(point(36,-31,-1)),{6.35f,9.2f,7.6f},0xf3c3ac);
        oval(at(point(40,-32,-1)),{2.8f,4.8f,4.9f},0xdeaa91);
        part(PixelArt::Filigree);
        // A gold bezel with three separate drops. The stud follows the
        // earlobe, while the fine chains hang in world space (34.8 s).
        P ear=at(point(40.7f,-22.8f,4.4f-5*farSide));
        P normal=(at({d,0,.32f})-at({})).normal();
        P along=(at({-.32f*d,0,1})-at({})).normal();
        P down=(at({0,1,0})-at({})).normal();
        auto bead=[&](P p,float size,unsigned hue){oval(p,{size,size,size},hue);};
        P stud=ear+normal*1.65f;
        bead(ear,4.1f,0xb08a5d);
        for(int n=0;n<12;++n){
            float a=n*tau/12;
            bead(stud+(along*std::sin(a)+down*std::cos(a))*3.55f,1.26f,0xffefd4);
        }
        bead(stud+normal*1.08f,2.49f,0xa68861);
        bead(stud+normal*1.88f,1.93f,0xf8efd9);
        bead(stud+normal*3.5f-down*.61f, .68f,0xffffff);
        float sway=.42f*swing+.115f*lag;
        // Behind the far cheek the chains pass under the back curls.
        // Their tips must not form a second fringe below the lower lip.
        P tuck=(at({0,-13,-17})-at({}))*farSide;
        for(int j=-1;j<=1;++j){
            P hook=stud+down*3.18f+along*(j*1.94f);
            P drop=hook+P{sway-.96f*d,15.45f-.85f*std::abs(j),2.1f}+along*(j*2.37f+2.6f)+tuck;
            thread(hook,drop,.44f,0xe2c295);
            bead(drizzle::lerp(hook,drop,.44f),1.32f,0xfff4dd);
            bead(drizzle::lerp(hook,drop,.58f),1.06f,0xffedd5);
            bead(drop,1.66f,0xfff7ed);
            bead(drop+P{0,1.88f,0},.68f,0xceac7e);
        }
        part(PixelArt::Hair);
    }
    chuqingHat(r);
}

void Model::chuqingDaisy(P center,P normal,float radius,bool golden) {
    P right=normal.cross(std::abs(normal.y)<.94f?P{0,1,0}:P{1,0,0}).normal();
    P down=right.cross(normal);
    normal=normal.normal();
    auto p=[&](float x,float y,float z){return center+(right*x+down*y+normal*z)*radius;};
    int count=radius<8?8:11;
    for(int i=0;i<count;++i){
        float a=i*tau/count,b=std::cos(a),s=std::sin(a);
        auto tip=[&](float t,float w,float h){return p(t*b-s*w,t*s+w*b,h);};
        float lengthFactor=1+.054f*std::sin(a*7+.83f);
        if(radius>=8.3f && !golden) {
            // Rounded silk petals with a raised spine and curled tips.
            auto petal=[&](int j,float d) {
                constexpr float v[]{.14f,.4f,.7f,.88f,.98f,1.f};
                constexpr float width[]{.035f,.111f,.179f,.144f,.081f,0};
                return tip(v[j]*lengthFactor,d*width[j],.07f+.16f*std::sin(v[j]*2.5f)+.11f*v[j]*s
                    -.065f*std::abs(d)+.045f*std::sin(a*4.35f));
            };
            for(float d:{1.f,-1.f})for(int j=0;j<5;++j){
                unsigned hue=mixRGB(0xd3ba86,d>0?0xfffef2:0xf4efdc,smooth(j*.46f));
                facet(petal(j,0),petal(j,d),petal(j+1,0),hue);
                facet(petal(j+1,0),petal(j,d),petal(j+1,d),hue,.97f);
            }
        } else {
            P root=tip(.13f,0,0),fold=tip(.68f,0,.17f),end=tip(lengthFactor,0,.1f);
            for(float d:{-1.f,1.f}){
                P mid=tip(.62f,d*.195f,.12f),outer=tip(.91f,d*.128f,.13f);
                unsigned hue=golden?(d>0?0xffedaf:0xffba57):(d>0?0xfffdf2:0xede4cc);
                facet(root,mid,fold,hue,.92f);facet(mid,outer,fold,hue);
                facet(outer,end,fold,hue,1.07f);
            }
        }
    }
    float w=radius*.289f;
    oval(center+normal*(.17f*radius),{w,w,w},golden?0xfffcd0:0xce8818);
    oval(center+normal*(.365f*radius),{.6f*w,.6f*w,.6f*w},golden?0xffffff:0xf6c130);
}

void Model::chuqingHat(const Rig& r) {
    auto hat=drizzle::hat(r,chaseAge);
    auto at=[&](P p){return hat.at(p);};
    part(PixelArt::Hat);
    struct Row {float radius,y,row;};
    constexpr Row crown[]{{0,-44,0},{9,-43.7f,9},{18,-42.7f,18},{26,-40.8f,27},{33,-37,36},
        {38,-31,44},{41,-23,52},{42,-14,61},{43,1,76}};
    surface<56>(int(std::size(crown)),qingStraw,[&](int j,float x,float z){
        auto q=crown[j];
        return drizzle::uv(at({x*q.radius,q.y,z*q.radius}),q.row,(x+.65f*z)*q.radius,.954f);
    },56,true);
    surface<56>(13,0xe3e1d3,[&](int j,float x,float z){
        float fold=std::sin(j*2.62f+.53f*x);
        float y=-19+1.65f*j+.9f*x;float radius=42.4f+.145f*j+.39f*fold;
        return Mapped{at({x*radius,y,z*radius}),0,0,.95f+.042f*fold};
    },56,true);
    // Return along the underside of the rolled lip. The outward edge
    // lifts at the front and falls gently at the back.
    constexpr Row brim[]{{39,0,0},{46,-.5f,7},{52,-2.3f,13},{58,-4,19},{62,-4.6f,23},
        {65,-4.35f,26},{68,-3.4f,29.2f},{70,-1.65f,32},{71.5f,1,35},{72.25f,4.6f,38.7f},
        {72,8,42},{70.85f,11.65f,45.8f},{68.6f,15,49.8f},{65.7f,17.2f,53.5f},
        {62,18,57.3f},{58,17.4f,61.4f},{54,15.2f,66},{50,11.4f,71.5f},{45,8,77.6f},{38,5,85}};
    surface<72>(int(std::size(brim)),qingStraw,[&](int j,float x,float z){
        auto q=brim[j];
        float lift=drizzle::brimLift(q.radius,x,z);
        float light=.92f+.09f*smooth((j-3.f)/4)-.24f*smooth((j-8.f)/6)-.16f*smooth((j-13.f)/5);
        return drizzle::uv(at({x*q.radius,q.y+lift,z*q.radius}),q.row,(x+.65f*z)*q.radius,light);
    },72,true);
    part(PixelArt::Filigree);
    // Translucent-looking folded ivory bow. Two split tails flutter
    // separately behind the crown and follow the running phase.
    float wave=std::sin(stageTime*3.8f)+2*r.gait.weight*std::sin(tau*r.gait.foot[0].phase);
    for(float d:{-1.f,1.f}){
        for(int loop=0;loop<2;++loop) {
            auto strip=[&](float t,float s){
                float spread=std::sin(3.14159265f*t);
                P knot{9,-6,-47};
                P p=loop?P{d*(9+18*t+wave*t*t)+s*(4+4*t),2+25*t-std::abs(s)*4*t*t,
                         -13-23*std::sin(t*2)-6*t*t*wave+2*s}:
                         P{d*(35*spread+4*t),-19*spread+s*(4+9*spread),-12*std::sin(t*tau)+5*s};
                return at(knot+p);
            };
            for(int j=0;j<12;++j) {
                float a=j/12.f,b=(j+1)/12.f;
                for(float s:{-1.f,1.f}){
                    auto color=s<0?0xe3e6d5:0xb8c6b9;
                    facet(strip(a,s),strip(a,0),strip(b,0),color);
                    facet(strip(a,s),strip(b,s),strip(b,0),color,.93f);
                    thread(strip(a,s),strip(b,s),.55f,0xfff9e4);
                }
            }
        }
    }
    oval(at({9,-7,-49}),{7,7,7},0xf7f1da);
    leaf(at({29,-8,56}),at({3,-11,50}),hat.y*4.65f,0x557033);
    leaf(at({36,-5,55}),at({17,-12,53}),hat.y*3.1f,0x6d823a);
    leaf(at({57,4,53}),at({48,13,63}),hat.x*4.6f,0x516532);
    leaf(at({63,11,45}),at({71,23,41}),hat.x*2.9f,0x68833b);
    // The front cluster follows the slope of the crown. One blossom
    // hangs over the brim. The lower cluster faces the camera at 44 s.
    for(float d:{1.f,-1.f}){
        for(int i=0;i<8;++i){
            float angle=(d>0?.48f:2.09f)+.18f*i;
            float delta=i%2?.32f:(d>0?-.37f:-.17f);
            P a=at({d*44*std::sin(angle),-4,44*std::cos(angle)});
            P b=at({d*66*std::sin(angle+delta),-5+5*std::sin(angle*3),66*std::cos(angle+delta)});
            leaf(a,b,hat.y*4.6f,0x607839);
        }
    }
    for(auto f:drizzle::hatFlowers) {
        P e=hat.x*f.n.x+hat.y*f.n.y+hat.z*f.n.z;
        chuqingDaisy(at(f.p),e.normal(),f.radius);
    }
}
