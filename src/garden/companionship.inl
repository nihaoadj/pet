// App-side presentation. All progression is owned by the desktop thread.
    using Request=companion::Action;
    using Feedback=companion::Reply;
    using Act=companion::Act;
    companion::Port* port=nullptr;
    std::shared_ptr<const companion::View> shared;
    companion::Presence reported;
    companion::Journal journal;
    unsigned diaryPage=0;
    Scene afterDiary=Scene::Idle;
    study::Panel badge,lessons;
    bool concluding=false,wasNear=false,caught=false,celebrateStudy=false;
    double caughtAt=-10;
    uint64_t currentRound=0;

    struct Offer {
        int number=0;
        float x=0,y=0,width=0;
        bool click=false;
        int64_t due=0;
    } pending;
    struct Portion {
        uint64_t id=0;
        int swallowed=0;
        double age=0;
        feeding::Serving serving;
        bool paused=false;
        Appetite before=Appetite::Normal;
    } plate;
    int offerSerial=0;
    companion::Encounter act;
    int actStage=0;
    touch::Hit pressedPart{};
    touch::Gesture reaction{};
    HandGuide guide{};
    touch::Sequence touches{};
    touch::Voice replies{};
    bool touchLocked=false,quiet=false,wasReader=false,giftHover=false;
    double heldAt=0,centerDue=0,stageAge=0,afterFocus=0,giftClick=0,affectUntil=0;
    int affection=-1;
    Status external=Status::Idle;
    double externalUntil=0;
    bool celebrate=false;
    bool hasFocus() const {return !garden.isLeo() && shared && shared->remaining>0;}
    bool reading() const {
        return !garden.asleep() && hasFocus() && !shared->session.rest && shared->people[slot].readable &&
               shared->session.jobs[slot]!=study::None;
    }
    bool onDesk() const {return !hidden && !pass && !surface.artist.custom();}
    bool familyReady() const {
        return onDesk() && garden.scene==Scene::Idle && !down && !modal && !quiet && !act.id &&
            !plate.id && !pending.number && !settling && !reaction.active() && !journal.visible() &&
            !speech.active() && !news.visible() && !(shared && shared->remaining>0);
    }
    void report(){
        if(!port || !ready)return;
        companion::Presence p;
        p.awake=!garden.isLeo() && !hidden && !surface.artist.custom() && !garden.asleep() && garden.scene!=Scene::Still;
        p.roam=!garden.isLeo() && pet.roam;
        p.costume=prefs.costume;
        p.working=external!=Status::Idle && externalUntil>secondsNow();
        const bool entry=costumeScene(garden.scene);
        p.readable=p.awake && !pass && !dragged && !garden.flying() && !entry &&
                   garden.scene!=Scene::Offer && garden.scene!=Scene::Jump && garden.scene!=Scene::Land;
        p.ready=p.readable && !down && !modal && !plate.id && !pending.number && !act.id && !reading()
             && garden.scene==Scene::Idle && !p.working;
        p.free=p.ready && !reaction.active() && !quiet && !journal.visible() && !speech.active() && !news.visible();
        const bool family=familyReady() && !p.working;
        p.hugReady=family && !quick.visible();
        if(p.ready || family){
            p.x=int(std::round(pet.x))+size/2;p.y=pet.y+size/2;p.size=size;
            p.monitor=reported.size && reported.x==p.x && reported.y==p.y?reported.monitor:
                uintptr_t(MonitorFromPoint({p.x,p.y},MONITOR_DEFAULTTONEAREST));
        }
        if(!(reported==p)){
            companion::Event e{Request::Presence};
            e.status=p;if(port->send(e))reported=p;
        }
    }
    void initCompany(){
        snacks.slot=slot;
        touches.seed=GetTickCount()^(0x9e3779b9u*unsigned(slot+1));
        snacks.bookmark=[this](int recipe,bool favorite){
            port->send({Request::Bookmark,0,int(favorite),recipe});
        };
        snacks.request=[this](Food food,int recipe,unsigned mask,bool together,float x,float y,float d,bool click){
            if(!shared){snacks.cancel(garden);return;}
            pending={++offerSerial,x,y,d,click,companion::awakeTime()+3000};
            companion::Event order{Request::Feed,uint64_t(pending.number),int(together),recipe,food,mask,shared->ids};
            // Offer temporarily clears the idle presence, including its x.
            order.status.x=int(pet.x)+size/2;
            if(!port->send(order)){
                snacks.cancel(garden);pending={};
            }
        };
    }
    void holdMeal(){
        if(!plate.id || plate.paused || garden.scene!=Scene::Eat)return;
        plate.age=pet.pose.age;plate.serving=garden.serving;plate.paused=true;
        garden.play(Scene::Idle);snacks.follow(hwnd,garden,size);
    }
    void resumeMeal(){
        if(!plate.id || !plate.paused || hidden || surface.artist.custom() || reading() ||
           down || modal || act.id || afterFocus>0)return;
        if(garden.scene!=Scene::Idle && !(garden.scene==Scene::Read && garden.status==Status::Working))return;
        garden.serving=plate.serving;
        garden.serving.external=false;
        garden.serving.resumeAge=float(plate.age);
        garden.play(Scene::Eat);pet.pose.age=plate.age;plate.paused=false;
    }
    void admit(const companion::Notice& n){
        bool host=n.index==0;
        bool valid=onDesk() && !reading() && !plate.id && !down && !modal &&
            (host?(pending.number==n.value && garden.scene==Scene::Offer):garden.canFeed() && !act.id);
        if(valid){
            if(!host){
                valid=garden.offer();
                garden.select(n.food);
            }
            garden.serving.recipe=n.recipe;
            garden.serving.people=n.people;
            garden.serving.index=n.index;
            garden.serving.leftGuests=n.leftGuests;
            valid=valid && (host?garden.feed(pending.x,pending.y,pending.width,pending.click):
                            garden.feed(.5f,.43f,.115f,true));
        }
        if(!valid){
            port->send({Request::Leave,n.id});
            if(host && pending.number==n.value)snacks.cancel(garden);
        } else {
            plate={};plate.id=n.id;plate.before=n.before;
            speech.hide();
        }
        if(host && pending.number==n.value)pending={};
    }
    void consume(){
        if(!plate.id || plate.paused)return;
        const bool end=garden.scene!=Scene::Eat;
        auto& s=garden.serving;
        const int eaten=end?feeding::bites(s.food,s.people):garden.frame().meal().bites;
        while(plate.swallowed<eaten){
            if(!port->send({Request::Swallow,plate.id,plate.swallowed+1}))return;
            ++plate.swallowed;
        }
        if(end){
            bool liked=shared && shared->state->likes(s.food,s.recipe);
            std::wstring line=treats[int(s.food)].reply;
            if(s.food==Food::MilkTea){
                if(s.people>1)line=L"和大家一起喝的奶茶，格外香呢。";
                else if(liked)line=L"你记得我爱喝珍珠奶茶呀！";
            }else if(plate.before==Appetite::Full)
                line=s.people>1?L"吃饱啦，和大家分着吃真开心。":L"肚子饱饱的，谢谢你还惦记着我。";
            else if(plate.before==Appetite::Hungry)
                line=liked?L"正饿着呢，还是我喜欢的味道！":L"刚才肚子还咕咕叫呢，谢谢你。";
            else if(liked)line=s.food==Food::Cake?L"你记得我喜欢的搭配呀！":L"是我最爱的草莓！";
            else if(s.food==Food::Cake && shared){
                for(auto& d:shared->state->days)for(auto& e:d.entries)
                    if(e.kind==companion::Kind::Meal && e.detail==int(s.food) && e.recipe==s.recipe &&
                        (d.day<shared->day || e.count>1))line=L"我还记得这个味道。";
            }
            if(!quiet && !s.index)speech.say(hwnd,line.c_str());
            plate={};
            if(celebrate && !quiet){garden.play(Scene::Cheer);speech.say(hwnd,L"又开了一朵花！");}
            celebrate=false;
        }
    }
#include "play_app.inl"
    void reply(Feedback result){
        sendReply(act.id,result);
    }
    void stopAct(bool cancel=true){
        if(!act.id)return;
        if(cancel || (act.milestone && act.started && !stage.shown))reply(Feedback::Abort);
        if(playing())endPlay();
        if(act.started){garden.play(Scene::Idle);speech.hide();}
        act={};giftHover=false;
    }
    void finishDiary(bool immediate){
        if(!garden.student.diary)return;
        garden.student.diary=false;
        if(reading())return; // The lesson is still selected, including its pause state.
        if(!immediate && garden.scene==Scene::Read){
            garden.student.close();concluding=true;celebrateStudy=false;
        }else{
            garden.focused=false;
            if(garden.scene==Scene::Read)garden.play(Scene::Idle);
            afterDiary=Scene::Idle;
        }
    }
    void interrupt(){
        clearTouch();
        if(journal.visible()){journal.close();finishDiary(true);}
        if(concluding){concluding=false;garden.focused=false;afterDiary=Scene::Idle;}
        stopAct();
        if(pending.number){pending={};snacks.cancel(garden);}
        holdMeal();
    }
    void present(Food food,const std::wstring& message){
        garden.serving={};garden.serving.food=food;garden.serving.recipe=act.recipe;
        garden.play(Scene::Present);speech.say(hwnd,message.c_str());
    }
    void nextStage(){
        stageAge=0;
        if(act.reunion && actStage==0){
            garden.play(Scene::Puzzled);++actStage;return;
        }
        if(act.reunion && actStage==1){
            garden.perform(Scene::Run,area,size);
            ++actStage;return;
        }
        actStage=3;
        bool first=act.first==int(slot);
        switch(act.type){
        case Act::Reunion:garden.play(Scene::Gift);speech.say(hwnd,L"回来啦！我给你留了一朵花。");break;
        case Act::Cake:{
            auto fruit=ingredients[0][ingredient(act.recipe,0)];
            present(Food::Cake,act.fromBook?std::wstring(L"你收藏的")+fruit+L"蛋糕，尝一口吗？":L"回来啦，这份蛋糕是给你的。");break;
        }
        case Act::Berry:present(Food::Strawberry,L"刚摘的草莓，给你一颗。");break;
        case Act::Water:present(Food::Milk,L"给你一杯水，歇一歇吧。");break;
        case Act::Flowers:garden.play(Scene::Gift);speech.say(hwnd,L"这朵小花送给你。");break;
        case Act::Night:garden.play(Scene::Yawn);speech.say(hwnd,L"哈欠……晚安，做个好梦。");break;
        case Act::Hello:garden.play(first?Scene::Wave:Scene::Nod);break;
        case Act::Dance:garden.play(Scene::Dance);break;
        case Act::Share:
            if(first)present(Food::Strawberry,L"分你一颗！");
            else garden.play(Scene::Beckon);
            break;
        default:break;
        }
        reply(Feedback::Shown);
    }
    void animateAct(double dt){
        if(!act.started || playing())return;
        stageAge+=dt;
        if((actStage==1 || actStage==2) && garden.scene==Scene::Idle){nextStage();return;}
        if(actStage!=3)return;
        if(act.gift()){
            if(stageAge>=15.5 && garden.scene==Scene::Present){
                garden.play(Scene::Retract);speech.hide();giftHover=false;
            }
            if(garden.scene==Scene::Idle)stopAct();
            return;
        }
        if(act.type==Act::Share && act.second==int(slot) && stageAge<3 &&
           garden.scene==Scene::Idle)present(Food::Strawberry,L"谢谢你呀。");
        if(garden.scene==Scene::Present){
            const double withdraw=act.type==Act::Water?2.7:act.first==int(slot)?1.6:4.2;
            if(stageAge>=withdraw)garden.play(Scene::Retract);
        }
        if(garden.scene==Scene::Idle){
            reply(Feedback::Done);actStage=4;
        }
    }
    void applyExternal(){
        if(quiet)return;
        const double left=externalUntil-secondsNow();
        if(left<=0 || external==Status::Done)external=Status::Idle;
        if(garden.status!=external)garden.notify(external,left);
    }
    void learn(){
        auto& s=shared->session;
        garden.student.start(s.jobs[slot],unsigned(s.id*7919+slot*5039+pet.pose.time*1000));
        garden.student.select(s.jobs[slot],s.mode(slot),s.paused);
        garden.focused=true;garden.play(Scene::Read);
        currentRound=s.id;
    }
    int clockBottom() const {
        return pet.y+int(std::round(surface.artist.studyTop()*size));
    }
    void focusChanged(bool active,bool readerNow){
        const auto& s=shared->session;
        if(active && (!quiet || afterFocus>0)){
            afterFocus=0;quiet=true;stopAct();speech.hide();
            if(garden.status!=Status::Idle)garden.notify(Status::Idle);
        }
        if(active && shared->reader==int(slot) && !hidden)
            badge.open(hwnd,shared,area,int(pet.x)+size/2,clockBottom());
        else if(active || wasReader || hidden)badge.close();
        if(!readerNow)lessons.close();
        if(wasReader && !readerNow && !garden.student.diary){
            if(!active && garden.scene==Scene::Read && garden.focused && !hidden){
                garden.student.close();concluding=true;
                celebrateStudy=shared->finishing;
                afterFocus=shared->finishing?5.6:2.5;
            }else{
                garden.focused=false;
                if(garden.scene==Scene::Read)garden.play(Scene::Idle);
            }
        }
        if(readerNow && (!wasReader || s.id!=currentRound)){
            interrupt();concluding=false;celebrateStudy=false;
            learn();
        }
        if(readerNow){
            garden.groupStudy=std::count_if(shared->people.begin(),shared->people.end(),
                [](const companion::Presence& p){return p.readable;})>3;
            garden.student.select(s.jobs[slot],s.mode(slot),s.paused);
            if(s.slacker!=int(slot))caught=false;
        }
        wasReader=readerNow;
        if(!active && !afterFocus && quiet){quiet=false;applyExternal();}
    }
    void catchStudent(){
        if(caught || !reading() || shared->session.slacker!=int(slot))return;
        caught=true;caughtAt=secondsNow();garden.student.caught();
        port->send({Request::Catch,shared->session.id});
        if(shared->session.diversion==study::Phone)speech.say(hwnd,L"我、我在查资料！");
    }
    void chooseLesson(){
        if(!reading())return;
        if(shared->session.slacker==int(slot)){catchStudent();return;}
        if(secondsNow()-caughtAt<.72)return;
        lessons.open(hwnd,shared,area,int(pet.x)+size/2,pet.y+size/4,shared->session.jobs[slot]);
    }
    void studyInput(UINT key){
        const auto& s=shared->session;
        if(key<=study::lessons && reading())port->send({Request::Lesson,s.id,int(key)});
        if(key==study::Pause || key==study::Resume)port->send({Request::Pause,s.id,int(key==study::Pause)});
        if(key==study::More)port->send({Request::Extend,s.id});
        if(key==study::Stop)port->send({Request::Focus,s.id,0});
        if(key==study::Again && !hasFocus())port->send({Request::Focus,0,1,shared->state->lastMinutes});
        if(key==study::Rest && !hasFocus())port->send({Request::Rest});
    }
    void receiveCompany(){
        if(!ready || !port)return;
        std::vector<companion::Notice> messages;
        auto v=port->receive(messages);
        bool repaint=!messages.empty();
        const bool games=quick.current()==interaction::Playroom;
        const bool familyPage=hasHugButton(quick.current());
        // Position-only updates from other walking pets need no panel redraw.
        bool updatePanel=quick.visible() && (repaint || (v && v!=shared &&
            (!shared || v->state!=shared->state || v->day!=shared->day || v->ids!=shared->ids ||
             ((games || familyPage) &&
              (v->playBusy!=shared->playBusy || v->people[slot].free!=shared->people[slot].free ||
               (familyPage && (v->partner(int(slot))!=shared->partner(int(slot)) ||
                v->familyCostume(int(slot))!=shared->familyCostume(int(slot)))))) ||
             v->session.id!=shared->session.id || v->session.paused!=shared->session.paused ||
             v->session.minutes!=shared->session.minutes || v->reader!=shared->reader ||
             (v->remaining>0)!=(shared->remaining>0) || v->people[slot].readable!=shared->people[slot].readable)));
        bool bloom=!garden.isLeo() && updatePanel && v && shared && v->state->level!=shared->state->level;
        if(garden.isLeo())shared=std::move(v);
        else if(v && v!=shared){
            const bool wasQuiet=quiet;
            shared=std::move(v);
            auto& s=*shared->state;
            bool trayChanged=snacks.available!=shared->available || snacks.favorites!=s.favorites ||
                snacks.satiety!=s.satiety || snacks.reserved!=shared->reserved ||
                snacks.recipe!=s.recipe || snacks.favoriteFood!=s.favored || snacks.favoriteRecipe!=s.favoredRecipe;
            for(int i=0;i<8;++i){
                auto name=shared->ids[i] && !isLeo(shared->people[i].costume)?
                    roleNames[costumeIndex(shared->people[i].costume)]:L"";
                if(snacks.names[i]!=name){snacks.names[i]=name;trayChanged=true;}
            }
            if(trayChanged){
                snacks.available=shared->available;
                snacks.satiety=s.satiety;snacks.reserved=shared->reserved;
                snacks.favorites=s.favorites;snacks.recipe=s.recipe;
                snacks.favoriteFood=s.favored;snacks.favoriteRecipe=s.favoredRecipe;
                snacks.invalidate();
            }
            journal.update(shared->state,shared->day,shared->revision);
            repaint|=wasQuiet!=hasFocus() || wasReader!=reading();
            if(shared->finishing)afterFocus=3.2;
            focusChanged(hasFocus(),reading());
        }
        for(auto& n:messages){
            using Effect=companion::Effect;
            if(garden.isLeo() && n.encounter.mode!=play::Mode::Hug && n.effect!=Effect::PlayRefused)continue;
            switch(n.effect){
            case Effect::Begin:admit(n);break;
            case Effect::Hunger:
                if(shared && shared->state->care && appetite(shared->state->satiety)==Appetite::Hungry &&
                   reported.free && onDesk() && !quiet && !down && !modal && !plate.id && !act.id &&
                   !hasFocus() && garden.scene==Scene::Idle && !speech.active() && !journal.visible())
                    hungerLine();
                break;
            case Effect::Refuse:
                if(n.id!=uint64_t(pending.number))break;
                pending={};snacks.cancel(garden);
                if(!hidden)speech.say(hwnd,L"等大家空下来再一起吃吧。");
                break;
            case Effect::Stop:
                if(plate.id==n.id){
                    if(!plate.paused)garden.play(Scene::Idle);
                    plate={};celebrate=false;
                }
                break;
            case Effect::Praise:
                if(n.recipe){
                    if(plate.id)celebrate=true;
                    else if(!hidden && !down && !quiet && !garden.asleep()){garden.play(Scene::Cheer);speech.say(hwnd,L"又开了一朵花！");}
                }
                break;
            case Effect::Finished:
                if(!hidden && shared && !hasFocus() && !garden.asleep()){
                    badge.open(hwnd,shared,area,int(pet.x)+size/2,clockBottom(),-1,true);
                    if(shared->session.rest && !down)garden.play(Scene::Stretch);
                }
                break;
            case Effect::Invite:
                if((n.encounter.mode==play::Mode::Hug?!reported.canHug():!reported.free) ||
                   down || modal || !onDesk() || plate.id || act.id || hasFocus() ||
                   (n.encounter.mode!=play::Mode::None && quick.visible()) || garden.scene!=Scene::Idle)
                    sendReply(n.id,Feedback::Abort);
                else {act=n.encounter;reply(Feedback::Ready);}
                break;
            case Effect::Perform:
                if(n.id==act.id && !down && onDesk() && !modal && !plate.id && !hasFocus() &&
                   (n.encounter.mode!=play::Mode::Hug || !quick.visible()) && garden.scene==Scene::Idle){
                    act=n.encounter;actStage=0;
                    if(playing())startPlay();
                    else nextStage();
                }else sendReply(n.id,Feedback::Abort);
                break;
            case Effect::Handoff:
                if(n.id==act.id && inHug() && act.second==int(slot)){
                    ShowWindow(hwnd,SW_HIDE);
                    reply(Feedback::Done);
                }
                if(n.id==act.id && act.mode==play::Mode::Flower){
                    act=n.encounter;
                    for(int i:{0,1})stage.grip[i]={float(act.grips[i].x),float(act.grips[i].y)};
                }
                break;
            case Effect::PlayRefused:
                if(onDesk() && !act.id)speech.say(hwnd,n.value==4?L"等我们都空闲了再抱抱吧。":
                    n.value==3?L"请让一位空闲的同伴靠近我。":
                    n.value==1?L"专注结束后再玩吧。":L"等我空下来再一起玩吧。");
                break;
            case Effect::End:
                if(n.id==act.id)stopAct(false);
                break;
            case Effect::WriteError:speech.say(hwnd,L"日记暂时没能保存，稍后会重试。");break;
            case Effect::BackupError:speech.say(hwnd,L"进度已保存，但每日备份失败了。");break;
            case Effect::TransferDone:transferResult(companion::Transfer(n.value));break;
            }
        }
        if(updatePanel)syncQuick(bloom);
        if(repaint)refresh();
    }

    touch::Hit hitPart(POINT pt) const {
        RECT bounds{};
        if(!onDesk() || !GetWindowRect(hwnd,&bounds))return {};
        return surface.artist.target(float(pt.x-bounds.left)/size,float(pt.y-bounds.top)/size);
    }
    void finishGuide(){
        if(!guide.moved)return;
        // A long lead must not consume the idle pause after landing.
        if(garden.scene==Scene::Idle)pet.pose.age=0;
        SetTimer(hwnd,persist,650,nullptr);
        guide.moved=false;
    }
    void clearTouch(){
        // Cancelling a pose must not turn its captured press into a drag.
        finishGuide();guide={};
        centerDue=0;reaction={};pressedPart={};replies.cancel();
    }
    bool touchBlocked() const {
        return plate.id || pending.number || garden.student.diary || journal.visible() || concluding ||
               garden.frame().feedingNow() || garden.scene==Scene::Jump || garden.scene==Scene::Land;
    }
    void armTouch(){
        guide={};
        if(centerDue)clearTouch();
        heldAt=secondsNow();touchLocked=false;replies.cancel();
        if(reaction.action==touch::Invite && replies.promptVisible(heldAt))speech.hide();
        pressedPart=hitPart(press);
        if(pressedPart.part==touch::Gift && (!act.gift() || actStage!=3))pressedPart={};
        if(pressedPart.part!=touch::Gift && act.id)stopAct();
        if(garden.occupied() && pressedPart.part!=touch::Gift)pressedPart={};
        if(twice || !pressedPart.interactive() || reading() || touchBlocked())return;
        if(garden.scene!=Scene::Idle)garden.play(Scene::Idle);
        reaction.begin(pressedPart,heldAt);
    }
    void previewTouch(){
        if(!down || dragged || touchLocked || twice || !pressedPart.canHold())return;
        const double now=secondsNow();
        if(now-heldAt<touch::threshold)return;
        if(reading()){touchLocked=true;catchStudent();return;}
        if(garden.scene!=Scene::Idle || touchBlocked())return;
        touchLocked=true;reaction.hold(pressedPart,now);
    }
    bool finishTouch(bool cancel){
        if(dragged)return false;
        const double now=secondsNow();
        if(pressedPart.part==touch::Gift && act.gift()){
            if(cancel || hitPart(cursor()).part!=touch::Gift){stopAct();return true;}
            reply(Feedback::Taken);act={};giftClick=now;
            garden.play(Scene::Accept);speech.say(hwnd,L"这一口，给你。");
            return true;
        }
        if(twice && now-giftClick<GetDoubleClickTime()*.001)return true;
        const bool wasHeld=touchLocked;
        finishGuide();
        touchLocked=false;
        if(wasHeld && !pressedPart.canHold())return true;
        if(cancel){reaction.end(now);replies.cancel();return true;}
        if(reading())return wasHeld; // short press still opens the lesson selector
        if(touchBlocked()){clearTouch();return true;}
        if(twice || !pressedPart.interactive())return false;
        if(garden.scene!=Scene::Idle || !reaction.active())return true;
        if(pressedPart.center() && now-heldAt<touch::threshold){
            // Keep the press feedback until the double-click window closes.
            // A second press or drag cancels the pending performance.
            centerDue=heldAt+GetDoubleClickTime()*.001;
            return true;
        }
        if(wasHeld && reaction.continuous()){
            const auto action=reaction.action;
            reaction.end(now);
            // Only a completed hold reaches the shared daily allowance.
            affection=pressedPart.part;affectUntil=now+10;
            if(port)port->send({Request::Touch,0,affection});
            replies.queue(touches,action,pressedPart.part,now,0);
        }else{
            const bool clap=reaction.offered;
            const auto action=clap?touch::Clap:touches.tap(pressedPart.part);
            reaction.change(action,pressedPart,now,clap?.09f:.17f);
            // Start motion immediately. A second click can still cancel the line.
            replies.queue(touches,action,pressedPart.part,now,clap?0:GetDoubleClickTime()*.001);
        }
        return true;
    }
    void tickTouch(double dt,POINT pt){
        if(!reaction.active() && !replies.pending && !down)return;
        const double now=secondsNow();
        if(reaction.active() && (garden.scene!=Scene::Idle || !onDesk() || reading() || touchBlocked()))
            clearTouch();
        if(centerDue && now>=centerDue){
            clearTouch();
            if(!down && !modal && !quick.visible() && !quiet && !act.id && !news.visible())
                garden.perform(garden.centerAction(touches.next()),area,size);
            return;
        }
        reaction.tick(now);
        previewTouch();
        if(reaction.action==touch::Hold || guide.step.weight>0){
            guide.advance(reaction,float(dt),pt.x-press.x-(pet.x-origin.x),pt.y-press.y,
                          pet.x,size,area.left,std::max(area.left,area.right-size));
        }else if(reaction.continuous()){
            const float scale=float(canvas)/size;
            reaction.follow((pt.x-press.x)*scale,(pt.y-press.y)*scale,float(dt));
        }
        if(!down && replies.pending && now>=replies.due){
            const bool invite=replies.waiting==touch::Invite;
            double lifetime=invite?touch::inviteTime-(now-reaction.started):3.1;
            if(!onDesk() || quiet || modal || reading() || quick.visible() || lifetime<.6 ||
               (speech.active() && replies.waiting!=touch::Clap) || touchBlocked() ||
               garden.scene!=Scene::Idle)replies.cancel();
            else if(auto text=replies.pop(now)){
                speech.say(hwnd,text,lifetime);
                if(invite)replies.promptUntil=now+lifetime;
            }
        }
    }
    void updateGesture(double dt,POINT pt){
        if(garden.student.diary){
            if(!journal.visible())finishDiary(false);
            else if(garden.scene!=Scene::Read){journal.close();finishDiary(true);}
            else if(diaryPage!=journal.pageTurns()){
                diaryPage=journal.pageTurns();garden.student.turnDiary();
            }
        }
        if(pending.number && (garden.scene!=Scene::Offer || companion::awakeTime()>pending.due)){
            pending={};snacks.cancel(garden);
        }
        if(afterFocus>0 && (afterFocus-=dt)<=0){
            afterFocus=0;quiet=hasFocus();applyExternal();
        }
        if(act.gift() && act.started && actStage==3 && garden.scene==Scene::Present){
            bool hover=hitPart(pt).part==touch::Gift;
            if(hover && !giftHover)speech.say(hwnd,L"尝一口");
            giftHover=hover;garden.serving.highlight=hover;
        }
        tickTouch(dt,pt);
        if(concluding && (garden.student.p.finish>=1 || garden.scene!=Scene::Read)){
            concluding=false;garden.focused=false;
            if(garden.scene==Scene::Read)garden.play(celebrateStudy?Scene::Stretch:afterDiary);
            afterDiary=Scene::Idle;
        }
        if(!down && reading() && garden.scene==Scene::Idle)learn();
        if(reading()){
            bool nearby=std::abs(pt.x-pet.x-size*.5)<size*.25 && std::abs(pt.y-pet.y-size*.5)<size*.42;
            if(nearby && !wasNear && !shared->session.paused && garden.student.p.mode>=study::Phone)catchStudent();
            wasNear=nearby;
        }
        resumeMeal();
    }
    void accompany(double dt,POINT pt){
        updateGesture(dt,pt);
        const bool eat=garden.scene==Scene::Eat;
        bool roam=pet.roam;
        if(quiet || act.id || settling>0 || plate.id || news.visible() || down || reaction.active() ||
           chatting() || (quick.visible() && quick.current()==interaction::Stage))pet.roam=false;
        if(!down || dragged || reaction.active() || reading() || garden.student.diary || plate.id){
            garden.tick(dt,area,size,(pt.x-pet.x-size*.5)/size,(pt.y-pet.y-size*.5)/size);
        }
        pet.roam=roam;
        playChatMotion();
        if(eat)consume();
        animateAct(dt);
        advancePlay(dt,pt);
    }
    void hungerLine(){
        speech.say(hwnd,shared->state->satiety<10?L"肚子咕噜噜，等你有空一起吃点吧。":
            L"有点饿啦，要不要一起吃点心？");
    }
    static constexpr int minutesList[]{15,25,45,60};
    void companyMenu(HMENU root){
        if(!shared)return;
        auto& s=*shared->state;
        auto label=L"陪伴日记    Lv. "+s.level.substr(0,11)+L"    饱腹 "+std::to_wstring(s.satiety);
        AppendMenuW(root,MF_STRING,Diary,label.c_str());
        if(plate.id)AppendMenuW(root,MF_STRING,StopMeal,L"结束本餐");
        HMENU sub=CreatePopupMenu();
        if(hasFocus()){
            auto& r=shared->session;
            AppendMenuW(sub,MF_STRING,FocusPause,r.paused?L"继续计时":L"暂停计时");
            if(!r.rest){
                AppendMenuW(sub,MF_STRING|(r.minutes>175?MF_GRAYED:0),FocusExtend,L"延长 5 分钟");
                AppendMenuW(sub,MF_STRING|(reading()?0:MF_GRAYED),FocusJobs,L"切换学习方式…");
            }
            AppendMenuW(sub,MF_STRING,Focus,r.rest?L"结束休息":L"结束专注");
        }else{
            const UINT flags=MF_STRING|(reported.readable?0:MF_GRAYED);
            auto shortcut=L"陪我专注 "+std::to_wstring(s.lastMinutes)+L" 分钟";
            AppendMenuW(sub,flags,Focus,shortcut.c_str());
            HMENU times=CreatePopupMenu();
            for(int i=0;i<4;++i){
                auto labelTime=std::to_wstring(minutesList[i])+L" 分钟";
                AppendMenuW(times,flags,Focus15+i,labelTime.c_str());
            }
            AppendMenuW(times,flags,FocusCustom,L"拖动选择时长…");
            AppendMenuW(sub,MF_POPUP,reinterpret_cast<UINT_PTR>(times),L"选择专注时长");
            AppendMenuW(sub,flags,FocusRest,L"休息 5 分钟");
        }
        AppendMenuW(sub,MF_SEPARATOR,0,nullptr);
        AppendMenuW(sub,MF_STRING|(s.allowSlacking?MF_CHECKED:0),FocusAntics,L"允许偶尔偷懒");
        AppendMenuW(sub,MF_STRING|(s.care?MF_CHECKED:0),Care,L"主动关心");
        AppendMenuW(sub,MF_STRING|(s.social?MF_CHECKED:0),Social,L"同伴活动");
        AppendMenuW(root,MF_POPUP,reinterpret_cast<UINT_PTR>(sub),!hasFocus()?L"陪伴与专注":
            shared->session.paused || shared->reader<0?L"计时已暂停":shared->session.rest?L"休息中":L"专注中");
    }
    bool companyCommand(UINT id){
        if(!shared)return false;
        if(id==Diary){
            if(journal.visible()){journal.close();finishDiary(false);return true;}
            journal.open(hwnd,shared->state,shared->day,area,int(pet.x)+size/2,pet.y+8);
            if(!journal.visible())return true;
            readMark.store(journalMark());
            if(!onDesk() || garden.flying() || down || garden.asleep())return true;
            stopAct();holdMeal();speech.hide();lessons.close();
            if(!reading() || !garden.focused || garden.scene!=Scene::Read){
                afterDiary=garden.scene==Scene::Sleep || garden.scene==Scene::Still?garden.scene:
                    garden.status==Status::Working?Scene::Read:Scene::Idle;
                concluding=false;celebrateStudy=false;
                garden.student.start(study::Book,slot+1);
                garden.focused=true;garden.play(Scene::Read);
            }
            diaryPage=journal.pageTurns();garden.student.openDiary();
            return true;
        }
        if(id==StopMeal){
            if(plate.id)port->send({Request::Cancel,plate.id});
            return true;
        }
        if(id==Focus && hasFocus()){studyInput(study::Stop);return true;}
        if(id==FocusPause){studyInput(shared->session.paused?study::Resume:study::Pause);return true;}
        if(id==FocusExtend){studyInput(study::More);return true;}
        if(id==FocusRest){studyInput(study::Rest);return true;}
        if(id==FocusJobs){chooseLesson();return true;}
        if(id==FocusAntics){port->send({Request::Antics});return true;}
        if(id==FocusCustom){
            PostMessageW(hwnd,study::input,study::ChooseTime,0);
            return true;
        }
        if(id==Focus || (id>=Focus15 && id<=Focus60)){
            int minutes=id==Focus?shared->state->lastMinutes:minutesList[id-Focus15];
            if(minutes>=1 && minutes<=180 && !hasFocus())port->send({Request::Focus,0,1,minutes});
            return true;
        }
        if(id==Care || id==Social){
            port->send({id==Care?Request::Care:Request::Social});return true;
        }
        if(id==Feed && plate.id){speech.say(hwnd,L"等我吃完手里这份吧。");return true;}
        if(id==Feed || id==Import || id==Original || id==Hide || id==Home || id==Nap ||
           id==Pass || id==ReplayEntry || id==PlayBreeze || id==PlayChase || id==PlayIdolBloom ||
           id==PlaySwing || id==PlayWard || (id>=Classic && id<=Tulip) || (id>=Move && id<Zoom)){
            interrupt();
        }
        return false;
    }
