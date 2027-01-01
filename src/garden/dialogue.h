#pragma once
#include "animation.h"
#include "companion.h"
#include "touch_lines.h"
#include <mutex>
#include <random>

namespace garden::dialogue {
enum class Feeling { None, Tired, Happy, Quiet };
struct Reply {
    const wchar_t* label;
    const wchar_t* text;
    Scene motion=Scene::Nod;
    Feeling feeling=Feeling::None;
};
struct Turn {
    std::wstring text;
    Scene motion;
    Reply first,second;
};
struct Context {
    const companion::State& state;
    int day,hour;
    double now;
    Pace pace=Pace::Normal;
    int touch=-1;
    Food meal=Food::Count;
    study::Mode lesson=study::None;
    bool focus=false,paused=false,rest=false,working=false,reserved=false;
};

// A choice is the user's line. Never infer how they feel from idle time or
// record a branch as a completed action (e.g. actually handing over food).
inline constexpr Reply tired{L"有点累",L"那就先把肩膀松一松。\n我陪你歇会儿。",Scene::Stretch,Feeling::Tired};
inline constexpr Reply happy{L"挺开心的",L"那我也跟着高兴一下！\n喏，今天这朵花归你了。",Scene::Gift,Feeling::Happy};
inline constexpr Reply quiet{L"陪我待会儿",L"好呀。我就在这儿，\n不说话也没关系。",Scene::Nod,Feeling::Quiet};

inline Turn checkIn(Feeling feeling){
    if(feeling==Feeling::Tired)
        return {L"你刚才说有点累。\n现在好些了吗？",Scene::Think,
            {L"好多了",L"那就好。慢慢来，\n我跟得上你的。"},quiet};
    if(feeling==Feeling::Happy)
        return {L"刚才听你说挺开心的，\n我现在还有点想笑呢。",Scene::Shy,
            {L"一起笑吧",L"好呀！这下连我的纽扣眼\n都要笑弯了。",Scene::Cheer},
            {L"送我朵花吧",L"挑了半天，还是这朵最像你。",Scene::Gift}};
    return {L"刚才一起安静了一会儿。\n这回想听个小故事吗？",Scene::Nod,
        {L"想听",L"一只蜗牛爬了整整一天，\n只为睡在最香的那片花瓣上。",Scene::Think},quiet};
}

inline Turn duringMeal(Food food){
    static constexpr const wchar_t* lines[]{
        L"嘘，吸管里好像藏了颗珍珠。",L"草莓尖尖那一口最甜。",L"听见饼干咔嚓那一声了吗？",
        L"喝完会不会有一圈牛奶胡子？",L"冰淇淋要从哪边开始吃呢？",L"这块炸鸡的脆皮好香啊。",
        L"蛋糕的夹心藏得真好。",L"这片披萨的芝士能拉好长！"};
    static_assert(std::size(lines)==std::size(treats));
    return {lines[int(food)],Scene::Idle,
        {food==Food::MilkTea || food==Food::Milk?L"慢慢喝":L"慢慢吃",L"嗯，想把这个味道多留一会儿。"},
        {L"我也馋了",L"下回坐近一点，\n我们俩分着尝，好不好？"}};
}
inline Turn duringFocus(const Context& c){
    if(c.paused)return {L"时间先停在这儿。\n要一起喘口气吗？",Scene::Idle,
        {L"歇一歇",L"好，等你想继续了再开始。"},quiet};
    if(c.rest)return {L"休息时间，看看远处吧。\n你想看什么？",Scene::Idle,
        {L"看云",L"我喜欢边上毛茸茸的那种。"},
        {L"看你",L"哎？看得我有点不好意思了。"}};
    if(c.lesson==study::Phone)return {L"啊，手机……\n你替我保密，好不好？",Scene::Idle,
        {L"我也想玩",L"先忍一忍，休息时一起玩吧。"}, {L"抓到啦",L"嘘，我知道啦。"}};
    static constexpr Reply together{L"一起加油",L"嗯，你忙你的，我忙我的。\n待会儿见。"};
    static const Turn studyTalk[]{
        {L"这页我还想再读一遍。",Scene::Idle,
            {L"喜欢这页？",L"嗯，像碰见了一句\n自己一直想说的话。"},together},
        {L"我的笔记旁边还剩一小格。",Scene::Idle,
            {L"画朵小花吧",L"好，就当是我们的小记号。"},together},
        {L"你听，键盘敲起来像不像下雨？",Scene::Idle,
            {L"像小雨",L"那我敲轻一点，\n让它慢慢下。"},together},
        {L"我想给下一幅画选个颜色。",Scene::Idle,
            {L"嫩绿色",L"像刚冒头的小芽，我喜欢。"},
            {L"暖黄色",L"像傍晚落在桌上的那一小格光。"}},
        {L"平板翻页真快。\n可我有点想念纸张的声音。",Scene::Idle,
            {L"我也喜欢",L"尤其是旧书，翻开还有点香。"},together},
        {L"背卡片的时候，\n我会给难记的词编个小故事。",Scene::Idle,
            {L"比如呢",L"比如记住春天，\n就想一颗种子在伸懒腰。"},together}
    };
    static_assert(std::size(studyTalk)==study::lessons);
    if(unsigned(c.lesson)<study::lessons)return studyTalk[c.lesson];
    return {L"我也在。咱们慢慢来。",Scene::Idle,
        {L"给我打打气",L"先做眼前这一点点。\n我在旁边陪你呢。"},together};
}

inline Turn fromDiary(const companion::Entry& e,int daysAgo){
    const std::wstring when=daysAgo==0?L"今天":daysAgo==1?L"昨天":L"前几天";
    if(e.kind==companion::Kind::Focus)
        return {when+L"一起专注的"+std::to_wstring(e.detail?e.detail:25)+L"分钟，\n有你在，过得真快。",Scene::Nod,
            {L"我也觉得",L"下回也给我留个位置吧。",Scene::Shy},tired};
    const bool drink=e.detail==int(Food::MilkTea) || e.detail==int(Food::Milk);
    std::wstring food=treats[e.detail].name;
    if(e.detail==int(Food::Cake))food=std::wstring(ingredients[0][ingredient(e.recipe,0)])+food;
    const auto verb=e.costumes.size()>1?L"大家分的":drink?L"你给我喝的":L"你给我吃的";
    return {when+verb+food+L"，\n我还记得那个味道。",Scene::Think,
        {L"下次还给你",L"说好了哦。光是想想，\n我就有点期待了。",Scene::Shy},
        {L"换个口味呢",L"那就交给你挑。\n我喜欢拆开前猜一猜。",Scene::Nod}};
}

inline Turn timeOfDay(int hour){
    if(hour<5 || hour>=23)return {L"这么晚了，还想聊会儿吗？",Scene::Yawn,
        {L"再陪我一下",L"嗯。我把声音放轻一点。",Scene::Nod,Feeling::Quiet},
        {L"晚安",L"晚安。明天见面，\n我再给你挑朵花。",Scene::Wave}};
    if(hour<11)return {L"早呀。今天想怎么开头？",Scene::Wave,
        {L"慢慢来",L"那就从伸个懒腰开始吧。",Scene::Stretch},
        {L"来点干劲",L"一、二、三，出发！",Scene::Cheer}};
    if(hour<14)return {L"到中午了，\n你想怎么歇一会儿？",Scene::Stretch,
        {L"晒晒太阳",L"那我挨着你，蹭一点阳光。",Scene::Shy},quiet};
    if(hour<18)return {L"下午好。要是现在能溜出去，\n你想去哪儿？",Scene::Think,
        {L"逛花园",L"我带路！花架底下最凉快。",Scene::Beckon},
        {L"哪也不去",L"那我把花园搬来一点点。",Scene::Gift}};
    return {L"一天快过完啦。\n今天过得怎么样？",Scene::Wave,happy,tired};
}

inline const Turn topics[]{
    {L"你来啦。今天过得怎么样？",Scene::Wave,happy,tired},
    {L"我在想，给花圃留一小块地，\n我们种什么好？",Scene::Think,
        {L"草莓",L"那就种在最向阳的地方。\n第一颗熟的留给你。",Scene::Nod},
        {L"小雏菊",L"再留一条窄窄的小路，\n刚好够我们并排走。",Scene::Beckon}},
    {L"想不想知道，\n我为什么喜欢小雏菊？",Scene::Shy,
        {L"为什么呀",L"它们长得矮矮的，\n蹲下来才看得到一大片。",Scene::Gift},quiet},
    {L"要是下雨了，\n你会躲在哪儿听雨？",Scene::Think,
        {L"窗边",L"那我坐旁边，\n我们各挑一滴雨珠比赛。"},
        {L"屋檐下",L"往里挪一点，\n我的草帽还能遮住半个你。",Scene::Shy}},
    {L"你想要我给你打打气，\n还是就陪一会儿？",Scene::Nod,
        {L"给我打气",L"来，手借我一下。\n咱们把这点勇气分一分。",Scene::Beckon},quiet},
    {L"猜猜我的口袋里，\n除了种子还能放什么？",Scene::Think,
        {L"一颗糖",L"糟了，和种子混在一起，\n春天会长出糖果树吗？",Scene::Puzzled},
        {L"一封信",L"嗯，信很短，就一句话。\n见到你真好。",Scene::Shy}},
    {L"花束最后还差一样东西。\n帮我选选？",Scene::Beckon,
        {L"一根丝带",L"好，打个有点歪的蝴蝶结。\n这样你就认得是我系的。",Scene::Gift},
        {L"一张小卡片",L"写好了，送给今天的你。",Scene::Gift}},
    {L"你愿意听一个很短、\n很短的故事吗？",Scene::Nod,
        {L"讲给我听",L"有颗种子睡过了春天。\n后来，它开成了一朵秋菊。",Scene::Gift},
        {L"今天有点累",L"那故事留到下次。\n今天先靠一会儿吧。",Scene::Shy,Feeling::Tired}},
    {L"要给一只小蜗牛取名字，\n你会叫它什么？",Scene::Think,
        {L"慢慢",L"慢慢也很好呀，\n它走到哪儿都带着家。"},
        {L"闪电",L"噗，它大概得用一下午，\n才能冲过一片叶子。",Scene::Cheer}},
    {L"我有两朵花，\n你想先挑哪一朵？",Scene::Gift,
        {L"开得最好的",L"好眼光，我也最喜欢这朵。",Scene::Shy},
        {L"还没开的",L"那就一起等，\n看看它究竟是什么颜色。"}}
};

// Shared only for the life of this process. A reply belongs to the window
// showing it, but only one Emma should bring up a feeling or a diary entry.
class Conversation {
    std::mutex gate;
    std::minstd_rand random;
    Feeling feeling=Feeling::None;
    double since=0,recallAfter=0,hungerAfter=0;
    int day=0,period=-1;
    std::wstring lastActivity;
    std::array<int,4> recent{-1,-1,-1,-1};
    unsigned offset=0;
    struct LastMemory {
        int day=-1,detail=0,recipe=0;
        companion::Kind kind=companion::Kind::Meal;
    } last;
    Turn smallTalk(Pace pace){
        int pick=-1;
        // Look at a bounded set of alternatives, without touching the animation RNG.
        int best=-1;
        for(int i=0;i<int(std::size(topics));++i){
            if(std::find(recent.begin(),recent.end(),i)!=recent.end())continue;
            bool soft=topics[i].motion==Scene::Think || topics[i].motion==Scene::Shy;
            int score=int(random()%100);
            if((soft && pace==Pace::Quiet) || (!soft && pace==Pace::Lively))score+=32;
            if(score>best){best=score;pick=i;}
        }
        recent[offset++%recent.size()]=pick;
        return topics[pick];
    }
public:
    explicit Conversation(unsigned seed):random(seed){}
    void answer(Feeling f,double now,int today){
        if(f==Feeling::None)return;
        std::lock_guard lock(gate);
        feeling=f;since=now;day=today;
    }
    Turn open(const Context& c,bool more=false){
        std::lock_guard lock(gate);
        if(more)return smallTalk(c.pace);
        if(c.focus || unsigned(c.meal)<std::size(treats) || c.working){
            auto activity=c.focus?duringFocus(c):unsigned(c.meal)<std::size(treats)?duringMeal(c.meal):
                Turn{L"我在这儿陪你忙。\n想歇一小会儿吗？",Scene::Idle,tired,quiet};
            if(lastActivity==activity.text)return smallTalk(c.pace);
            lastActivity=activity.text;
            return activity;
        }
        lastActivity.clear();
        if(c.touch>=0 && unsigned(c.touch)<std::size(touch::recall)){
            static constexpr Reply respond[]{
                {L"喜欢就好",L"喜欢呀。下次也轻轻的，\n就像刚才那样。",Scene::Shy},
                {L"你笑了呀",L"被你发现啦，我还想装正经呢。",Scene::Shy},
                {L"下次还牵",L"说好啦，下回换我先伸手。",Scene::Beckon}};
            return {touch::recall[c.touch][random()%3],Scene::Shy,respond[c.touch],quiet};
        }
        if(feeling!=Feeling::None && (day!=c.day || c.now-since>1200))feeling=Feeling::None;
        if(feeling!=Feeling::None && c.now-since>=45){
            auto follow=checkIn(feeling);feeling=Feeling::None;return follow;
        }
        if(c.state.satiety<30 && !c.reserved && c.now>=hungerAfter){
            hungerAfter=c.now+900;
            return {c.state.satiety<10?L"咕噜噜……你听见了吗？\n是我的肚子先打招呼了。":L"有点饿啦，想和你一起吃点心。",
                Scene::Shy,{L"等会儿一起吃",L"好呀，等你有空再一起挑。"},
                {L"先聊一会儿",L"嗯，比起点心，\n我更想听听你的声音。",Scene::Nod}};
        }
        if(c.now>=recallAfter){
            int budget=24;
            for(const auto& d:c.state.days){
                if(d.day<c.day-7 || !budget)break;
                if(d.day>c.day)continue;
                for(const auto& e:d.entries){
                    if(!budget)break;
                    --budget;
                    using companion::Kind;
                    if(e.kind!=Kind::Focus && (e.kind!=Kind::Meal || unsigned(e.detail)>=std::size(treats) ||
                       (e.detail==int(Food::MilkTea) && e.recipe!=companion::milkTeaRecipe) ||
                       unsigned(e.recipe)>=125))continue;
                    if(last.day==d.day && last.kind==e.kind && last.detail==e.detail && last.recipe==e.recipe)continue;
                    last={d.day,e.detail,e.recipe,e.kind};
                    recallAfter=c.now+600;
                    return fromDiary(e,c.day-d.day);
                }
            }
        }
        int slot=c.day*5+(c.hour<5 || c.hour>=23?0:c.hour<11?1:c.hour<14?2:c.hour<18?3:4);
        if(period!=slot){
            period=slot;
            return timeOfDay(c.hour);
        }
        return smallTalk(c.pace);
    }
};
}
