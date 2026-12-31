#pragma once
#include "update_install.h"
#include <memory>
#include <mutex>
#include <thread>
#include <ctime>
#include <string_view>

namespace garden::updates {
constexpr UINT wake=WM_APP+91,changed=WM_APP+92,offer=WM_APP+93,choose=WM_APP+94;
enum class Mode { Auto,Notify,Manual };
enum class Phase { Idle,Checking,Latest,Available,Downloading,Ready,Offline,Invalid,Failed,Busy };
enum class Request { Check,Download,Install,Auto,Notify,Manual,Toggle,Seen,Deferred };
struct Status {
    Mode mode=Mode::Auto;
    Phase phase=Phase::Idle;
    bool remind=true;
    Release next;
    bool active()const{return phase==Phase::Checking || phase==Phase::Downloading;}
    bool dot()const{return next.code>current;}
    const wchar_t* line()const{
        switch(phase){
        case Phase::Idle:return L"可随时检查新版本";
        case Phase::Checking:return L"正在检查更新…";
        case Phase::Latest:return L"已是最新版本";
        case Phase::Available:return L"发现新版本";
        case Phase::Downloading:return L"正在后台下载…";
        case Phase::Ready:return mode==Mode::Auto?L"已下载，下次启动安装":L"已下载，可以安装";
        case Phase::Offline:return L"暂时无法连接，稍后再试";
        case Phase::Invalid:return L"未通过签名或文件校验";
        case Phase::Busy:return L"请先结束专注或进食";
        default:return L"更新未完成，请重试";
        }
    }
};
struct Channel {
    // Only the desktop publishes. Pet windows send commands through this
    // queue so an external window message cannot initiate an installation.
    DWORD owner=GetCurrentThreadId();
    std::mutex lock;
    Status state;
    std::vector<Request> requests;
    std::array<bool,8> invited{};
    std::array<RECT,8> occupied{};
    bool welcome=false;
    Feature feature=Feature::General;
    // Compiled into the signed executable. Old clients still read the same manifest.
    std::string_view showcase=GARDEN_SHOWCASE;
    Status view(){std::lock_guard<std::mutex> guard(lock);return state;}
    void send(Request action){
        std::lock_guard<std::mutex> guard(lock);
        requests.push_back(action);
        PostThreadMessageW(owner,wake,0,0);
    }
};
struct Task {
    std::atomic<bool> stop{false},done{false},downloading{false};
    Phase result=Phase::Offline;
    Release next;
    std::string manifest;
    void perform(const Files& files,bool automatic,DWORD owner){
        if(manifest.empty()){
            std::string data;
            if(!fetch(L"latest/download/gardener.update",1024,stop,[&](const char* p,DWORD n){
                data.append(p,n);return true;
            }))return;
            manifest=std::move(data);
        }
        if(!parse(manifest,next)){result=Phase::Invalid;return;}
        if(next.code<=current){result=Phase::Latest;DeleteFileW((files.dir+L"available.update").c_str());return;}
        if(!stop)writeSmall(files.dir+L"available.update",manifest);
        if(!automatic){result=Phase::Available;return;}
        downloading=true;PostThreadMessageW(owner,wake,0,0);
        result=download(files,next,manifest,stop)?Phase::Ready:Phase::Failed;
    }
};
inline bool due(unsigned long long now,unsigned long long last){
    return !last || now<last || now-last>=86400;
}
class Manager {
    std::shared_ptr<Task> task;
    std::string manifest;
    ULONGLONG checkAt=0,promptAt=0;
    UINT_PTR timer=0;
    bool welcome=false;
    Feature gift=Feature::General;
    unsigned long long seen=0;
    void begin(bool downloadNow){
        if(task || status.phase==Phase::Ready)return;
        task=std::make_shared<Task>();
        if(downloadNow)task->manifest=manifest;
        if(!downloadNow)files.put(L"Last",std::time(nullptr));
        auto owner=channel->owner;
        status.phase=downloadNow?Phase::Downloading:Phase::Checking;
        try{
            std::thread([job=task,f=files,owner,automatic=downloadNow || status.mode==Mode::Auto](){
                SetThreadPriority(GetCurrentThread(),THREAD_PRIORITY_BELOW_NORMAL);
                try{job->perform(f,automatic,owner);}catch(...){job->result=Phase::Failed;}
                job->done=true;
                if(!job->stop)PostThreadMessageW(owner,wake,0,0);
            }).detach();
        }catch(...){status.phase=Phase::Failed;task.reset();}
    }
    bool wantsPrompt()const{
        return status.remind && (welcome || (status.dot() && seen!=status.next.code && !status.active()));
    }
    void schedule(){
        if(timer){KillTimer(nullptr,timer);timer=0;}
        ULONGLONG now=GetTickCount64(),next=0;
        if(!task && status.mode!=Mode::Manual && status.phase!=Phase::Ready && status.phase!=Phase::Busy)next=checkAt;
        if(wantsPrompt() && (!next || promptAt<next))next=promptAt;
        if(next)timer=SetTimer(nullptr,0,UINT(next>now?next-now:50),nullptr);
    }
public:
    Files files{L""};
    Status status;
    std::shared_ptr<Channel> channel=std::make_shared<Channel>();
    ~Manager(){
        if(task)task->stop=true;
        if(timer)KillTimer(nullptr,timer);
    }
    bool isTimer(WPARAM id)const{return timer && timer==id;}
    bool open(const Path& root,bool updated){
        files=Files(root);
        if(!files.init()){
            status.phase=Phase::Failed;status.mode=Mode::Manual;channel->state=status;return false;
        }
        status.mode=Mode(std::min(2ULL,files.get(L"Mode")));
        status.remind=!files.get(L"Silent");
        seen=files.get(L"Seen");
        auto now=GetTickCount64(),last=files.get(L"Last"),utc=(unsigned long long)std::time(nullptr);
        checkAt=now+(due(utc,last)?60000:std::max(60000ULL,(last+86400-utc)*1000));
        promptAt=now+4000;
        Release r;
        if(updated){
            if(files.get(L"Welcomed")!=current && parse(readSmall(files.manifest),r) && r.code==current){
                gift=r.feature;welcome=true;
                files.put(L"Gift",current);files.put(L"Kind",unsigned(gift));
            }
        }else{
            DeleteFileW(files.helper.c_str());
            // A friend manually replacing v1.1 gets the welcome as well.
            auto previous=readSmall(root+L"\\last-build");
            auto split=previous.rfind('.');
            if(split!=std::string::npos){
                auto old=versionCode(previous.substr(0,split));
                if(old && old<current && files.get(L"Welcomed")!=current){
                    constexpr std::string_view demo=GARDEN_SHOWCASE;
                    auto kind=demo.substr(0,5)=="skin:"?Feature::Skin:
                              demo.substr(0,7)=="action:"?Feature::Action:Feature::General;
                    files.put(L"Gift",current);files.put(L"Kind",unsigned(kind));
                }
            }
            if(files.get(L"Gift")==current){
                welcome=true;gift=Feature(std::min(2ULL,files.get(L"Kind")));
            }
            if(files.staged(r)){
                status.next=r;status.phase=Phase::Ready;
                if(status.mode==Mode::Auto && !files.get(L"Failed") &&
                   GetFileAttributesW((root+L"\\emergency.dat").c_str())==INVALID_FILE_ATTRIBUTES &&
                   launchHelper(files))return true;
            }else{
                auto cached=readSmall(files.dir+L"available.update");
                if(parse(cached,r) && r.code>current){
                    manifest=std::move(cached);status.next=r;status.phase=Phase::Available;
                }
                if(files.get(L"Failed"))status.phase=Phase::Failed;
            }
        }
        channel->state=status;
        schedule();return false;
    }
    // Called only for this manager's timer, a user command or a worker completion.
    template<class Broadcast,class Prompt>
    bool tick(bool busy,Broadcast broadcast,Prompt prompt){
        auto now=GetTickCount64();
        bool install=false;
        if(task && task->done){
            status.phase=task->result;
            if(task->next.code>current){status.next=task->next;manifest=task->manifest;}
            else {status.next={};manifest.clear();}
            if(status.phase==Phase::Ready)files.put(L"Failed",0);
            task.reset();
        }else if(task && task->downloading)status.phase=Phase::Downloading;
        std::vector<Request> batch;
        {std::lock_guard<std::mutex> guard(channel->lock);batch.swap(channel->requests);}
        for(auto action:batch){
            switch(action){
            case Request::Check:begin(false);checkAt=now+86400000;break;
            case Request::Download:begin(true);break;
            case Request::Install:
                if(status.phase==Phase::Ready || status.phase==Phase::Busy){
                    if(busy)status.phase=Phase::Busy;
                    else install=true;
                }
                break;
            case Request::Auto:case Request::Notify:case Request::Manual:
                status.mode=Mode(int(action)-int(Request::Auto));
                files.put(L"Mode",unsigned(status.mode));
                if(status.mode==Mode::Auto && status.phase==Phase::Available)begin(true);
                break;
            case Request::Toggle:
                status.remind=!status.remind;files.put(L"Silent",!status.remind);break;
            case Request::Seen:
                if(welcome){welcome=false;files.put(L"Gift",0);files.put(L"Welcomed",current);promptAt=now+60000;}
                else {seen=status.next.code;files.put(L"Seen",seen);}
                break;
            case Request::Deferred:promptAt=now+5000;break;
            }
        }
        if(!task && status.mode!=Mode::Manual && now>=checkAt && status.phase!=Phase::Ready &&
           status.phase!=Phase::Busy){begin(false);checkAt=now+86400000;}
        {
            std::lock_guard<std::mutex> guard(channel->lock);
            channel->state=status;channel->welcome=welcome;
            channel->feature=welcome?gift:status.next.feature;
        }
        broadcast();
        if(wantsPrompt() && now>=promptAt){
            promptAt=now+(!busy && prompt()?15000:5000);
        }
        schedule();return install;
    }
};
}
