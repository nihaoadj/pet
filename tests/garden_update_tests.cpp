#include "../src/garden/updates.h"
#include <cassert>
#include <cstdio>
#include <filesystem>
using namespace garden::updates;
namespace fs=std::filesystem;

// The integration script compiles this file in a separate tree with an
// ephemeral public key. No production signing key is needed to simulate v2.
int wmain(int argc,wchar_t** argv){
    _set_error_mode(_OUT_TO_STDERR);
    auto base=fs::path(module()).parent_path();
    if(argc==3 && Path(argv[1])==L"--apply-garden"){
        auto args=Path(argv[1])+L" "+argv[2];
        return apply(Files(base.parent_path()),argument(args.c_str(),L"--apply-garden "));
    }
    if(argc==3 && Path(argv[1])==L"--garden-updated"){
        auto args=Path(argv[1])+L" "+argv[2];
        if(fs::exists(base/L"fail.test")){
            writeSmall(base/L"companion.dat","invalid migration");return 1;
        }
        Handle event(argument(args.c_str(),L"--garden-updated "));
        assert(event && SetEvent(event.h));
        return 0;
    }
    if(argc==2 && Path(argv[1])==L"--exercise"){
        Files f(base);
        {
            garden::companion::Store store;
            garden::companion::State s;
            assert(store.open(base,s)==garden::companion::Load::Fresh);
            // An unsolicited meal can legitimately defer the upgrade visitor.
            s.care=false;s.xp=42;assert(store.save(s));
        }
        assert(CopyFileW((base/L"companion.dat").c_str(),(base/L"expected.dat").c_str(),TRUE));
        Release release;
        assert(f.staged(release));
        assert(launchHelper(f));return 0;
    }
    if(argc==4 && Path(argv[1])==L"--verify"){
        std::string bytes=readSmall(argv[2]);Release r;
        assert(parse(bytes,r) && r.code==current && hashFile(argv[3],r.size)==r.sha);
        assert(r.notes[0]==GARDEN_NOTE_1 && r.notes[1]==GARDEN_NOTE_2);
        auto scratch=fs::temp_directory_path()/(L"Garden.Welcome."+std::to_wstring(GetCurrentProcessId()));
        assert(fs::create_directory(scratch));
        Files files(scratch);assert(files.init() && writeSmall(files.manifest,bytes));
        {
            Manager m;assert(!m.open(scratch,true));
            auto tick=[&](){m.tick(false,[](){},[](){return false;});};
            tick();
            assert(m.channel->welcome && m.channel->feature==r.feature);
            auto tag=m.channel->showcase;
            assert((r.feature==Feature::Skin && tag.substr(0,5)=="skin:") ||
                   (r.feature==Feature::Action && tag.substr(0,7)=="action:") ||
                   (r.feature==Feature::General && tag=="general"));
            m.channel->send(Request::Seen);tick();
            assert(!m.channel->welcome && files.get(L"Welcomed")==current);
        }
        {
            Manager m;assert(!m.open(scratch,true));
            m.tick(false,[](){},[](){return false;});
            assert(!m.channel->welcome);
        }
        fs::remove_all(scratch);
        bytes[6]^=1;assert(!parse(bytes,r));bytes[6]^=1;
        bytes.back()^=1;assert(!parse(bytes,r));
        puts("PASS: signature, version, SHA-256, one-time welcome, showcase type and tamper rejection");return 0;
    }
    if(argc==2 && Path(argv[1])==L"--live"){
        Task job;Files f(base);job.perform(f,false,GetCurrentThreadId());
        printf("Live check state %d\n",int(job.result));
        if(job.result!=Phase::Latest || job.next.code!=current)return 2;
        auto scratch=fs::temp_directory_path()/(L"Garden.Live."+std::to_wstring(GetCurrentProcessId()));
        assert(fs::create_directory(scratch));
        Files files(scratch);assert(files.init());
        bool ok=download(files,job.next,job.manifest,job.stop);
        fs::remove_all(scratch);
        if(!ok)return 3;
        puts("PASS: public GitHub release, WinHTTP download, CNG signature and binary verification");return 0;
    }
    if(fs::exists(base/L"fail.test"))return writeSmall(base/L"rollback.ok","old")?0:1;
    assert(versionCode("1.10.0")>versionCode("1.9.99") && versionCode("2.0.0")>versionCode("1.9999.9999"));
    for(auto invalid:{"", "0.0.0","01.2.3","1.2","1.2.3.4","1.2.-1","2.0.10000","1/2/3"})
        assert(!versionCode(invalid));
    assert(!due(86400,1) && due(86401,1) && due(1,5));
    Release r;
    assert(!parse(std::string(120,'0'),r) && !parse("unsigned",r));
    auto root=fs::temp_directory_path()/(L"Garden.Updates."+std::to_wstring(GetCurrentProcessId()));
    assert(fs::create_directory(root));
    MSG msg{};PeekMessageW(&msg,nullptr,0,0,PM_NOREMOVE);
    {
        assert(writeSmall(root/L"last-build","1.0.0.0"));
        Manager m;assert(!m.open(root,false));
        assert(m.files.get(L"Gift")==current);
        m.channel->send(Request::Seen);
        m.tick(false,[](){},[](){return false;});
        assert(!m.files.get(L"Gift") && m.files.get(L"Welcomed")==current);
    }
    {
        Manager m;assert(!m.open(root,false));
        assert(!m.files.get(L"Gift"));
        auto tick=[&](bool busy){return m.tick(busy,[](){},[](){return false;});};
        m.channel->send(Request::Manual);m.channel->send(Request::Toggle);tick(false);
        assert(m.status.mode==Mode::Manual && !m.status.remind);
        m.status.phase=Phase::Ready;m.status.next.code=current+1;
        m.channel->send(Request::Install);assert(!tick(true) && m.status.phase==Phase::Busy);
        m.channel->send(Request::Install);assert(tick(false));
        m.channel->send(Request::Seen);tick(false);
        assert(m.files.get(L"Seen")==current+1);
    }
    {
        Manager m;assert(!m.open(root,false));
        assert(m.status.mode==Mode::Manual && !m.status.remind);
    }
    fs::remove_all(root);
    puts("PASS: release format, check interval, reminder settings and busy guard");
}
