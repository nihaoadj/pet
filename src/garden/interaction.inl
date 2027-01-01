// The desktop owns the shared stats. Each popup uses only its owner's view.
    interaction::Panel quick;
    inline static dialogue::Conversation conversation{GetTickCount()};
    dialogue::Turn turn{};
    Scene chatMotion=Scene::Idle;
    bool answered=false;
    bool chatting()const{return quick.current()==interaction::Chat && quick.visible();}
    void playChatMotion(){
        if(chatMotion==Scene::Idle)return;
        if(!chatting() || quiet || plate.id || act.id || garden.status!=Status::Idle ||
           garden.occupied() || costumeScene(garden.scene) || surface.artist.custom()){
            chatMotion=Scene::Idle;
        }else if(garden.scene==Scene::Idle && !reaction.active()){
            garden.play(chatMotion);chatMotion=Scene::Idle;
        }
    }
    void chat(bool more){
        if(!shared || pass){speech.say(hwnd,garden.say());return;}
        if(garden.asleep() || down || hidden)return;
        const auto now=secondsNow();
        SYSTEMTIME local{};GetLocalTime(&local);
        dialogue::Context c{*shared->state,shared->day,int(local.wHour),now,garden.pace()};
        c.focus=hasFocus();c.rest=shared->session.rest;
        c.paused=shared->session.paused || shared->reader<0;
        if(reading())c.lesson=shared->session.mode(slot);
        if(plate.id && !plate.paused)c.meal=garden.serving.food;
        c.working=garden.status==Status::Working;c.reserved=shared->reserved>0;
        if(!more && !c.focus && !plate.id && !c.working && affectUntil>now){
            c.touch=affection;affectUntil=0;
        }
        turn=conversation.open(c,more);answered=false;
        replies.cancel();speech.hide();
        auto page=interaction::chatPage(turn,nullptr,surface.artist.custom()?-1:costumeIndex(prefs.costume));
        if(more)quick.update(std::move(page));
        else{
            if(!quick.visible())quick.select=[this](UINT id){pickQuick(id);};
            if(!quick.open(hwnd,{area.left,area.top,area.right,area.bottom},std::move(page),roleIcons)){
                quick.close();speech.say(hwnd,garden.say());return;
            }
        }
        quick.dismissAfter(18000);
        chatMotion=turn.motion;playChatMotion();
    }
    void respond(UINT id){
        if(!answered && (id==FirstReply || id==SecondReply)){
            const auto& response=id==FirstReply?turn.first:turn.second;
            conversation.answer(response.feeling,secondsNow(),shared->day);
            answered=true;
            quick.update(interaction::chatPage(turn,&response,surface.artist.custom()?-1:costumeIndex(prefs.costume)));
            quick.dismissAfter(9000);
            chatMotion=response.motion;playChatMotion();
        }else if(id==KeepTalking && answered)chat(true);
        else if(id==interaction::Main){
            chatMotion=Scene::Idle;
            if(!quick.open(hwnd,{area.left,area.top,area.right,area.bottom},quickPage(id),roleIcons))
                quick.close();
        }
        refresh();
    }
    Scene panelScene=Scene::Still;
    bool panelHugReady=false;
    bool hasHugButton(UINT page)const{
        return page==interaction::Stage || (garden.isLeo() && page==interaction::Main);
    }
    uint64_t panelFocusMinutes=0;
    inline static std::atomic<uint64_t> readMark{0};
    uint64_t journalMark()const{
        if(!shared || shared->state->days.empty())return 0;
        auto& day=shared->state->days.front();
        if(day.day!=shared->day)return 0;
        uint64_t key=uint64_t(day.day)<<32;
        for(auto& entry:day.entries)key+=entry.count;
        return key;
    }
    interaction::Layout quickPage(UINT page){
        interaction::Info info;
        if(updateChannel)info.update=updateChannel->view();
        info.skin=characterIndex(prefs.costume);info.custom=surface.artist.custom();
        info.zoom=prefs.zoom;info.opacity=prefs.opacity;info.roam=pet.roam;
        info.top=prefs.top;info.tray=trayReady;info.count=0;
        info.entry=entryScene();panelScene=garden.scene;
        info.scene=garden.asleep()?Scene::Sleep:garden.scene;
        for(auto id:shared->ids)info.count+=id!=0;
        if(hasHugButton(page)){
            const int costume=shared->familyCostume(int(slot));
            panelHugReady=familyReady();
            info.familyBusy=shared->playBusy || !panelHugReady;
            if(costume>=0)info.familyPartner=characterName(characterIndex(costume));
        }
        if(garden.isLeo()){
            // An update would also restart any gardener currently studying.
            info.focus=shared->remaining>0;
            return interaction::layout(page,info,*shared->state);
        }
        info.focus=hasFocus();info.reading=reading();info.readable=reported.readable;
        info.rest=shared->session.rest;info.extend=shared->session.minutes<=175;
        info.paused=shared->session.paused || shared->reader<0;
        info.feeding=plate.id!=0;info.interacting=act.id!=0;
        if(page==interaction::Playroom || page==interaction::Stage){
            if(info.focus)info.playReason=L"等这段专注结束再一起玩吧";
            else if(shared->playBusy || act.id)info.playReason=L"还有活动在进行，稍等一会儿";
            else if(!reported.free)info.playReason=plate.id?L"等我吃完这一口吧":L"等我空下来再一起玩吧";
            int other=page==interaction::Stage?shared->partner(int(slot)):-1;
            if(other>=0)info.partner=roleNames[costumeIndex(shared->people[other].costume)];
        }
        info.canFeed=onDesk() && !info.focus && garden.canFeed();
        info.days=std::max(1,shared->day-shared->state->firstDay+1);
        info.focusMinutes=panelFocusMinutes=shared->focusedMinutes(companion::awakeTime());
        info.unread=journalMark()>readMark.load();
        return interaction::layout(page,info,*shared->state);
    }
    void syncQuick(bool bloom=false){
        if(!quick.visible() || chatting())return;
        UINT page=quick.current();
        if(page==interaction::Meal && !plate.id)page=interaction::Main;
        quick.update(quickPage(page),bloom);
    }
    void pickQuick(UINT id){
        if(!ready || !quick.visible() || !shared)return;
        if(id==interaction::Close){quick.close();return;}
        if(chatting()){respond(id);return;}
        if(id==Talk){chat(false);refresh();return;}
        if(id>=CheckUpdate && id<=ToggleReminder){updateInput(id);return;}
        if((id>=TossBall && id<=FollowButterfly) || id==FamilyHug){
            quick.close();
            // Publishing the closed picker and the request in that order
            // lets this slot initiate a hug without taking over an open menu.
            if(id==FamilyHug)report();
            companion::Event e{Request::Play};
            e.value=id==FamilyHug?int(play::Mode::Hug):int(id-TossBall)+int(play::Mode::Ball);
            e.ids=shared->ids;e.status=reported;
            port->send(e);
            return;
        }
        if(id>=interaction::Main){
            if(id==interaction::Updates && updateChannel){
                const auto state=updateChannel->view();
                if(!state.active() && !state.dot())updateInput(CheckUpdate);
            }
            quick.update(quickPage(id));
            return;
        }
        if(id==Care || id==Social || id==FocusAntics || id==Pin || id==Roam || id>=Zoom){
            command(id,startup::State::Off);
            refresh();syncQuick();
            return;
        }
        int minutes=quick.minutes();
        quick.close();
        if(id>=ExportSave && id<=OpenFolder){
            modal=true;refresh();
            dataMenu(id);
            modal=false;if(ready)refresh();
            return;
        }
        if(id==Feed && (!onDesk() || hasFocus() || !garden.canFeed()))return;
        if(id==Focus && minutes){
            if(!hasFocus() && reported.readable)port->send({Request::Focus,0,1,minutes});
        }else command(id,startup::State::Off);
        if(ready)refresh();
    }
    void interactionMenu(UINT page=interaction::Main){
        endGreeting();
        if(!ready || down || hidden || pass || modal)return;
        if(quick.visible()){quick.close();return;}
        if(!shared || garden.scene==Scene::Offer){menu();return;}
        quick.select=[this](UINT id){pickQuick(id);};
        if(quick.open(hwnd,{area.left,area.top,area.right,area.bottom},quickPage(page),roleIcons))report();
        else if(page==interaction::Main)menu();
    }
