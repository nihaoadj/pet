// Included in garden after the shared command and skin IDs.
namespace interaction {
struct Info {
    updates::Status update;
    int skin=0,count=1,zoom=100,opacity=100,days=1;
    uint64_t focusMinutes=0;
    bool custom=false,roam=false,top=false,tray=true,unread=false;
    bool feeding=false,canFeed=false,focus=false,paused=false,rest=false,reading=false;
    std::wstring partner,playReason;
    std::wstring familyPartner;
    bool familyBusy=false;
    bool readable=false,extend=false,interacting=false;
    Scene entry=Scene::Idle,scene=Scene::Idle;
};
inline Layout layout(UINT page,const Info& info,const companion::State& s){
    const bool leo=info.skin==leoIndex;
    if(leo && page!=Add && page!=Settings && page!=Updates && page!=Restart)page=Main;
    Layout out;out.page=page;
    using std::to_wstring;
    auto button=[&](UINT id,std::wstring label,int x,int y,int w,int h,Kind kind=Kind::Button,
                    int art=-1,bool enabled=true,bool chosen=false,bool dot=false){
        out.items.push_back({id,std::move(label),x,y,w,h,kind,art,enabled,chosen,dot});
    };
    auto row=[&](UINT id,std::wstring label,int y,bool enabled=true,bool chosen=false){
        button(id,std::move(label),14,y,240,36,Kind::Button,-1,enabled,chosen);
    };
    auto hug=[&](int y){
        const bool can=!info.custom && !info.focus && !info.familyBusy && !info.familyPartner.empty();
        std::wstring label=L"家人的拥抱";
        if(can)label+=L"  ·  "+info.familyPartner;
        else if(leo)label+=info.focus?L"  ·  专注中":info.familyBusy?L"  ·  稍后再试":L"  ·  需同屏空闲园丁";
        row(FamilyHug,std::move(label),y,can);
    };
    bool sleeping=info.scene==Scene::Sleep;
    if(page==Main && leo){
        out.heading=characterName(leoIndex);
        out.avatar=leoIndex;
        out.summary=L"里奥·贝克";
        for(int i=0;i<int(std::size(leoChoices));++i)
            row(LeoNod+i,leoChoices[i].label,92+42*i,true,info.scene==leoChoices[i].scene);
        hug(218);
    }else if(page==Main){
        out.heading=info.custom?L"自定义立绘":roleNames[info.skin];
        out.avatar=info.custom?-1:info.skin;
        out.days=L"相伴第 "+to_wstring(info.days)+L" 天";
        auto hours=info.focusMinutes/60,minutes=info.focusMinutes%60;
        out.focusTime=hours?to_wstring(hours)+L" 小时 "+to_wstring(minutes)+L" 分":to_wstring(minutes)+L" 分钟";
        if(hours>=10000)out.focusTime=to_wstring(hours)+L"h "+to_wstring(minutes)+L"m";
        out.level=s.level;out.xp=s.xp;out.satiety=s.satiety;
        auto key=[&](int i,UINT id,const wchar_t* label,bool enabled=true,bool dot=false){
            const int y=info.custom?125+i/2*45:121+i/2*35;
            button(id,label,14+i%2*124,y,116,info.custom?40:32,Kind::Key,i<6?i:i+2,enabled,false,dot);
        };
        key(0,Talk,L"说话",!sleeping);
        key(1,info.feeding?UINT(Meal):UINT(Feed),info.feeding?L"进食中":L"投喂",
            info.feeding || info.canFeed,!info.feeding && s.satiety<30);
        key(2,Study,!info.focus?L"专注":info.paused?L"已暂停":info.rest?L"休息中":L"专注中");
        key(3,Diary,L"日记",true,info.unread);
        key(4,Daily,L"动作",!sleeping);key(5,Closet,L"换装");
        if(!info.custom){
            key(6,Playroom,L"一起玩",!sleeping);
            key(7,Stage,L"小剧场",!sleeping);
        }
    }
    if(page==Main){
        const bool full=info.count>=int(Roster::capacity);
        auto foot=[&](int i,UINT id,const wchar_t* label,bool enabled=true){
            button(id,label,footerEdges[i]+2,267,footerEdges[i+1]-footerEdges[i]-4,35,Kind::Foot,-1,enabled);
        };
        foot(0,Add,full?L"已满":L"＋角色",!full);
        if(leo)foot(1,Home,L"归位");
        else foot(1,Nap,sleeping?L"叫醒":L"休息");
        foot(2,Hide,L"隐藏",info.tray);
        foot(3,RemoveRole,L"退出");
        foot(4,Settings,L"设置");
        out.items.back().dot=info.update.dot();
    }else if(page==Playroom || page==Stage){
        const bool theatre=page==Stage;
        out.heading=theatre?L"小剧场":L"一起玩";
        bool can=!info.custom && info.playReason.empty() && (!theatre || !info.partner.empty());
        out.groups.push_back({61,!info.playReason.empty()?info.playReason:
            !theatre?L"选一项，和我玩一小局吧！":
            info.partner.empty()?L"前三项需要附近有另一位空闲园丁":L"园丁搭档  ·  "+info.partner});
        if(theatre){
            row(DrawFriend,L"你当模特我来画",101,can);
            row(GiveFlower,L"借我一朵花",142,can);
            row(FollowButterfly,L"一起追蝶",183,can);
            hug(224);
        }else{
            row(TossBall,L"抛球与接球",99,can);
            row(GuessHand,L"猜猜在哪只手",149,can);
            row(CatchPetals,L"一起接花瓣",199,can);
        }
        if(theatre)out.groups.push_back({267,info.familyPartner.empty() && info.playReason.empty()?
            L"拥抱需要同屏空闲的厂长":L"右键或按 Esc 收场"});
        else out.groups.push_back({258,L"接球时，等光圈变绿再点"});
    }else if(page==Daily || page==Personality || page==Special){
        out.heading=L"动作";
        bool unique=info.entry!=Scene::Idle;
        int stride=unique?82:123;
        const UINT tabs[]{Daily,Personality,Special};
        const wchar_t* names[]{L"日常",L"个性",L"专属"};
        for(int i=0;i<(unique?3:2);++i)
            button(tabs[i],names[i],14+i*stride,59,stride-6,31,Kind::Tab,-1,true,page==tabs[i]);
        if(page==Special){
            const bool idol=info.entry==Scene::IdolEntry,qing=info.entry==Scene::ChuqingEntry;
            const bool nymph=info.entry==Scene::NymphEntry;
            row(ReplayEntry,info.entry==Scene::TulipEntry?L"采露献花":nymph?L"踏花迎夏":
                idol?L"星光开场":qing?L"伞下飞花":info.entry==Scene::WilisBloom?L"蓝花之舞":L"专属出场",
                107,true,info.scene==info.entry);
            if(idol)row(PlayIdolBloom,L"荆棘花绽",151,true,info.scene==Scene::IdolBloom);
            if(nymph){
                row(PlaySwing,L"花藤秋千",151,true,info.scene==Scene::NymphSwing);
                row(PlayWard,L"花灵守护",195,true,info.scene==Scene::NymphWard);
            }
            if(qing){
                row(PlayBreeze,L"扶帽回眸",151,true,info.scene==Scene::ChuqingBreeze);
                row(PlayChase,L"追风拾帽",195,true,info.scene==Scene::ChuqingChase);
            }
        }else{
            int cols=page==Daily?3:4,step=246/cols,dy=page==Daily?64:48;
            for(int i=0;i<(page==Daily?int(std::size(choices))-personalityCount:personalityCount);++i){
                int j=i+(page==Daily?personalityCount:0);
                auto& choice=choices[j];
                button(Move+j,info.custom && choice.scene==Scene::Still?L"固定立绘":choice.label,
                    14+i%cols*step,106+i/cols*dy,step-5,dy-7,Kind::Button,-1,true,choice.scene==info.scene);
            }
        }
    }else if(page==Closet || page==Add){
        out.heading=page==Closet?L"换装":L"添加角色";
        if(page==Closet && info.custom){
            out.groups.push_back({97,L"当前正在使用自定义立绘"});
            row(Original,L"恢复园丁模型",140);
        }else{
            constexpr int columns=3,side=76,step=side+6;
            const int count=page==Add?characterCount:costumeCount;
            for(int i=0;i<count;++i){
                // Centre a short row without stretching its portraits or hit targets.
                int line=i/columns,used=std::min(columns,count-line*columns);
                int x=14+(columns-used)*step/2+i%columns*step;
                button((page==Add?AddClassic:Classic)+i,characterName(i),x,57+line*81,side,side,Kind::Portrait,
                       i,page!=Add || info.count<int(Roster::capacity),page==Closet && i==info.skin);
            }
        }
    }else if(page==Study){
        out.heading=!info.focus?L"陪伴与专注":info.rest?L"休息中":L"专注中";
        if(info.focus){
            row(FocusPause,info.paused?L"继续计时":L"暂停计时",65);
            if(!info.rest){
                row(FocusExtend,L"延长 5 分钟",110,info.extend);
                row(FocusJobs,L"切换学习方式",155,info.reading);
            }
            row(Focus,info.rest?L"结束休息":L"结束专注",246);
        }else{
            out.minutes=s.lastMinutes;
            button(Focus,L"",14,61,240,36,Kind::Start,-1,info.readable,info.readable);
            out.groups.push_back({103,info.readable?L"快速开始（分钟）":L"等她空下来再开始专注吧"});
            constexpr int minutes[]{15,25,45,60};
            for(int i=0;i<4;++i)button(Focus15+i,to_wstring(minutes[i]),14+61*i,128,56,34,Kind::Button,-1,info.readable);
            button(FocusCustom,L"自定义时长",14,173,240,61,Kind::Minutes,-1,info.readable);
            row(FocusRest,L"休息 5 分钟",252,info.readable);
        }
    }else if(page==Settings){
        out.heading=L"角色设置";
        auto percentages=[&](UINT id,int y,int current,std::initializer_list<int> values){
            int step=246/int(values.size()),i=0;
            for(int v:values)button(id+v,to_wstring(v),14+step*i++,y,step-5,28,Kind::Button,-1,true,current==v);
        };
        out.groups.push_back({49,L"大小（%）"});
        percentages(Zoom,71,info.zoom,{50,75,100,125,150,200});
        out.groups.push_back({101,L"不透明度（%）"});
        percentages(Alpha,123,info.opacity,{40,60,80,100});
        button(Roam,L"自动活动",14,159,117,32,Kind::Switch,-1,true,info.roam);
        button(Pin,L"保持置顶",137,159,117,32,Kind::Switch,-1,true,info.top);
        if(leo){
            row(Updates,L"检查更新",205);
            out.items.back().dot=info.update.dot();
            if(info.count>1)row(RemoveRole,L"收起角色",251);
        }else{
            const bool multiple=info.count>1;
            const int cell=multiple?76:117;
            if(multiple)button(RemoveRole,L"收起角色",14,197,cell,30);
            button(Data,L"数据管理",multiple?96:14,197,cell,30);
            button(Updates,L"检查更新",multiple?178:137,197,cell,30,Kind::Button,-1,true,false,info.update.dot());
            out.groups.push_back({231,L"所有园丁"});
            button(Care,L"主动关心",14,253,76,44,Kind::Switch,-1,true,s.care);
            button(Social,L"同伴活动",96,253,76,44,Kind::Switch,-1,true,s.social);
            button(FocusAntics,L"偶尔偷懒",178,253,76,44,Kind::Switch,-1,true,s.allowSlacking);
        }
    }else if(page==Data){
        out.heading=L"数据管理";
        out.groups.push_back({50,L"所有园丁共享一份陪伴存档"});
        button(ExportSave,L"导出存档",14,78,117,36);
        button(ImportSave,L"导入存档",137,78,117,36);
        row(RecoverSave,L"恢复历史备份",122);
        row(OpenFolder,L"打开数据目录",166);
        out.groups.push_back({218,L"Gardener  v" GARDEN_LABEL});
        row(Changes,L"本次更新",245);
    }else if(page==Updates || page==Restart || page==Changes){
        using updates::Phase;
        const auto& u=info.update;
        const bool available=page!=Changes && u.dot();
        const bool staged=available && (u.phase==Phase::Ready || u.phase==Phase::Busy);
        const bool busy=info.focus || info.feeding || info.interacting;
        out.avatar=info.custom?-1:info.skin;
        out.version=L"v" GARDEN_LABEL;
        if(available)out.version+=L"   →   v"+u.next.version;
        else if(page==Updates)out.version=L"Gardener   "+out.version;
        constexpr const wchar_t* installed[]{GARDEN_NOTE_1,GARDEN_NOTE_2};
        for(int i=0;i<2;++i){
            std::wstring note=available?u.next.notes[i]:installed[i];
            if(!note.empty())out.groups.push_back({(page==Updates?87:116)+21*i,std::move(note)});
        }
        if(page==Changes){
            out.heading=L"本次更新";
            out.groups.push_back({188,L"查看是否有新版本，或调整更新方式。"});
            row(Updates,L"检查更新",222,true,true);
        }else if(page==Restart){
            out.heading=L"安装更新";
            out.groups.push_back({187,!staged?L"更新状态已变化，请返回查看。":busy?
                L"请等专注、进食或互动结束。":L"将保存进度并重启所有园丁。"});
            out.groups.push_back({209,L"好感、日记和角色设置都会保留。"});
            button(InstallUpdate,L"保存并重启",14,250,130,38,Kind::Button,-1,staged && !busy,staged && !busy);
            button(Close,L"稍后",150,250,104,38);
        }else{
            out.heading=L"版本更新";
            out.groups.push_back({144,staged && busy?L"活动结束后即可安装":u.phase==Phase::Busy && !busy?
                L"下载完成，可重试安装":u.line()});
            if(available && !u.active()){
                bool enabled=!staged || !busy;
                button(staged?UINT(Restart):UINT(GetUpdate),staged?L"安装更新":L"下载更新",
                       14,173,130,34,Kind::Button,-1,enabled,enabled);
                button(Close,L"稍后",150,173,104,34);
            }else row(CheckUpdate,u.active()?L"请稍候…":L"检查更新",173,!u.active());
            for(int i=0;i<3;++i)
                button(Automatic+i,i==0?L"自动更新":i==1?L"仅提醒":L"手动检查",
                    14+i*82,218,76,32,Kind::Button,-1,!u.active(),i==int(u.mode));
            button(ToggleReminder,L"园丁主动提醒",14,259,240,36,Kind::Switch,-1,true,u.remind);
        }
    }else if(page==Meal){
        out.heading=L"进食中";
        out.groups.push_back({96,L"等我吃完手里这份吧。"});
        row(Main,L"继续吃",141);
        row(StopMeal,L"结束本餐",230);
    }
    if(page!=Main)button(parentPage(page),L"返回",9,9,32,32,Kind::Back);
    button(Close,L"关闭",227,9,32,32,Kind::Dismiss);
    return out;
}

inline Layout chatPage(const dialogue::Turn& turn,const dialogue::Reply* reply=nullptr,int avatar=0){
    Layout page;page.page=Chat;page.heading=roleNames[0];page.avatar=avatar;
    page.summary=reply?reply->text:turn.text;
    page.items.push_back({reply?KeepTalking:FirstReply,reply?L"再聊聊":turn.first.label,12,83,118,31});
    page.items.push_back({reply?UINT(Close):UINT(SecondReply),reply?L"先忙啦":turn.second.label,138,83,118,31});
    page.items.push_back({Main,L"返回",6,4,30,28,Kind::Back});
    page.items.push_back({Close,L"关闭",232,4,30,28,Kind::Dismiss});
    return page;
}

inline Layout greeting(bool welcome,updates::Feature kind,int avatar,const updates::Status& status){
    using updates::Feature;
    Layout page;page.page=News;page.avatar=avatar;
    page.version=welcome?L"v" GARDEN_LABEL:status.next.version.empty()?L"":L"v"+status.next.version;
    UINT action=Updates;
    const wchar_t* primary=L"查看更新";
    if(!welcome){
        page.heading=status.phase==updates::Phase::Ready?L"新版已下载":L"发现新版本";
        page.summary=status.next.notes[0].empty()?L"来看看这次有什么变化吧。":status.next.notes[0];
    }else if(kind==Feature::Skin){
        page.heading=L"有新衣服啦";
        page.summary=L"帮我试试这套新衣服吧。";
        action=Closet;primary=L"去换装";
    }else if(kind==Feature::Action){
        page.heading=L"学会新动作啦";
        page.summary=L"想再看我演示一次吗？";
        action=Daily;primary=L"再看一次";
    }else{
        page.heading=L"更新完成啦";
        page.summary=GARDEN_NOTE_1;
        action=Changes;primary=L"看看变化";
    }
    page.items.push_back({action,primary,14,66,130,32,Kind::Button,-1,true,true});
    page.items.push_back({Close,welcome?L"知道了":L"稍后",150,66,104,32});
    return page;
}
}
