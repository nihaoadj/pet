// App-side presentation. All progression is owned by the desktop thread.
    using Request=companion::Action;
    using Feedback=companion::Reply;
    using Act=companion::Act;
    companion::Port* port=nullptr;
    std::shared_ptr<const companion::View> shared;
    companion::Presence reported;
    companion::Journal journal;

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
    } plate;
    int offerSerial=0;
    companion::Encounter act;
    int actStage=0,contact=-1;
    bool preview=false,quiet=false,wasReader=false,giftHover=false;
    double heldAt=0,stageAge=0,afterFocus=0,giftClick=0,affectUntil=0;
    int affection=-1;
    Status external=Status::Idle;
    double externalUntil=0;
    uint64_t celebrate=0;
    bool hasFocus() const {return shared && shared->remaining>0;}
    bool reading() const {return shared && shared->reader==int(slot);}
    bool onDesk() const {return !hidden && !pass && !surface.artist.custom();}
    void report(){
        if(!port || !ready)return;
        companion::Presence p;
        p.awake=!hidden && !surface.artist.custom() && garden.scene!=Scene::Sleep && garden.scene!=Scene::Still;
        p.roam=pet.roam;
        p.costume=prefs.costume;
        p.working=external!=Status::Idle && externalUntil>secondsNow();
        const bool entry=garden.scene==Scene::KittyEntry || garden.scene==Scene::WilisBloom;
        p.readable=p.awake && !pass && !dragged && !garden.flying() && !entry &&
                   garden.scene!=Scene::Offer && garden.scene!=Scene::Jump && garden.scene!=Scene::Land;
        p.ready=p.readable && !down && !modal && !plate.id && !pending.number && !act.id && !reading()
             && garden.scene==Scene::Idle && !p.working;
        p.free=p.ready && !quiet && !journal.visible() && !speech.active();
        if(p.ready || p.free){
            p.x=int(pet.x)+size/2;p.y=pet.y+size/2;p.size=size;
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
        snacks.bookmark=[this](int recipe,bool favorite){
            port->send({Request::Bookmark,0,int(favorite),recipe});
        };
        snacks.request=[this](Food food,int recipe,unsigned mask,bool together,float x,float y,float d,bool click){
            if(!shared){snacks.cancel(garden);return;}
            pending={++offerSerial,x,y,d,click,companion::awakeTime()+3000};
            if(!port->send({Request::Feed,uint64_t(pending.number),int(together),recipe,food,mask,shared->ids})){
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
            valid=valid && (host?garden.feed(pending.x,pending.y,pending.width,pending.click):
                            garden.feed(.5f,.43f,.115f,true));
        }
        if(!valid){
            port->send({Request::Leave,n.id});
            if(host && pending.number==n.value)snacks.cancel(garden);
        } else {
            plate={};plate.id=n.id;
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
            if(liked)line=s.food==Food::Cake?L"你记得我喜欢的搭配呀！":L"是我最爱的草莓！";
            else if(s.food==Food::Cake && shared){
                for(auto& d:shared->state->days)for(auto& e:d.entries)
                    if(e.kind==companion::Kind::Meal && e.detail==int(s.food) && e.recipe==s.recipe &&
                        (d.day<shared->day || e.count>1))line=L"我还记得这个味道。";
            }
            if(!quiet)speech.say(hwnd,line.c_str());
            plate={};
            if(celebrate){garden.play(Scene::Cheer);speech.say(hwnd,L"又开了一朵花！");celebrate=0;}
        }
    }
    void reply(Feedback result){
        if(act.id)port->send({Request::Response,act.id,int(result)});
    }
    void stopAct(bool cancel=true){
        if(!act.id)return;
        if(cancel)reply(Feedback::Abort);
        if(act.started){garden.play(Scene::Idle);speech.hide();}
        act={};giftHover=false;
    }
    void interrupt(){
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
            present(Food::Cake,act.fromBook?std::wstring(L"你收藏的")+fruit+L"味，尝一口吗？":L"回来啦，这份源麦甜是给你的。");break;
        }
        case Act::Berry:present(Food::Strawberry,L"刚摘的草莓，给你一颗。");break;
        case Act::Water:present(Food::Milk,L"给你一杯水，歇一歇吧。");break;
        case Act::Flowers:garden.play(Scene::Gift);speech.say(hwnd,L"这朵小花送给你。");break;
        case Act::Night:garden.play(Scene::Sleep);speech.say(hwnd,L"哈欠……晚安，做个好梦。");break;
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
        if(!act.started)return;
        stageAge+=dt;
        if(actStage==1 && stageAge>.82){nextStage();return;}
        if(actStage==2 && stageAge>.95){nextStage();return;}
        if(actStage!=3)return;
        if(act.gift()){
            if(stageAge>=16.5)stopAct();
            return;
        }
        if(act.type==Act::Share && act.second==int(slot) && stageAge>=1.3 && garden.scene==Scene::Beckon){
            present(Food::Strawberry,L"谢谢你呀。");
        }
        bool timed=act.type==Act::Share || act.type==Act::Water || act.type==Act::Night;
        if(timed?stageAge>=3.6:garden.scene==Scene::Idle){
            reply(Feedback::Done);actStage=4;
            if(timed)garden.play(Scene::Idle);
        }
    }
    void applyExternal(){
        if(quiet)return;
        if(externalUntil<=secondsNow())external=Status::Idle;
        if(garden.status!=external)garden.notify(external);
    }
    void focusChanged(bool active,bool readerNow){
        if(active && !quiet){
            quiet=true;stopAct();speech.hide();
            if(garden.status!=Status::Idle)garden.notify(Status::Idle);
        }
        if(wasReader && !readerNow){
            garden.focused=false;
            if(garden.scene==Scene::Read)garden.play(Scene::Idle);
        }
        if(readerNow && !wasReader){
            interrupt();
            garden.focused=true;garden.play(Scene::Read);
        }
        wasReader=readerNow;
        if(!active && !afterFocus && quiet){quiet=false;applyExternal();}
    }
    void receiveCompany(){
        if(!ready || !port)return;
        std::vector<companion::Notice> messages;
        auto v=port->receive(messages);
        bool repaint=!messages.empty();
        if(v && v!=shared){
            const bool wasQuiet=quiet;
            shared=std::move(v);
            auto& s=*shared->state;
            snacks.available=shared->available;
            snacks.favorites=s.favorites;snacks.recipe=s.recipe;
            snacks.favoriteFood=s.favored;snacks.favoriteRecipe=s.favoredRecipe;
            for(int i=0;i<8;++i)snacks.names[i]=shared->ids[i]?roleNames[shared->people[i].costume]:L"";
            snacks.invalidate();
            journal.update(shared->state,shared->day);
            repaint|=wasQuiet!=hasFocus() || wasReader!=reading();
            focusChanged(hasFocus(),reading());
        }
        for(auto& n:messages){
            using Effect=companion::Effect;
            switch(n.effect){
            case Effect::Begin:admit(n);break;
            case Effect::Refuse:
                if(n.id!=uint64_t(pending.number))break;
                pending={};snacks.cancel(garden);
                if(!hidden){
                    auto r=companion::Reason(n.value);
                    speech.say(hwnd,r==companion::Reason::Full?L"我吃饱啦，留着下次吧。":
                        r==companion::Reason::Taste?L"尝一点点就好，谢谢你。":
                        r==companion::Reason::Wait?L"等我咽下这一口呀。":L"等大家空下来再一起吃吧。");
                }
                break;
            case Effect::Stop:
                if(plate.id==n.id){
                    if(!plate.paused)garden.play(Scene::Idle);
                    plate={};celebrate=0;
                }
                break;
            case Effect::Praise:
                if(n.recipe){
                    if(plate.id)celebrate=n.id;
                    else if(!hidden && !down && !quiet){garden.play(Scene::Cheer);speech.say(hwnd,L"又开了一朵花！");}
                }
                break;
            case Effect::Finished:
                afterFocus=3.2;quiet=true;garden.focused=false;
                if(!hidden && !down){
                    garden.play(Scene::Cheer);
                    speech.say(hwnd,L"这一段做完啦，伸伸懒腰吧。");
                }
                break;
            case Effect::Invite:
                if(!reported.free || down || modal || hidden || plate.id || act.id || garden.scene!=Scene::Idle)
                    port->send({Request::Response,n.id,int(Feedback::Abort)});
                else {act=n.encounter;reply(Feedback::Ready);}
                break;
            case Effect::Perform:
                if(n.id==act.id && !down && !hidden && !modal && !plate.id && garden.scene==Scene::Idle){
                    act=n.encounter;actStage=0;nextStage();
                }else port->send({Request::Response,n.id,int(Feedback::Abort)});
                break;
            case Effect::End:
                if(n.id==act.id)stopAct(false);
                break;
            case Effect::WriteError:speech.say(hwnd,L"日记暂时没能保存，稍后会重试。");break;
            }
        }
        if(repaint)refresh();
    }

    int hitPart(POINT pt) const {
        RECT bounds{};
        if(!onDesk() || !GetWindowRect(hwnd,&bounds))return -1;
        return surface.artist.contact(float(pt.x-bounds.left)/size,float(pt.y-bounds.top)/size);
    }
    void armTouch(){
        heldAt=secondsNow();preview=false;
        contact=hitPart(press);
        if(contact==3 && (!act.gift() || actStage!=3))contact=-1;
        if(contact!=3 && act.id)stopAct();
        if(garden.scene==Scene::Still || garden.scene==Scene::Sleep || garden.flying())contact=-1;
    }
    void previewTouch(){
        if(!down || dragged || preview || twice || contact<0 || contact>2 || secondsNow()-heldAt<.5)return;
        interrupt();preview=true;
        garden.play(contact==0?Scene::Nod:contact==1?Scene::Shy:Scene::Beckon);
    }
    bool finishTouch(bool cancel){
        if(dragged)return false;
        if(contact==3 && act.gift()){
            if(cancel || hitPart(cursor())!=3){stopAct();return true;}
            reply(Feedback::Taken);act={};giftClick=secondsNow();
            garden.play(Scene::Accept);speech.say(hwnd,L"这一口，给你。");
            return true;
        }
        if(twice && secondsNow()-giftClick<GetDoubleClickTime()*.001)return true;
        if(!preview)return false;
        preview=false;
        if(cancel){garden.play(Scene::Idle);return true;}
        affection=contact;affectUntil=secondsNow()+10;
        port->send({Request::Touch,0,contact});
        const wchar_t* lines[]{L"好舒服，再摸一下嘛。",L"有点痒呀。",L"嗯，牵住你啦。"};
        speech.say(hwnd,lines[contact]);
        return true;
    }
    void updateGesture(double dt,POINT pt){
        if(pending.number && (garden.scene!=Scene::Offer || companion::awakeTime()>pending.due)){
            pending={};snacks.cancel(garden);
        }
        if(afterFocus>0 && (afterFocus-=dt)<=0){
            afterFocus=0;quiet=hasFocus();applyExternal();
        }
        if(act.gift() && act.started && actStage==3){
            bool hover=hitPart(pt)==3;
            if(hover && !giftHover)speech.say(hwnd,L"尝一口");
            giftHover=hover;garden.serving.highlight=hover;
        }
        previewTouch();
        if(!down && reading() && garden.scene==Scene::Idle){garden.focused=true;garden.play(Scene::Read);}
        resumeMeal();
    }
    void accompany(double dt,POINT pt){
        updateGesture(dt,pt);
        const bool eat=garden.scene==Scene::Eat;
        bool roam=pet.roam;
        if(quiet || act.id || plate.id)pet.roam=false;
        if(!down || dragged || preview){
            garden.tick(dt,area,size,(pt.x-pet.x-size*.5)/size,(pt.y-pet.y-size*.5)/size);
        }
        pet.roam=roam;
        if(eat)consume();
        animateAct(dt);
    }
    void rememberOrTalk(){
        const auto now=secondsNow();
        if(affection>=0 && affectUntil>now){
            const wchar_t* moods[]{L"帽檐都被你摸暖了。",L"我的脸还有点热呢。",L"刚刚牵手的感觉真好。"};
            speech.say(hwnd,moods[affection]);affectUntil=0;return;
        }
        if(shared && garden.status==Status::Idle && !shared->state->days.empty() && !lastRecall){
            const auto& d=shared->state->days.front();
            std::wstring line=d.day==shared->day?L"记得吗？":L"我还记得，";
            line+=companion::memory(d.entries.front());
            speech.say(hwnd,line.c_str());lastRecall=true;return;
        }
        lastRecall=false;speech.say(hwnd,garden.say());
    }
    bool lastRecall=false;
    void companyMenu(HMENU root){
        if(!shared)return;
        auto& s=*shared->state;
        auto label=L"陪伴日记    Lv. "+s.level.substr(0,11)+L"    饱腹 "+std::to_wstring(s.satiety);
        AppendMenuW(root,MF_STRING,Diary,label.c_str());
        if(plate.id)AppendMenuW(root,MF_STRING,StopMeal,L"结束本餐");
        HMENU sub=CreatePopupMenu();
        wchar_t titleLine[64]{};
        if(hasFocus()){
            int left=shared->seconds();
            swprintf_s(titleLine,L"结束专注    %02d:%02d%s",left/60,left%60,shared->reader<0?L"（已暂停）":L"");
        }else wcscpy_s(titleLine,L"陪我专注 25 分钟");
        AppendMenuW(sub,MF_STRING|(!hasFocus()&&!reported.readable?MF_GRAYED:0),Focus,titleLine);
        AppendMenuW(sub,MF_STRING|(s.care?MF_CHECKED:0),Care,L"主动关心");
        AppendMenuW(sub,MF_STRING|(s.social?MF_CHECKED:0),Social,L"同伴活动");
        AppendMenuW(root,MF_POPUP,reinterpret_cast<UINT_PTR>(sub),hasFocus()?titleLine:L"陪伴与专注");
    }
    bool companyCommand(UINT id){
        if(!shared)return false;
        if(id==Diary){
            journal.open(hwnd,shared->state,shared->day,area,int(pet.x)+size/2,pet.y+8);
            return true;
        }
        if(id==StopMeal){
            if(plate.id)port->send({Request::Cancel,plate.id});
            return true;
        }
        if(id==Focus){
            port->send({Request::Focus,0,int(!hasFocus())});return true;
        }
        if(id==Care || id==Social){
            port->send({id==Care?Request::Care:Request::Social});return true;
        }
        if(id==Feed && plate.id){speech.say(hwnd,L"等我吃完手里这份吧。");return true;}
        if(id==Feed || id==Import || id==Original || id==Hide || id==Home || id==Talk || id==Nap ||
           id==Pass || id==ReplayEntry || (id>=Classic && id<=Wilis) || (id>=Move && id<Zoom)){
            interrupt();journal.close();
        }
        return false;
    }
