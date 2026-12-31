// Included in garden after the shared command and skin IDs.
namespace interaction {
struct Info {
    updates::Status update;
    int skin=0,count=1,zoom=100,opacity=100,days=1;
    uint64_t focusMinutes=0;
    bool custom=false,roam=false,top=false,tray=true,unread=false;
    bool feeding=false,canFeed=false,focus=false,paused=false,rest=false,reading=false;
    bool readable=false,extend=false;
    Scene entry=Scene::Idle,scene=Scene::Idle;
};
inline Layout layout(UINT page,const Info& info,const companion::State& s){
    Layout out;out.page=page;
    using std::to_wstring;
    auto button=[&](UINT id,std::wstring label,int x,int y,int w,int h,Kind kind=Kind::Button,
                    int art=-1,bool enabled=true,bool chosen=false,bool dot=false){
        out.items.push_back({id,std::move(label),x,y,w,h,kind,art,enabled,chosen,dot});
    };
    auto row=[&](UINT id,std::wstring label,int y,bool enabled=true,bool chosen=false){
        button(id,std::move(label),14,y,240,36,Kind::Button,-1,enabled,chosen);
    };
    bool sleeping=info.scene==Scene::Sleep;
    if(page==Main){
        out.heading=info.custom?L"自定义立绘":roleNames[info.skin];
        out.avatar=info.custom?-1:info.skin;
        out.days=L"相伴第 "+to_wstring(info.days)+L" 天";
        auto hours=info.focusMinutes/60,minutes=info.focusMinutes%60;
        out.focusTime=hours?to_wstring(hours)+L" 小时 "+to_wstring(minutes)+L" 分":to_wstring(minutes)+L" 分钟";
        if(hours>=10000)out.focusTime=to_wstring(hours)+L"h "+to_wstring(minutes)+L"m";
        out.level=s.level;out.xp=s.xp;out.satiety=s.satiety;
        auto key=[&](int i,UINT id,const wchar_t* label,bool enabled=true,bool dot=false){
            button(id,label,14+i%2*124,125+i/2*45,116,40,Kind::Key,i,enabled,false,dot);
        };
        key(0,Talk,L"说话",!sleeping);
        key(1,info.feeding?UINT(Meal):UINT(Feed),info.feeding?L"进食中":L"投喂",
            info.feeding || info.canFeed,!info.feeding && s.satiety<30);
        key(2,Study,!info.focus?L"专注":info.paused?L"已暂停":info.rest?L"休息中":L"专注中");
        key(3,Diary,L"日记",true,info.unread);
        key(4,Daily,L"动作",!sleeping);key(5,Closet,L"换装");
        bool full=info.count>=int(Roster::capacity);
        auto foot=[&](int i,UINT id,const wchar_t* label,bool enabled=true){
            button(id,label,footerEdges[i]+2,267,footerEdges[i+1]-footerEdges[i]-4,35,Kind::Foot,-1,enabled);
        };
        foot(0,Add,full?L"已满":L"＋角色",!full);
        foot(1,Nap,sleeping?L"叫醒":L"休息");
        foot(2,Hide,L"隐藏",info.tray);
        foot(3,RemoveRole,L"退出");
        foot(4,Settings,L"设置");
        out.items.back().dot=info.update.dot();
    }else if(page==Daily || page==Personality || page==Special){
        out.heading=L"动作";
        bool unique=info.entry!=Scene::Idle;
        int stride=unique?82:123;
        for(int i=0;i<(unique?3:2);++i)
            button(Daily+i,i==0?L"日常":i==1?L"个性":L"专属",14+i*stride,59,stride-6,31,Kind::Tab,-1,true,page==Daily+i);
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
            for(int i=0;i<(page==Daily?int(std::size(choices))-16:16);++i){
                int j=i+(page==Daily?16:0);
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
            for(int i=0;i<costumeCount;++i){
                std::wstring name=costumes[i]==Costume::Kitty?L"Hello Kitty":roleNames[i];
                // Centre a short row without stretching its portraits or hit targets.
                int line=i/columns,used=std::min(columns,costumeCount-line*columns);
                int x=14+(columns-used)*step/2+i%columns*step;
                button((page==Add?AddClassic:Classic)+i,name,x,57+line*81,side,side,Kind::Portrait,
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
        const bool multiple=info.count>1;
        const int cell=multiple?76:117;
        if(multiple)button(RemoveRole,L"收起角色",14,197,cell,30);
        button(Data,L"数据管理",multiple?96:14,197,cell,30);
        button(Updates,L"检查更新",multiple?178:137,197,cell,30,Kind::Button,-1,true,false,info.update.dot());
        out.groups.push_back({231,L"所有园丁"});
        button(Care,L"主动关心",14,253,76,44,Kind::Switch,-1,true,s.care);
        button(Social,L"同伴活动",96,253,76,44,Kind::Switch,-1,true,s.social);
        button(FocusAntics,L"偶尔偷懒",178,253,76,44,Kind::Switch,-1,true,s.allowSlacking);
    }else if(page==Data){
        out.heading=L"数据管理";
        out.groups.push_back({50,L"所有园丁共享一份陪伴存档"});
        button(ExportSave,L"导出存档",14,78,117,36);
        button(ImportSave,L"导入存档",137,78,117,36);
        row(RecoverSave,L"恢复历史备份",122);
        row(OpenFolder,L"打开数据目录",166);
        out.groups.push_back({218,L"像素版  v" GARDEN_LABEL});
        row(ReleaseNotes,L"本次更新",245);
    }else if(page==Updates){
        using namespace updates;
        auto& u=info.update;
        out.heading=L"版本更新";
        std::wstring version=L"当前  v" GARDEN_LABEL;
        if(u.dot())version+=L"   →   v"+u.next.version;
        out.groups.push_back({53,version});
        out.groups.push_back({76,u.line()});
        if(u.dot()){
            for(int i=0;i<2;++i)if(!u.next.notes[i].empty())
                out.groups.push_back({100+21*i,L"· "+u.next.notes[i]});
        }else{
            out.groups.push_back({102,L"自动下载后，下次启动时安装。"});
            out.groups.push_back({123,L"专注、进食时不打扰你。"});
        }
        bool staged=u.phase==Phase::Ready || u.phase==Phase::Busy;
        if(u.dot() && !u.active()){
            button(staged?InstallUpdate:GetUpdate,staged?L"立即更新":L"下载更新",14,151,117,34,
                   Kind::Button,-1,true,true);
            button(Close,L"稍后再说",137,151,117,34);
        }else row(CheckUpdate,u.active()?u.line():L"检查更新",151,!u.active());
        for(int i=0;i<3;++i)
            button(Automatic+i,i==0?L"自动更新":i==1?L"仅提醒":L"手动检查",
                14+i*82,197,76,35,Kind::Button,-1,!u.active(),i==int(u.mode));
        button(ToggleReminder,L"园丁主动提醒",14,244,240,42,Kind::Switch,-1,true,u.remind);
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

inline Layout greeting(bool welcome,updates::Feature kind,unsigned variant){
    using updates::Feature;
    Layout page;page.page=News;
    bool wardrobe=welcome && kind==Feature::Skin;
    if(welcome){
        page.heading=wardrobe?L"有新衣服啦，帮我换上吗？":
            kind==Feature::Action?L"我学会新动作啦，想看看吗？":L"嘿嘿，发现我有哪里不一样吗？";
    }else{
        page.heading=kind==Feature::Skin?L"听说我有新衣服可以穿啦！":
            kind==Feature::Action?L"我又学会新本领啦！":
            variant%2?L"我有新变化啦，要不要看看？":L"花园里有新消息，来看看吗？";
    }
    UINT action=!welcome?UINT(Updates):wardrobe?UINT(Closet):kind==Feature::Action?UINT(Daily):UINT(ReleaseNotes);
    page.items.push_back({action,wardrobe?L"去换装":L"看看吧",14,38,117,30,Kind::Button,-1,true,true});
    page.items.push_back({Close,L"待会儿",137,38,117,30});
    return page;
}
}
