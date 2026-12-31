#pragma once
#include "touch.h"

namespace garden::touch {
// Indexed by Action. No file parsing or string construction on a render tick.
inline constexpr const wchar_t* lines[][5]={
    {L"嗯，听见啦。",L"你来啦！",L"我在呢。",L"嗯嗯，交给我吧。",L"又长高一点了吗？"},
    {L"歪一点，刚好看见你。",L"想跟我说什么呀？",L"猜猜我在想什么。",L"这样看你更清楚。",L"头发上沾了花瓣吗？"},
    {L"哪有落叶呀？",L"甩一甩，就好啦。",L"头发要乱啦。",L"是你呀，吓我一跳！",L"让我把花粉抖掉。"},
    {L"哎呀，痒！",L"差一点就躲开啦。",L"你的手凉凉的。",L"慢一点嘛。",L"捉到我啦！"},
    {L"这边也有小雀斑吗？",L"我看到你啦。",L"是不是沾到泥了？",L"咦，怎么啦？",L"你在看我的纽扣吗？"},
    {L"靠近点，悄悄说。",L"这边听得清。",L"你也笑一下嘛。",L"让我瞧瞧你。",L"有个秘密要告诉我？"},
    {L"来，点一下掌心！",L"击个掌吧！",L"手举好啦，换你了。",L"接住，啪！",L"碰一下我的手心吧。"},
    {L"嗨，我在这里！",L"给你挥挥手。",L"今天见到你真好。",L"忙完啦？",L"送你一阵小风。"},
    {L"过来瞧一瞧。",L"来我这边坐坐。",L"跟我来呀。",L"给你留了个位子。",L"再近一点点。"},
    {L"这儿有片小叶子。",L"帮我看看，整齐了吗？",L"线头藏好啦。",L"拍掉一点花粉。",L"衣服弄皱了呢。"},
    {L"谢谢你来看我。",L"欢迎光临小花园。",L"今天也请多关照。",L"送你一个小小的敬礼。",L"很高兴认识你。"},
    {L"一起伸个懒腰？",L"舒展一下，真好。",L"肩膀放松一点吧。",L"像花苞那样，慢慢打开。",L"深呼吸，呼——"},
    {L"脚尖也怕痒。",L"哎，差点踩到你。",L"这只脚先藏好。",L"让我躲一下！",L"有小虫子吗？"},
    {L"嗒、嗒，听到了吗？",L"跟着我打拍子吧。",L"一二，一二。",L"给你打一小段节拍。",L"这里踩起来脆脆的。"},
    {L"换只脚歇歇。",L"再站稳一点。",L"给你让一点位置。",L"悄悄挪一步。",L"要一起散步吗？"},
    {L"你想看看这个？",L"拿高一点给你看。",L"我带着呢。",L"在这里呀！",L"小心，我拿稳了。"},
    {L"咦，是这里吗？",L"让我仔细瞧瞧。",L"还好，完好无损。",L"今天也带齐了。",L"你比我还细心。"},
    {L"看，这可是我的宝贝。",L"给你看看这一面。",L"喜欢这个吗？",L"这边看得更清楚。",L"我一直带着它。"},
    {L"好舒服，再摸一下嘛。",L"嗯，刚刚好。",L"好像吹过一阵暖风。",L"再待一会儿吧。",L"这下头发理顺啦。"},
    {L"脸都暖起来了。",L"就这样靠一会儿。",L"好轻呀。",L"被你发现我在笑啦。",L"这边也暖暖的。"},
    {L"嗯，牵住你啦。",L"刚才的手心好暖。",L"一起走一小段吧。",L"有你在就不怕迷路了。",L"我会陪着你的。"},
    {L"啪！说好啦。",L"我们真有默契！",L"接到啦！",L"今天也一起加油。",L"击掌成功！"},
    {L"帮我扶一下呀。",L"谢谢你搭把手。",L"另一只手空着呢。",L"一起拿就轻多了。",L"这下稳多了。"}
};
static_assert(sizeof(lines)/sizeof(lines[0])==Press);
inline constexpr const wchar_t* repeat[][2]={
    {L"好啦，头发都蓬起来了。",L"还要再摸摸吗？"},
    {L"换另一边试试？",L"等一下，笑得脸都酸啦。"},
    {L"你的手还在这儿呀。",L"下次也一起牵手吧。"},
    {L"这次真的整齐啦。",L"还有哪里要整理吗？"},
    {L"让我站稳一下嘛。",L"我快学会你的节拍了。"},
    {L"这么喜欢它呀？",L"我再给你看看。"}
};
inline constexpr const wchar_t* recall[][3]={
    {L"刚才你摸过的地方还暖着呢。",L"头发还软乎乎的。",L"刚才好舒服，差点睡着了。"},
    {L"我的脸还有点热呢。",L"刚才那一下好轻。",L"刚才被你碰得有点痒。"},
    {L"刚刚牵手的感觉真好。",L"手心里还留着一点暖意。",L"下一段路也一起走吧。"}
};
struct Voice {
    unsigned char last[Press]{};
    Part previous=Miss;
    int times=0;
    double recent=0,ready=0,due=0,promptUntil=0;
    bool promptVisible(double now) const {return now<promptUntil;}
    const wchar_t* pending=nullptr;
    Action waiting=Rest;
    void cancel(){pending=nullptr;}
    void queue(Sequence& rng,Action action,Part part,double now,double delay){
        pending=nullptr;
        times=previous==part && now-recent<8?std::min(10,times+1):1;
        previous=part;recent=now;
        if((now<ready && action!=Clap) || !Hit{part}.interactive() || action<0 || action>=Press)return;
        waiting=action;
        if(times>=3 && action<Stroke && action!=Invite)pending=repeat[group(part)][(times-3)%2];
        else{
            if(action<Stroke && action!=Invite && rng.next()%6==0)return;
            int pick=int(rng.next()%5);
            if(pick+1==last[action])pick=(pick+1+int(rng.next()%4))%5;
            last[action]=static_cast<unsigned char>(pick+1);
            pending=lines[action][pick];
        }
        due=now+delay;
    }
    const wchar_t* pop(double now){
        if(!pending || now<due)return nullptr;
        auto text=pending;pending=nullptr;
        if(now-due>.75)return nullptr;
        ready=now+(times>=3?8:4);
        return text;
    }
};
}
