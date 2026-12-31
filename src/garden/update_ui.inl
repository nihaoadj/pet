    void updateInput(UINT id){
        if(!updateChannel)return;
        using updates::Request;
        if(id==InstallUpdate){
            if(hasFocus() || plate.id || act.id){
                MessageBoxW(hwnd,L"请先结束专注或休息，等大家吃完、互动结束后再更新。",L"安装更新",MB_OK);
                return;
            }
            if(MessageBoxW(hwnd,L"现在保存进度并重新启动所有园丁吗？",L"安装更新",
                           MB_YESNO|MB_DEFBUTTON2|MB_ICONQUESTION)!=IDYES || !ready)return;
        }
        constexpr Request actions[]{Request::Check,Request::Download,Request::Install,Request::Auto,
                                    Request::Notify,Request::Manual,Request::Toggle};
        static_assert(std::size(actions)==ToggleReminder-CheckUpdate+1);
        updateChannel->send(actions[id-CheckUpdate]);
    }
    void endGreeting(){
        news.close();
        visitor.reset();showcased=Scene::Idle;
    }
    bool openVisitor(updates::Demo demo,std::array<RECT,8> occupied){
        GetWindowRect(hwnd,&occupied[slot]);
        auto next=std::make_unique<updates::Visitor>();
        if(!next->open(hwnd,area,size,demo,occupied))return false;
        visitor=std::move(next);
        return true;
    }
    void showNews(){
        if(!updateChannel || !ready)return;
        bool welcome;updates::Feature kind;
        updates::Demo demo;
        std::array<RECT,8> occupied{};
        {
            std::lock_guard<std::mutex> guard(updateChannel->lock);
            if(!updateChannel->invited[slot])return;
            updateChannel->invited[slot]=false;
            if(!updateChannel->state.remind)return;
            welcome=updateChannel->welcome;kind=updateChannel->feature;
            if(welcome){
                demo=updates::resolve(updateChannel->showcase);
                occupied=updateChannel->occupied;
            }
            if(demo.kind!=kind)demo={};
        }
        if(!reported.free || garden.scene!=Scene::Idle || quick.visible() || news.visible() || down || modal ||
           !onDesk() || !shared || hasFocus() || speech.active() || act.id || plate.id || journal.visible()){
            updateChannel->send(updates::Request::Deferred);return;
        }
        if(demo.costume>=0 && demo.costume!=prefs.costume){
            // Do not duplicate a busy or sleeping instance already wearing the outfit.
            bool present=false;
            for(unsigned i=0;i<shared->ids.size();++i)
                if(shared->ids[i] && !IsRectEmpty(&occupied[i]) && shared->people[i].costume==demo.costume)present=true;
            if(present){updateChannel->send(updates::Request::Deferred);return;}
            if(!openVisitor(demo,occupied))demo={};
        }
        news.select=[this,demo](UINT id){
            if(id==interaction::Daily && demo.kind==updates::Feature::Action){
                if(visitor){
                    visitor->replay();news.dismissAfter(visitor->timeout());
                }else{
                    news.close();garden.play(demo.scene);
                }
                refresh();return;
            }
            endGreeting();
            if(id==ReleaseNotes)dataMenu(id);
            else if(id!=interaction::Close)interactionMenu(id);
        };
        auto card=interaction::greeting(welcome,kind,unsigned(GetTickCount64()>>5));
        if(demo.kind==updates::Feature::Skin)
            card.heading=visitor?L"你好呀，我穿着新衣服来啦！":L"新衣服穿好啦，跟你打个招呼！";
        if(demo.kind==updates::Feature::Action){
            card.heading=L"看，这是我刚学会的动作！";
            card.items[0].label=L"再看一次";
        }
        RECT anchor=visitor?visitor->rect():RECT{};
        if(!news.open(hwnd,{area.left,area.top,area.right,area.bottom},std::move(card),roleIcons,visitor?&anchor:nullptr)){
            endGreeting();
            updateChannel->send(updates::Request::Deferred);return;
        }
        if(visitor)news.dismissAfter(visitor->timeout());
        updateChannel->send(updates::Request::Seen);
        showcased=visitor?Scene::Idle:demo.enabled()?demo.scene:welcome?Scene::Cheer:Scene::Wave;
        if(showcased!=Scene::Idle)garden.play(showcased);
        refresh();
    }
