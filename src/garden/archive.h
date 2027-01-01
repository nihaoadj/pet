#pragma once
#include "companion_store.h"
#include "version.h"

namespace garden::companion {
enum class Transfer { Exported, Imported, Busy, Invalid, Newer, WriteFailed, Exists, Destination };

// The desktop coordinator owns the only Store lock. History is enumerated
// only when rotating a backup or recovering a broken file, never per frame.
class Archive {
    Store store;
    std::wstring root,folder,emergency;
    int savedDay=-1;
    bool ready=false;
    struct Copy { std::wstring path; FILETIME time; };

    static std::wstring stamp(bool day){
        SYSTEMTIME t{};GetLocalTime(&t);
        wchar_t name[32]{};
        swprintf_s(name,L"%04u%02u%02u-%02u%02u%02u-%03u",t.wYear,t.wMonth,t.wDay,
                   t.wHour,t.wMinute,t.wSecond,t.wMilliseconds);
        return std::wstring(name,day?8:19);
    }
    static bool matches(const std::wstring& name,const std::wstring& prefix){
        const size_t n=prefix.size(),len=prefix==L"daily-"?8:19;
        if(name.size()!=n+len+4 || name.compare(0,n,prefix) || name.compare(n+len,4,L".dat"))return false;
        for(size_t i=0;i<len;++i){
            auto ch=name[n+i];
            if((i==8 || i==15)?ch!=L'-':(ch<L'0'||ch>L'9'))return false;
        }
        return true;
    }
    bool history(std::vector<Copy>& list,const std::wstring& type=L"")const{
        auto attributes=GetFileAttributesW((root+L"\\backups").c_str());
        if(attributes!=INVALID_FILE_ATTRIBUTES &&
           (!(attributes&FILE_ATTRIBUTE_DIRECTORY) || attributes&FILE_ATTRIBUTE_REPARSE_POINT))return false;
        WIN32_FIND_DATAW item{};
        HANDLE search=FindFirstFileW((folder+L"*.dat").c_str(),&item);
        if(search==INVALID_HANDLE_VALUE){
            auto error=GetLastError();
            return error==ERROR_FILE_NOT_FOUND || error==ERROR_PATH_NOT_FOUND;
        }
        do{
            if(item.dwFileAttributes&(FILE_ATTRIBUTE_DIRECTORY|FILE_ATTRIBUTE_REPARSE_POINT))continue;
            for(auto prefix:{L"daily-",L"upgrade-",L"before-"})
                if((type.empty() || type==prefix) && matches(item.cFileName,prefix))
                    list.push_back({folder+item.cFileName,item.ftLastWriteTime});
        }while(FindNextFileW(search,&item));
        bool ok=GetLastError()==ERROR_NO_MORE_FILES;
        FindClose(search);
        std::sort(list.begin(),list.end(),[](const Copy& a,const Copy& b){
            auto order=CompareFileTime(&a.time,&b.time);
            return order?order>0:a.path>b.path;
        });
        return ok;
    }
    bool backup(const std::wstring& type,const std::string& bytes){
        auto dir=root+L"\\backups";
        if(!CreateDirectoryW(dir.c_str(),nullptr) && GetLastError()!=ERROR_ALREADY_EXISTS)return false;
        if(GetFileAttributesW(dir.c_str())&FILE_ATTRIBUTE_REPARSE_POINT)return false;
        const bool daily=type==L"daily-";
        auto path=folder+type+stamp(daily)+L".dat";
        DeleteFileW((folder+L"backup.tmp").c_str());
        if(!Store::write(path,folder+L"backup.tmp",bytes,daily))return false;
        std::vector<Copy> list;
        if(history(list,type)){
            size_t keep=daily?7:3;
            for(size_t i=keep;i<list.size();++i)
                if(list[i].path!=path)DeleteFileW(list[i].path.c_str());
        }
        return true;
    }
    bool sameBuild(const std::wstring& marker)const{
        HANDLE h=CreateFileW(marker.c_str(),GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,0,nullptr);
        if(h==INVALID_HANDLE_VALUE)return false;
        char version[sizeof(GARDEN_RELEASE)]{};
        DWORD n=0;
        bool same=ReadFile(h,version,sizeof version,&n,nullptr) &&
            n==sizeof(version)-1 && !memcmp(version,GARDEN_RELEASE,n);
        CloseHandle(h);
        return same;
    }
    static bool moreRecent(const std::wstring& a,const std::wstring& b){
        WIN32_FILE_ATTRIBUTE_DATA x{},y{};
        return GetFileAttributesExW(a.c_str(),GetFileExInfoStandard,&x) &&
            !(x.dwFileAttributes&(FILE_ATTRIBUTE_DIRECTORY|FILE_ATTRIBUTE_REPARSE_POINT)) &&
            (!GetFileAttributesExW(b.c_str(),GetFileExInfoStandard,&y) ||
             CompareFileTime(&x.ftLastWriteTime,&y.ftLastWriteTime)>0);
    }
    Load recover(Load status,State& s,std::string& bytes){
        // A committed exit rescue or a fully flushed but unrenamed save
        // takes precedence over older checkpoints. Never roll back a newer format.
        std::vector<Copy> candidates;
        if(status!=Load::Loaded && !history(candidates))return Load::Error;
        for(auto& path:{store.temp,emergency})
            if(moreRecent(path,store.file))candidates.insert(candidates.begin(),{path,{}});
        for(auto& copy:candidates){
            State candidate;
            std::string raw;
            auto result=Store::read(copy.path,candidate,&raw);
            if(result==Load::Newer || result==Load::Error)return result;
            if(result!=Load::Loaded)continue;
            if(status==Load::Invalid &&
               !CopyFileW(store.file.c_str(),(root+L"\\damaged-"+stamp(false)+L".bad").c_str(),TRUE))
                return Load::Error;
            bytes=std::move(raw);
            if(!Store::write(store.file,root+L"\\restore.tmp",bytes))return Load::Error;
            store.writable=true;
            recovered=true;s=std::move(candidate);
            return Load::Loaded;
        }
        if(status==Load::Fresh && !candidates.empty())return Load::Invalid;
        return status;
    }
public:
    bool recovered=false,backupFailed=false;
    Load open(const std::wstring& dir,State& s){
        root=dir;folder=root+L"\\backups\\";emergency=root+L"\\emergency.dat";
        std::string bytes;
        auto status=store.open(root,s,&bytes);
        if(status!=Load::Loaded && status!=Load::Fresh && status!=Load::Invalid)return status;
        // These staging names belong to this locked profile. An interrupted
        // main save is checked separately before its temporary file is cleared.
        for(auto name:{L"\\restore.tmp",L"\\version.tmp",L"\\rescue.tmp"})
            DeleteFileW((root+name).c_str());
        status=recover(status,s,bytes);
        if(status!=Load::Loaded && status!=Load::Fresh)return status;
        DeleteFileW(store.temp.c_str());
        DeleteFileW(emergency.c_str());
        auto marker=root+L"\\last-build";
        if(!sameBuild(marker) || (status==Load::Loaded && bytes.compare(0,6,"EMMA05")<0)){
            // Keep the original bytes (including EMMA01..04) before migration.
            if(status==Load::Loaded && !backup(L"upgrade-",bytes))return Load::Error;
            if(!Store::write(marker,root+L"\\version.tmp",GARDEN_RELEASE))return Load::Error;
        }
        ready=true;
        return status;
    }
    bool save(const State& s,int day,bool final=false){
        if(!ready)return false;
        auto bytes=Store::encode(s);
        if(!Store::write(store.file,store.temp,bytes))return false;
        if(savedDay!=day || final){
            backupFailed=!backup(L"daily-",bytes);
            if(!backupFailed)savedDay=day;
        }
        return true;
    }
    bool rescue(const State& s)const{
        return ready && Store::write(emergency,root+L"\\rescue.tmp",Store::encode(s));
    }
    Transfer exportTo(const std::wstring& path,const State& s)const{
        // Never replace another file, including a live profile or backup.
        if(!ready || path.size()<5 || _wcsicmp(path.c_str()+path.size()-4,L".dat") ||
           !_wcsicmp(path.c_str(),emergency.c_str()) || !_wcsnicmp(path.c_str(),folder.c_str(),folder.size()))
            return Transfer::Destination;
        if(GetFileAttributesW(path.c_str())!=INVALID_FILE_ATTRIBUTES)return Transfer::Exists;
        if(!Store::write(path,path+L".part",Store::encode(s),false))return Transfer::WriteFailed;
        return Transfer::Exported;
    }
    Transfer importFrom(const std::wstring& path,State& s,int day){
        if(!ready)return Transfer::WriteFailed;
        State candidate;
        auto result=Store::read(path,candidate);
        if(result==Load::Newer)return Transfer::Newer;
        if(result!=Load::Loaded)return Transfer::Invalid;
        if(!backup(L"before-",Store::encode(s)) || !save(candidate,day,true))
            return Transfer::WriteFailed;
        s=std::move(candidate);
        return Transfer::Imported;
    }
};
}
