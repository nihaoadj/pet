#include "../src/garden/dispatch.h"
#include <cassert>
#include <filesystem>
#include <fstream>
#include <cstdio>

namespace fs=std::filesystem;
using namespace garden::companion;
static std::string bytes(const fs::path& file){
    std::ifstream in(file,std::ios::binary);
    assert(in);
    return {std::istreambuf_iterator<char>(in),{}};
}
static std::vector<fs::path> files(const fs::path& folder,const std::wstring& prefix){
    std::vector<fs::path> paths;
    for(auto& f:fs::directory_iterator(folder))
        if(f.path().filename().wstring().find(prefix)==0)paths.push_back(f.path());
    return paths;
}
int main(){
    _set_error_mode(_OUT_TO_STDERR);
    auto root=fs::temp_directory_path()/(L"Garden.Archive."+std::to_wstring(GetCurrentProcessId())+
        L"-"+std::to_wstring(GetTickCount64()));
    assert(fs::create_directory(root));
    auto data=root/L"companion.dat",folder=root/L"backups",marker=root/L"last-build";
    auto temp=root/L"companion.tmp",copy=root/L"导出.dat";
    State s;
    // Use a new directory directly under LocalAppData. On packaged Windows
    // this exercises the drive-redirection case that Temp does not cover.
    wchar_t local[32768]{};
    auto n=GetEnvironmentVariableW(L"LOCALAPPDATA",local,DWORD(std::size(local)));
    if(n && n<std::size(local)){
        auto profile=fs::path(local)/root.filename();
        assert(fs::create_directory(profile));
        const auto rescue=profile/L"emergency.dat",mainFile=profile/L"companion.dat";
        {
            State saved;
            Archive a;
            assert(a.open(profile,saved)==Load::Fresh);
            saved.xp=14;assert(a.save(saved,120,true) && !a.backupFailed);
            auto original=bytes(mainFile);
            saved.xp=18;assert(a.save(saved,120,true) && bytes(mainFile)!=original);
            auto copyPath=profile/L"test-export.dat";
            assert(a.exportTo(copyPath,saved)==Transfer::Exported);
            saved.xp=22;
            assert(a.exportTo(copyPath,saved)==Transfer::Exists);
            assert(bytes(copyPath)==bytes(mainFile));
            auto held=CreateFileW(mainFile.c_str(),GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,0,nullptr);
            assert(held!=INVALID_HANDLE_VALUE && !a.save(saved,120,true));
            assert(CloseHandle(held));
            assert(bytes(mainFile)==bytes(copyPath) && !fs::exists(profile/L"companion.tmp"));
            Sleep(20);
            assert(a.rescue(saved) && fs::exists(rescue));
        }
        {
            State restored;
            Archive a;
            assert(a.open(profile,restored)==Load::Loaded && a.recovered && restored.xp==22);
            assert(!fs::exists(rescue));
        }
        fs::remove_all(profile);
        puts("PASS: LocalAppData atomic save/replace, locked destination, export collision and rescue");
    }
    {
        // A corrupt profile without a fallback must never turn into a fresh game.
        std::ofstream(data)<<"broken";
        Archive a;
        assert(a.open(root,s)==Load::Invalid && !a.save(s,120) && bytes(data)=="broken");
    }
    assert(fs::remove(data));
    {
        // A real EMMA01 record, without the recipe, study or elapsed-time fields.
        unsigned char legacy[123]={'E','M','M','A','0','1',1,0,0,0,'1',23,0,0,0,44,0,0,0,120};
        legacy[51]=legacy[55]=legacy[59]=1;
        uint32_t check=1466687204u;
        std::memcpy(legacy+119,&check,4);
        std::ofstream(data,std::ios::binary).write(reinterpret_cast<const char*>(legacy),sizeof legacy);
        auto raw=bytes(data);
        Archive a;
        assert(a.open(root,s)==Load::Loaded && s.xp==23 && a.save(s,120));
        assert(bytes(files(folder,L"upgrade-").at(0))==raw && bytes(data).substr(0,6)=="EMMA05");
        s.record(120,Kind::Play,0,3,0,3);
        assert(a.save(s,120) && bytes(data).substr(0,6)=="EMMA06");
    }
    {
        Archive a;
        State latest;
        assert(a.open(root,latest)==Load::Loaded && latest.xp==23);
        const auto& match=latest.days.at(0).entries.at(0);
        assert(match.kind==Kind::Play && match.detail==3 && match.costumes==std::vector<int>({0,3}));
    }
    fs::remove_all(folder);
    assert(fs::remove(data) && fs::remove(marker));
    {
        Store legacy;
        assert(legacy.open(root,s)==Load::Fresh);
        s.milestone=3;s.xp=35;s.firstDay=120;s.totalFocusMs=9876543210ULL;
        s.record(120,Kind::Touch,42,0);
        assert(legacy.save(s));
    }
    auto original=bytes(data);
    // The build distributed before doubles uses EMMA05 and the same
    // public release label. Its save still needs an upgrade backup.
    assert(original.substr(0,6)=="EMMA05");
    std::ofstream(marker)<<"1.2.2.0";
    {
        Archive a;
        assert(a.open(root,s)==Load::Loaded && !a.recovered);
        assert(bytes(marker)==GARDEN_RELEASE);
        auto upgrades=files(folder,L"upgrade-");
        assert(upgrades.size()==1 && bytes(upgrades[0])==original);
        assert(s.days[0].entries[0].costumes[0]==42);
        assert(a.exportTo(copy,s)==Transfer::Exported && bytes(copy)==original);
        assert(a.exportTo(data,s)==Transfer::Exists && bytes(data)==original);
        assert(a.exportTo(folder/L"daily-20300101.dat",s)==Transfer::Destination);
        assert(a.exportTo(temp,s)==Transfer::Destination);
        for(int i=1;i<=9;++i)
            fs::copy_file(copy,folder/(L"daily-2000010"+std::to_wstring(i)+L".dat"));
        std::ofstream(folder/L"daily-notes.dat")<<"personal";
        Sleep(20);
        s.xp=40;
        assert(a.save(s,120) && !a.backupFailed);
        assert(files(folder,L"daily-").size()==8 && bytes(folder/L"daily-notes.dat")=="personal");
        s.xp=41;assert(a.save(s,120));
        assert(bytes(files(folder,L"daily-2").back())!=bytes(data));
        std::ofstream(root/L"bad.dat")<<"invalid";
        assert(a.importFrom(root/L"bad.dat",s,120)==Transfer::Invalid && s.xp==41);
        std::ofstream(root/L"future.dat")<<"EMMA07";
        assert(a.importFrom(root/L"future.dat",s,120)==Transfer::Newer && s.xp==41);
        auto unchanged=bytes(data);
        assert(fs::create_directory(temp));
        assert(a.importFrom(copy,s,120)==Transfer::WriteFailed && s.xp==41 && bytes(data)==unchanged);
        assert(fs::remove(temp));
        for(int i=0;i<4;++i){
            Sleep(20);
            s.xp=50+i;
            assert(a.importFrom(copy,s,120)==Transfer::Imported && s.xp==35);
        }
        auto previous=files(folder,L"before-");
        assert(previous.size()==3);
        State saved;
        assert(Store::read(*std::max_element(previous.begin(),previous.end()),saved)==Load::Loaded &&
               saved.xp==53);
        s.xp=54;Sleep(20);assert(a.save(s,120,true));
    }
    {
        Archive a;
        assert(a.open(root,s)==Load::Loaded && s.xp==54 && files(folder,L"upgrade-").size()==1);
    }
    Sleep(20);
    std::ofstream(folder/L"daily-20900101.dat")<<"broken backup";
    std::ofstream(data)<<"broken main";
    {
        Archive a;
        assert(a.open(root,s)==Load::Loaded && a.recovered && s.xp==54);
        assert(bytes(files(root,L"damaged-").at(0))=="broken main");
    }
    assert(fs::remove(data));
    {
        Archive a;
        assert(a.open(root,s)==Load::Loaded && a.recovered && s.milestone==3 && s.totalFocusMs==9876543210ULL);
    }
    std::ofstream(data)<<"EMMA07";
    {
        Archive a;
        assert(a.open(root,s)==Load::Newer && !a.save(s,120) && bytes(data)=="EMMA07");
    }
    fs::copy_file(copy,data,fs::copy_options::overwrite_existing);
    for(int i=0;i<4;++i){
        Sleep(20);
        std::ofstream(marker)<<"1.0.0";
        Archive a;
        assert(a.open(root,s)==Load::Loaded && !a.recovered);
    }
    assert(files(folder,L"upgrade-").size()==3);
    {
        Dispatch d;
        assert(d.open(root)==Load::Loaded);
        MSG msg{};PeekMessageW(&msg,nullptr,0,0,PM_NOREMOVE);
        d.ports[0].reset(GetCurrentThreadId());d.join(0,nullptr);
        assert(d.ports[0].send({Action::Touch,0,0}));
        d.leave(0);
        assert(fs::create_directory(temp));
        Sleep(20);assert(d.close() && fs::exists(root/L"emergency.dat"));
        assert(fs::remove(temp));
    }
    {
        Archive a;
        assert(a.open(root,s)==Load::Loaded && a.recovered && s.xp==41);
        assert(!fs::exists(root/L"emergency.dat"));
    }
    fs::remove_all(root);
    puts("PASS: upgrade, rotation, import rollback, corrupt/missing/newer saves and emergency exit recovery");
}
