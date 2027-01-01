#include "../src/garden/companion_store.h"
#include <cassert>
#include <cstdio>

using namespace garden;
using namespace garden::companion;

static void growing(){
    State s;
    s.level=L"5";s.xp=98;
    assert(s.add(12)&&s.level==L"6"&&s.xp==10);
    s.level.assign(50,L'9');s.xp=99;
    assert(s.add(1)&&s.level==L"1"+std::wstring(50,L'0')&&s.xp==0);
    assert(!s.advance(149999)&&s.satiety==60);
    assert(s.advance(1)&&s.satiety==59);
    assert(s.advance(3450000)&&s.satiety==36);
    State frequent;
    for(int i=0;i<150000;++i)assert(frequent.advance(1)==(i==149999));
    assert(frequent.satiety==59 && frequent.drainMs==0);
    State old;
    old.drainMs=449999;
    assert(old.advance(1)&&old.drainMs==2&&old.satiety==59);
    assert(old.advance(UINT64_MAX)&&old.satiety==0&&!old.advance(150000));
    for(int i=0;i<4;++i) {
        constexpr int reward[]{6,3,1,0};
        assert(s.touch(10,i%3,i)==reward[i]);
    }
    assert(s.totalTouches==4 && s.xp==10);
    assert(s.touch(11,1,2)==6 && s.touch(10,1,1)==0 && s.touch(11,0,3)==3);
    assert(s.focus(11,3)==18 && s.totalFocus==1);
    for(int i=12;i<50;++i)s.record(i,Kind::Social,2,1,0,3);
    assert(s.days.size()==30&&s.days.front().day==49&&s.days.back().day==20);
    s.record(49,Kind::Social,2,1,0,3);
    const auto& e=s.days.front().entries.front();
    assert(e.count==2&&e.costumes==std::vector<int>({2,3}));
}

static void meals(){
    State s; Meals m;
    auto a=m.begin(s,Food::Strawberry,0,2,{{10,1}});
    auto b=m.begin(s,Food::Strawberry,0,2,{{11,1}});
    assert(a.id&&b.id&&a.id!=b.id&&m.reserved()==10&&s.satiety==60);
    assert(m.begin(s,Food::MilkTea,0,1,{{10,1}}).reason==Reason::Busy);
    m.cancel(b.id);
    assert(!m.bite(s,b.id,11,1,12).accepted&&!m.busy(11));
    assert(!m.bite(s,b.id,10,1,12).accepted);
    assert(!m.bite(s,a.id,99,1,12).accepted);
    assert(!m.bite(s,a.id,10,3,12).accepted&&!m.bite(s,a.id,10,0,12).accepted);
    auto r=m.bite(s,a.id,10,2,12);
    assert(r.accepted&&!r.completed&&m.reserved()==3&&s.satiety==62&&s.xp==0&&s.days.empty());
    assert(!m.bite(s,a.id,10,2,12).accepted);
    s.xp=98;
    r=m.bite(s,a.id,10,1,13);
    assert(r.up&&r.completed&&r.gain==12&&s.level==L"2"&&s.satiety==65&&s.xp==10);
    assert(s.totalMeals==1&&s.days.front().day==13&&!m.active(a.id));
    s.satiety=85;
    a=m.begin(s,Food::Strawberry,0,1,{{11,0}});
    b=m.begin(s,Food::MilkTea,0,1,{{12,2}});
    assert(a.id&&b.id&&m.reserved()==15);
    m.cancel(b.id);
    m.cancel(a.id);
    s.satiety=89;
    auto cap=m.begin(s,Food::Pizza,0,2,{{1,0}});
    assert(cap.id&&m.reserved()==11);
    m.bite(s,cap.id,1,1,13);
    b=m.begin(s,Food::MilkTea,0,1,{{2,1}});
    assert(b.id&&m.reserved()==6&&m.bite(s,b.id,2,1,13).completed&&s.satiety==94);
    m.bite(s,cap.id,1,2,13);
    assert(s.satiety==100);
    for(int value:{100,90,99}){
        s.satiety=value;
        auto shared=m.begin(s,Food::Pizza,0,3,{{1,2},{2,1}});
        assert(shared.id&&m.reserved()==100-value);
        const auto before=s.totalMeals;
        for(int i=1;i<=3;++i)for(int id:{1,2}){
            auto bite=m.bite(s,shared.id,id,i,14);
            assert(bite.accepted&&bite.completed==(i==3&&id==2)&&s.satiety<=100);
        }
        assert(s.totalMeals==before+1&&s.satiety==100&&!m.reserved());
    }

    State simultaneous;
    auto bucket=m.begin(simultaneous,Food::Chicken,0,2,{{1,0}});
    auto glass=m.begin(simultaneous,Food::Milk,0,1,{{2,2}});
    assert(bucket.id&&glass.id&&m.reserved()==28);
    assert(m.bite(simultaneous,bucket.id,1,1,2).accepted);
    assert(m.bite(simultaneous,glass.id,2,1,2).completed);
    m.leave(1,cap.id); // loser of a late delivery cannot drop a newer meal
    assert(m.bite(simultaneous,bucket.id,1,2,2).completed);
    assert(simultaneous.xp==12&&simultaneous.totalMeals==2&&simultaneous.satiety==88);

    State t;
    auto cake=m.begin(t,Food::Cake,47,2,{{1,0},{2,0},{3,4}});
    t.recipe=22;
    for(int i=1;i<=3;++i) {
        assert(m.bite(t,cake.id,i,1,14).accepted);
        auto done=m.bite(t,cake.id,i,2,14);
        assert(t.satiety==60+10*i);
        assert(done.completed==(i==3));
        m.leave(i);
    }
    assert(t.totalMeals==1&&t.xp==8&&t.recipe==22);
    const auto& entry=t.days.front().entries.front();
    assert(entry.kind==Kind::Meal&&entry.recipe==47&&entry.costumes==std::vector<int>({0,0,4}));

    State partial;
    auto c=m.begin(partial,Food::Cake,0,2,{{1,2},{2,1}});
    assert(!m.bite(partial,c.id,1,1,22).completed);
    m.leave(2);
    assert(!m.bite(partial,c.id,2,2,22).accepted&&m.reserved()==8);
    assert(!m.bite(partial,c.id,1,2,22).completed);
    assert(!m.active(c.id)&&m.reserved()==0&&partial.satiety==75&&partial.xp==0&&partial.days.empty());
    assert(!m.begin(partial,Food::Cake,0,1,{{1,0},{1,1}}).id);
    assert(!m.begin(partial,Food::Cake,0,65,{{1,0}}).id);
    auto maxBites=m.begin(partial,Food::Cookie,0,64,{{1,0}});
    assert(m.bite(partial,maxBites.id,1,64,23).accepted);
    assert(!m.bite(partial,maxBites.id,1,64,23).accepted);
    m.cancel(maxBites.id);

    for(int n=1;n<=8;++n)for(int f=0;f<8;++f) {
        State test;
        std::vector<Person> group;
        for(int i=0;i<n;++i)group.push_back({uint64_t(i),int(costumes[i%costumeCount])});
        auto start=m.begin(test,Food(f),32,3,group);
        assert(start.id);
        constexpr int gain[]{12,5,8,10,15,18,30,35};
        int bites=0;
        for(int j:{3,1,2})for(int i=n-1;i>=0;--i) {
            auto result=m.bite(test,start.id,i,j,100);
            ++bites;
            assert(result.accepted&&result.completed==(bites==n*3));
            assert(test.satiety==60+gain[f]*bites/(n*3));
            assert(m.reserved()+test.satiety==60+gain[f]);
            assert(!m.bite(test,start.id,i,j,100).accepted);
        }
        assert(test.xp==(f==1||f==6?12:8)&&test.totalMeals==1);
        assert(test.days.front().entries.front().costumes.back()==int(costumes[(n-1)%costumeCount]));
    }
}

static void mealRewards(){
    for(int level:{0,29,30,69,70,89,90,95,98,99,100}){
        for(auto food:{Food::MilkTea,Food::Strawberry,Food::Cake}){
            State s;Meals m;
            s.satiety=level;
            const int gain=treats[int(food)].gain;
            const int room=std::min(gain,100-level);
            int expected=level<30?12:level<70?8:level<90?4:level<100?2:0;
            if(food!=Food::MilkTea)expected=expected*3/2;
            expected=expected*room/gain;
            auto both=m.begin(s,food,32,2,{{1,0},{2,1}});
            assert(both.id && m.reserved()==room && both.before==appetite(level));
            for(int j:{2,1})for(int i:{1,2}){
                auto r=m.bite(s,both.id,i,j,22);
                assert(!m.bite(s,both.id,i,j,22).accepted);
                assert(r.accepted && r.gain==((j==1&&i==2)?expected:0));
            }
            assert(s.xp==expected && s.satiety==level+room && s.totalMeals==1 && m.empty());
        }
    }
    // All eight windows order before any of them swallows. Finishing in
    // reverse order cannot reclaim the six points already promised.
    State s;Meals m;s.satiety=94;s.xp=98;
    Start orders[8];
    for(int i=0;i<8;++i){
        orders[i]=m.begin(s,Food::MilkTea,0,1,{{uint64_t(i),0}});
        assert(orders[i].id && m.reserved()==6);
        assert(orders[i].before==(i?Appetite::Full:Appetite::AlmostFull));
    }
    for(int i=7;i>=0;--i){
        auto done=m.bite(s,orders[i].id,i,1,22);
        assert(done.completed && !done.up && done.gain==(i?0:1));
    }
    assert(s.satiety==100 && s.xp==99 && s.totalMeals==8);
    // A full meal stays worth zero if the clock ticks before the last bite.
    auto full=m.begin(s,Food::Strawberry,0,1,{{8,0}});
    assert(s.advance(150000));
    assert(m.bite(s,full.id,8,1,22).completed && s.xp==99 && s.satiety==99);
    auto first=m.begin(s,Food::Cake,32,1,{{1,0}});
    m.cancel(first.id);
    assert(m.reserved()==0 && !m.bite(s,first.id,1,1,22).accepted);
    assert(s.advance(5*150000) && s.satiety==94);
    auto last=m.begin(s,Food::MilkTea,0,1,{{1,0}});
    assert(m.bite(s,last.id,1,1,22).up && s.level==L"2" && !s.xp);
}

static void anotherProcess(const std::wstring& root) {
    wchar_t self[MAX_PATH]{};
    assert(GetModuleFileNameW(nullptr,self,MAX_PATH)>0);
    auto command=std::wstring(L"\"")+self+L"\" --check-lock \""+root+L"\"";
    STARTUPINFOW info{sizeof(info)};
    PROCESS_INFORMATION proc{};
    assert(CreateProcessW(self,command.data(),nullptr,nullptr,FALSE,CREATE_NO_WINDOW,
                          nullptr,nullptr,&info,&proc));
    CloseHandle(proc.hThread);
    DWORD exitCode=1;
    assert(WaitForSingleObject(proc.hProcess,5000)==WAIT_OBJECT_0);
    assert(GetExitCodeProcess(proc.hProcess,&exitCode)&&!exitCode);
    CloseHandle(proc.hProcess);
}

static void storage() {
    const std::wstring root=L"build\\progress-"+std::to_wstring(GetCurrentProcessId());
    const auto file=root+L"\\companion.dat",temp=root+L"\\companion.tmp";
    assert(CreateDirectoryW(root.c_str(),nullptr));
    auto known=root+L"\\settings.ini";
    HANDLE h=CreateFileW(known.c_str(),GENERIC_WRITE,0,nullptr,CREATE_NEW,0,nullptr);
    assert(h!=INVALID_HANDLE_VALUE);
    CloseHandle(h);
    {
        Store store,second;
        State s;
        assert(store.open(root,s)==Load::Fresh);
        assert(second.open(root,s)==Load::Busy&&!second.save(s));
        anotherProcess(root);
        s.firstDay=120;
        s.favorites.set(124);s.favorites.set(1);s.favored=Food::Pizza;
        s.level.assign(100,L'7');
        s.focusCarry=23;s.lastMinutes=115;s.allowSlacking=false;
        s.totalFocusMs=9876543210ULL;
        s.recipe=39;s.care=false;s.lastGiftDay=150;s.lastSeenUtc=1888888888;
        s.touch(149,2,3);
        s.record(150,Kind::Touch,6,0); // Legacy entry with a retired costume ID.
        s.record(150,Kind::Gift,int(Costume::Tulip),int(Food::Cake),39);
        s.advance(2100);
        Meals local;
        auto start=local.begin(s,Food::Cake,0,2,{{1,0}});
        assert(local.bite(s,start.id,1,1,150).accepted);
        assert(store.save(s));
        assert(CreateDirectoryW(temp.c_str(),nullptr));
        s.recipe=37;
        assert(!store.save(s));
        assert(RemoveDirectoryW(temp.c_str()));
    }
    {
        Store store;
        State s;
        assert(store.open(root,s)==Load::Loaded);
        assert(s.recipe==39&&s.favorites.count()==2&&s.favorites[124]&&s.favorites[1]);
        assert(s.lastMinutes==115 && !s.allowSlacking && s.focusCarry==23);
        assert(s.totalFocusMs==9876543210ULL);
        assert(!s.care&&s.social&&s.favored==Food::Pizza&&s.firstDay==120);
        assert(s.satiety==75&&s.totalMeals==0&&s.totalTouches==1&&s.drainMs==6300);
        assert(s.level==std::wstring(100,L'7')&&s.xp==6&&s.lastGiftDay==150&&s.lastSeenUtc==1888888888);
        assert(s.touch(149,1,2)==3);
        assert(s.days.size()==2&&s.days[0].entries[0].recipe==39&&s.days[1].entries[0].costumes[0]==2);
        assert(s.days[0].entries[0].costumes[0]==int(Costume::Tulip));
        assert(s.days[0].entries.at(1).costumes.at(0)==6);
        s.recipe=37;
        assert(store.save(s));
    }
    // Independent legacy wire fixtures, including the retired outfit.
    for(int format:{2,4}){
        std::string old=format==2?"EMMA02":"EMMA04";
        auto put=[&](uint32_t n){old.append(reinterpret_cast<const char*>(&n),4);};
        put(1);old+='7';put(45);put(66);put(115);put(12345);
        old.resize(115,0);put(43);put(9);old.append(125,'0');
        if(format==4){put(40);put(5);put(1);put(456);put(1);}
        put(1);put(116);put(1);put(1);put(2);put(0);put(1);put(1);put(6);
        uint32_t hash=2166136261u;
        for(unsigned char c:old)hash=(hash^c)*16777619u;
        put(hash);
        h=CreateFileW(file.c_str(),GENERIC_WRITE,0,nullptr,TRUNCATE_EXISTING,0,nullptr);
        DWORD written=0;
        assert(h!=INVALID_HANDLE_VALUE && WriteFile(h,old.data(),DWORD(old.size()),&written,nullptr));
        CloseHandle(h);
        for(int pass=0;pass<2;++pass){
            Store store;State s;
            assert(store.open(root,s)==Load::Loaded && !s.milestone && s.firstDay==115);
            assert(s.recipe==43 && s.drainMs==12345 && s.level==L"7" && s.satiety==66);
            assert(s.totalFocusMs==(format==4?4294967752ULL:0) && s.days.at(0).entries.at(0).costumes.at(0)==6);
            assert(store.save(s));
        }
    }
    {
        Store store;State s;
        assert(store.open(root,s)==Load::Loaded);
        s.milestone=4;s.record(117,Kind::Milestone,1,3);
        for(int d=118;d<160;++d)s.record(d,Kind::Play,1,0);
        s.record(159,Kind::Play,1,0);s.record(159,Kind::Theatre,2,1,0,2);
        assert(store.save(s));
        State saved;
        assert(Store::read(file,saved)==Load::Loaded && saved.milestone==4 && saved.days.size()==30);
        auto& rows=saved.days[0].entries;
        assert(rows[1].count==2 && rows[0].costumes==std::vector<int>({2,2}));
        for(auto kind:{Kind::Play,Kind::Milestone,Kind::Theatre}){
            s.days[0].entries[1].kind=kind;
            s.days[0].entries[1].detail=4;
            assert(store.save(s) && Store::read(file,saved)==Load::Invalid);
        }
    }
    // EMMA03 kept the session count but only the last 30 diary days.
    // Recover two grouped 25-minute sessions and one 45-minute session.
    {
        std::string old="EMMA03";
        auto put=[&](uint32_t n){old.append(reinterpret_cast<const char*>(&n),4);};
        put(1);old+='1';put(0);put(60);put(120);put(225000);
        put(0);put(0);put(4);put(0);put(0);put(0);
        old.resize(115,0);
        put(0);put(0);old.append(125,'0');put(25);put(0);put(1);
        put(1);put(120);put(2);
        for(auto minutes:{25,45}){
            put(uint32_t(Kind::Focus));put(minutes);put(0);put(minutes==25?2:1);put(1);put(0);
        }
        uint32_t hash=2166136261u;
        for(unsigned char c:old)hash=(hash^c)*16777619u;
        put(hash);
        h=CreateFileW(file.c_str(),GENERIC_WRITE,0,nullptr,TRUNCATE_EXISTING,0,nullptr);
        DWORD written=0;
        assert(h!=INVALID_HANDLE_VALUE && WriteFile(h,old.data(),DWORD(old.size()),&written,nullptr));
        CloseHandle(h);
        Store store;State s;
        assert(store.open(root,s)==Load::Loaded && s.totalFocus==4 && s.totalFocusMs==95*60000);
        assert(s.drainMs==225000 && !s.advance(74999));
        s.addFocusTime(1234);
        assert(store.save(s));
    }
    {
        Store store;State s;
        assert(store.open(root,s)==Load::Loaded && s.totalFocusMs==95*60000+1234);
        assert(s.drainMs==449997 && s.advance(1) && s.satiety==59);
    }
    // Fixed snapshots with independently computed, valid checksums. The
    // first layout has no recipe fields. The others are a future version
    // and a legacy layout with satiety outside the permitted range.
    for(int variant=0;variant<3;++variant) {
        unsigned char fixture[123]={'E','M','M','A','0','1',1,0,0,0,'1',23,0,0,0,44,0,0,0,120};
        fixture[51]=fixture[55]=fixture[59]=1;
        if(variant==1)fixture[5]='9';
        if(variant==2)fixture[15]=101;
        constexpr uint32_t checks[]{1466687204u,2638495692u,961588525u};
        std::memcpy(fixture+119,&checks[variant],4);
        h=CreateFileW(file.c_str(),GENERIC_WRITE,0,nullptr,TRUNCATE_EXISTING,0,nullptr);
        DWORD n=0;
        assert(h!=INVALID_HANDLE_VALUE&&WriteFile(h,fixture,sizeof(fixture),&n,nullptr));
        CloseHandle(h);
        Store store;
        State s;
        auto result=store.open(root,s);
        if(variant==0){
            assert(result==Load::Loaded&&s.xp==23&&s.satiety==44&&s.firstDay==120);
            assert(!s.favorites.any()&&s.recipe==0&&s.favoredRecipe==32);
        }else assert(result==(variant==1?Load::Newer:Load::Invalid)&&!store.save(s));
    }
    for(bool truncate:{false,true}){
        h=CreateFileW(file.c_str(),GENERIC_WRITE,0,nullptr,OPEN_EXISTING,0,nullptr);
        DWORD n=0;
        assert(h!=INVALID_HANDLE_VALUE && WriteFile(h,"EMMA99",6,&n,nullptr));
        if(truncate) assert(SetEndOfFile(h));
        CloseHandle(h);
        Store store;
        State s;s.recipe=111;
        assert(store.open(root,s)==Load::Newer&&s.recipe==111&&!store.save(s));
    }
    assert(DeleteFileW(file.c_str())&&DeleteFileW((root+L"\\companion.lock").c_str()));
    assert(DeleteFileW(known.c_str())&&RemoveDirectoryW(root.c_str()));
}

int wmain(int argc,wchar_t** argv){
    _set_abort_behavior(0,_WRITE_ABORT_MSG|_CALL_REPORTFAULT);
    _set_error_mode(_OUT_TO_STDERR);
    if(argc==3&&std::wstring(argv[1])==L"--check-lock"){
        Store store;
        State s;
        return store.open(argv[2],s)==Load::Busy&&!store.save(s)?0:1;
    }
    growing();
    meals();
    mealRewards();
    storage();
    puts("PASS: save/load, exclusive ownership, corrupt-file and failed-write preservation");
    puts("PASS: shared growth, meals, independent portions, reservations and duplicate receipts");
    return 0;
}
