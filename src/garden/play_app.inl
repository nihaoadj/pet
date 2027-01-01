// All state here is private to this App. The coordinator sees only
// invitation, contact and completion receipts, never mouse samples.
    play::Round round;
    play::Stage stage;
    play::Overlay props;
    std::unique_ptr<family::Hug> hug;
    bool inHug()const{return act.mode==play::Mode::Hug && act.started;}
    bool bodyPress=false;
    float settling=0;
    play::Point returnFrom{};
    play::Pose returning{};
    bool playing()const{return act.mode!=play::Mode::None;}
    play::Point pointer(POINT p)const{
        return {float(p.x-pet.x)/size,float(p.y-pet.y)/size};
    }
    void sendReply(uint64_t id,Feedback what,play::Point contact={}){
        if(!id || !port || !shared)return;
        companion::Event event{Request::Response,id,int(what)};
        event.ids=shared->ids;event.status=reported;
        if(what==Feedback::Grip){
            event.status.x=int(std::round(pet.x+size*contact.x));
            event.status.y=int(std::round(pet.y+size*contact.y));
        }
        port->send(event);
    }
    void releasePlay(){
        if(!round.captured())return;
        round.held=-1;
        if(GetCapture()==hwnd)ReleaseCapture();
    }
    void endPlay(){
        if(inHug()){
            if(hug && ready){
                auto stop=hug->destination();
                pet.x=stop.x;pet.y=stop.y;
                pet.constrain(area,size);
                // Move the hidden native window before its first idle
                // frame, so the old desktop location cannot flash.
                SetWindowPos(hwnd,nullptr,int(pet.x),pet.y,0,0,
                             SWP_NOSIZE|SWP_NOACTIVATE|SWP_NOZORDER);
                SetTimer(hwnd,persist,650,nullptr);
            }
            if(ready && !hidden)ShowWindow(hwnd,SW_SHOWNOACTIVATE);
            hug.reset();
            return;
        }
        if(!round.finished && round.pose.weight>0 && !down && onDesk()){
            settling=.38f;returnFrom=round.offset;returning=round.pose;
            returning.prop=play::Prop::None;
        }
        releasePlay();props.close();round={};stage={};
    }
    void playUp(){
        bool throwing=round.captured() && round.mode==play::Mode::Ball;
        round.release(pointer(cursor()),secondsNow());
        if(throwing)reply(Feedback::Throw);
        if(GetCapture()==hwnd)ReleaseCapture();
    }
    void startPlay(){
        clearTouch();settling=0;
        quick.close();speech.hide();
        if(inHug()){
            if(act.first==int(slot)){
                const auto& emma=act.actors[0];
                auto box=[](const companion::Presence& a){
                    return family::Square{a.x-a.size/2,a.y-a.size/2,a.size};
                };
                family::Approach path(area,box(emma),box(act.actors[1]));
                hug=std::make_unique<family::Hug>(path);
                if(!hug->open(hwnd,costumeFrom(emma.costume),BYTE(prefs.opacity*255/100))){
                    stopAct();return;
                }
                ShowWindow(hwnd,SW_HIDE);
                reply(Feedback::Shown);
            }else actStage=1; // Keep Leo visible until Emma has presented both layers.
            return;
        }
        round.start(act.mode,unsigned(act.id)^GetTickCount()^unsigned(slot*7919),
                    {float(area.left-pet.x)/size,float(area.right-pet.x)/size,float(area.top-pet.y)/size});
        stage={};
        if(play::theatre(act.mode)){
            auto actor=[&](int i){
                const auto& a=act.actors[i];
                return play::Actor{{float(a.x),float(a.y)},float(a.size),a.costume};
            };
            stage.setup(actor(0),actor(1),act.second==int(slot),
                        {float(area.left),float(area.top)},{float(area.right),float(area.bottom)});
        }
        if(act.milestone){
            stage.level=act.milestone;stage.recipe=act.fromBook?act.recipe:-1;
        }
        actStage=0;
    }
    void advanceHug(double dt){
        if(!onDesk() || (shared && shared->remaining) || garden.scene!=Scene::Idle ||
           (GetAsyncKeyState(VK_ESCAPE)&0x8000)){
            stopAct();return;
        }
        if(hug && !actStage && !hug->tick(float(dt))){
            if(!hug->finished()){stopAct();return;}
            actStage=1;reply(Feedback::Done);
        }
    }
    void showGift(){
        const auto& s=*shared->state;
        std::wstring line;
        switch(act.milestone){
        case 1:line=L"这一周，谢谢你来陪我。";break;
        case 2:line=L"相伴三十天，花环给你！";break;
        case 3:line=act.fromBook?L"把你收藏的蛋糕画下来啦。":L"一百天了，送你一幅花。";break;
        default:
            line=L"在一起的第 "+std::to_wstring(std::max(1,shared->day-s.firstDay+1))+L" 天。";
            for(const auto& day:s.days)if(!day.entries.empty()){
                auto text=companion::memory(day.entries.front());
                if(text.size()<=19){line=L"还记得吗？"+text;break;}
            }
        }
        speech.say(hwnd,line.c_str(),4.5);
    }
    void advancePlay(double dt,POINT pt){
        if(settling>0){
            settling=garden.scene==Scene::Idle && !reaction.active() && !down && !hidden && !pass?
                std::max(0.f,settling-float(dt)):0;
        }
        if(!playing() || !act.started || actStage)return;
        if(!onDesk() || hasFocus() || garden.scene!=Scene::Idle || (GetAsyncKeyState(VK_ESCAPE)&0x8000)){
            stopAct();return;
        }
        if(round.captured()){
            int key=GetSystemMetrics(SM_SWAPBUTTON)?VK_RBUTTON:VK_LBUTTON;
            if(!(GetAsyncKeyState(key)&0x8000))playUp();
            else round.move(pointer(pt),secondsNow());
        }
        if(play::game(act.mode)){
            bool captured=round.captured();
            round.tick(float(dt));
            if(captured && !round.captured() && GetCapture()==hwnd)ReleaseCapture();
            if(round.line){speech.say(hwnd,round.line,2.2);round.line=nullptr;}
        }else{
            auto now=companion::awakeTime();
            stage.sample(round,float(now-act.startMs)*.001f,act.handoffMs?float(now-act.handoffMs)*.001f:-1.f);
        }
    }
    void applyPlay(Frame& frame,double& x,double& y){
        if(playing()){
            frame.playPose=round.pose;
            x+=round.offset.x*size;y+=round.offset.y*size;
        }else if(settling>0 && garden.scene==Scene::Idle && !down && !reaction.active()){
            float mix=play::ease(settling/.38f);
            frame.playPose=returning;frame.playPose.weight*=mix;
            x+=returnFrom.x*mix*size;y+=returnFrom.y*mix*size;
        }
    }
    void presentedPlay(POINT pos,BYTE opacity){
        if(!playing() || !act.started || actStage)return;
        auto palms=surface.artist.palms();
        auto adjust=pointer(pos)-round.offset;
        for(auto& hand:palms.hand)hand=hand+adjust;
        round.presented(palms);
        if(act.mode==play::Mode::Flower && !stage.role && !act.handoffMs)
            stage.token=round.palms.hand[stage.facing>0];
        play::Sprites sprites;
        sprites.sample(round,stage);
        if(!props.show(hwnd,{LONG(std::round(pet.x)),pet.y},size,opacity,sprites)){stopAct();return;}
        if(act.milestone && !stage.shown && round.pose.appear>=1 && round.pose.weight>=1){
            stage.shown=true;reply(Feedback::Shown);showGift();
        }
        if(act.mode==play::Mode::Flower && !stage.gripped && round.elapsed>=3.48f){
            stage.gripped=true;
            int hand=(stage.role?-stage.facing:stage.facing)>0;
            sendReply(act.id,Feedback::Grip,round.palms.hand[hand]);
        }
        if(round.finished){
            actStage=1;
            bool incomplete=(play::game(act.mode) && !round.count) || (act.milestone && !stage.shown);
            reply(incomplete?Feedback::Abort:Feedback::Done);
        }
    }
