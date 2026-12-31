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
    assert(!s.advance(449999)&&s.satiety==60);
    assert(s.advance(1)&&s.satiety==59);
    assert(s.advance(3150000)&&s.satiety==52);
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
    assert(m.begin(s,Food::Candy,0,1,{{10,1}}).reason==Reason::Busy);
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
    assert(a.id&&m.begin(s,Food::Candy,0,1,{{12,2}}).reason==Reason::Wait);
    m.cancel(a.id);
    s.satiety=89;
    auto cap=m.begin(s,Food::Pizza,0,2,{{1,0}});
    assert(cap.id&&m.reserved()==11);
    m.bite(s,cap.id,1,1,13);
    assert(m.begin(s,Food::Candy,0,1,{{2,1}}).reason==Reason::Taste);
    m.bite(s,cap.id,1,2,13);
    assert(m.begin(s,Food::Candy,0,1,{{2,1}}).reason==Reason::Full&&s.satiety==100);
    for(int value:{90,99}){
        s.satiety=value;
        assert(m.begin(s,Food::Cake,0,3,{{1,2}}).reason==Reason::Taste);
    }

    State simultaneous;
    auto bucket=m.begin(simultaneous,Food::Chicken,0,2,{{1,0}});
    auto glass=m.begin(simultaneous,Food::Milk,0,1,{{2,2}});
    assert(bucket.id&&glass.id&&m.reserved()==28);
    assert(m.bite(simultaneous,bucket.id,1,1,2).accepted);
    assert(m.bite(simultaneous,glass.id,2,1,2).completed);
    m.leave(1,cap.id); // loser of a late delivery cannot drop a newer meal
    assert(m.bite(simultaneous,bucket.id,1,2,2).completed);
    assert(simultaneous.xp==16&&simultaneous.totalMeals==2&&simultaneous.satiety==88);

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
        for(int i=0;i<n;++i)group.push_back({uint64_t(i),i%5});
        auto start=m.begin(test,Food(f),32,3,group);
        assert(start.id);
        constexpr int gain[]{2,5,8,10,15,18,30,35};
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
    }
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
        s.recipe=39;s.care=false;s.lastGiftDay=150;s.lastSeenUtc=1888888888;
        s.touch(149,2,3);
        s.record(150,Kind::Gift,2,int(Food::Cake),39);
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
        assert(!s.care&&s.social&&s.favored==Food::Pizza&&s.firstDay==120);
        assert(s.satiety==75&&s.totalMeals==0&&s.totalTouches==1&&s.drainMs==2100);
        assert(s.level==std::wstring(100,L'7')&&s.xp==6&&s.lastGiftDay==150&&s.lastSeenUtc==1888888888);
        assert(s.touch(149,1,2)==3);
        assert(s.days.size()==2&&s.days[0].entries[0].recipe==39&&s.days[1].entries[0].costumes[0]==2);
        s.recipe=37;
        assert(store.save(s));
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
        }else assert(result==Load::Invalid&&!store.save(s));
    }
    for(bool truncate:{false,true}){
        h=CreateFileW(file.c_str(),GENERIC_WRITE,0,nullptr,OPEN_EXISTING,0,nullptr);
        DWORD n=0;
        assert(h!=INVALID_HANDLE_VALUE && WriteFile(h,"EMMA99",6,&n,nullptr));
        if(truncate) assert(SetEndOfFile(h));
        CloseHandle(h);
        Store store;
        State s;s.recipe=111;
        assert(store.open(root,s)==Load::Invalid&&s.recipe==111&&!store.save(s));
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
    storage();
    puts("PASS: save/load, exclusive ownership, corrupt-file and failed-write preservation");
    puts("PASS: shared growth, meals, independent portions, reservations and duplicate receipts");
    return 0;
}
