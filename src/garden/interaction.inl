// The desktop owns the shared stats. Each popup uses only its owner's view.
    interaction::Panel quick;
    Scene panelScene=Scene::Still;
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
        info.skin=costumeIndex(prefs.costume);info.custom=surface.artist.custom();
        info.zoom=prefs.zoom;info.opacity=prefs.opacity;info.roam=pet.roam;
        info.top=prefs.top;info.tray=trayReady;info.count=0;
        info.entry=entryScene();panelScene=garden.scene;
        info.scene=garden.asleep()?Scene::Sleep:garden.scene;
        for(auto id:shared->ids)info.count+=id!=0;
        info.focus=hasFocus();info.reading=reading();info.readable=reported.readable;
        info.rest=shared->session.rest;info.extend=shared->session.minutes<=175;
        info.paused=shared->session.paused || shared->reader<0;
        info.feeding=plate.id!=0;info.interacting=act.id!=0;
        info.canFeed=onDesk() && !info.focus && garden.canFeed();
        info.days=std::max(1,shared->day-shared->state->firstDay+1);
        info.focusMinutes=panelFocusMinutes=shared->focusedMinutes(companion::awakeTime());
        info.unread=journalMark()>readMark.load();
        return interaction::layout(page,info,*shared->state);
    }
    void syncQuick(bool bloom=false){
        if(!quick.visible())return;
        UINT page=quick.current();
        if(page==interaction::Meal && !plate.id)page=interaction::Main;
        quick.update(quickPage(page),bloom);
    }
    void pickQuick(UINT id){
        if(!ready || !quick.visible() || !shared)return;
        if(id==interaction::Close){quick.close();return;}
        if(id>=CheckUpdate && id<=ToggleReminder){updateInput(id);return;}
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
        if(!quick.open(hwnd,{area.left,area.top,area.right,area.bottom},quickPage(page),roleIcons) && page==interaction::Main)
            menu();
    }
