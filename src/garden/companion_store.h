#pragma once
#include "companion.h"
#include <windows.h>
#include <cstring>

namespace garden::companion {
enum class Load { Loaded, Fresh, Busy, Invalid, Newer, Error };

class Store {
    friend class Archive;
    HANDLE lock=INVALID_HANDLE_VALUE;
    bool writable=false;
    std::wstring file,temp;

    // Length-prefixed lists, fixed-width little-endian integers on Windows.
    // No struct padding, raw STL objects, window IDs or outstanding reservations.
    static constexpr size_t limit=8*1024*1024;
    struct Output {
        std::string bytes;
        void put(uint32_t value){bytes.append(reinterpret_cast<const char*>(&value),4);}
        void wide(uint64_t value){put(uint32_t(value));put(uint32_t(value>>32));}
    };
    struct Input {
        const std::string& bytes;
        size_t pos=0;
        bool valid=true;
        uint32_t get(uint32_t maximum=UINT32_MAX) {
            if(bytes.size()-pos<4){valid=false;return 0;}
            uint32_t value;
            std::memcpy(&value,bytes.data()+pos,4);
            pos+=4;
            if(value>maximum){valid=false;return 0;}
            return value;
        }
        uint64_t wide(){
            uint64_t lo=get();
            return lo|(uint64_t(get())<<32);
        }
        int64_t utc(){
            auto n=wide();
            if(n>253402300799ULL)valid=false; // seconds up to year 9999
            return int64_t(n);
        }
    };
    static uint32_t checksum(const std::string& bytes){
        uint32_t value=2166136261u;
        for(unsigned char b:bytes)value=(value^b)*16777619u;
        return value;
    }
    static std::string encode(const State& s) {
        Output out{"EMMA05"};
        out.put(uint32_t(s.level.size()));
        for(wchar_t digit:s.level)out.bytes.push_back(char(digit));
        out.put(s.xp);out.put(s.satiety);out.put(s.firstDay);out.put(uint32_t(s.drainMs));
        out.wide(s.totalMeals);out.wide(s.totalFocus);out.wide(s.totalTouches);
        out.put(uint32_t(s.favored));out.put(s.care);out.put(s.social);
        out.put(s.lastGiftDay);out.put(s.careDay);out.put(s.careCount);
        out.put(s.touchDay);out.put(s.touchCount);
        out.wide(s.lastGiftUtc);out.wide(s.lastSeenUtc);out.wide(s.lastCareUtc);out.wide(s.lastSocialUtc);
        out.put(s.recipe);out.put(s.favoredRecipe);out.bytes+=s.favorites.to_string();
        out.put(s.lastMinutes);out.put(s.focusCarry);out.put(s.allowSlacking);
        out.wide(s.totalFocusMs);out.put(s.milestone);
        out.put(uint32_t(s.days.size()));
        for(const auto& day:s.days){
            out.put(day.day);out.put(uint32_t(day.entries.size()));
            for(const auto& e:day.entries){
                // Older readers only know solo games. Let them report a
                // newer save, not a damaged one, only when a match exists.
                if(e.kind==Kind::Play && e.detail==3)out.bytes.replace(0,6,"EMMA06");
                out.put(uint32_t(e.kind));out.put(e.detail);out.put(e.recipe);out.put(e.count);
                out.put(uint32_t(e.costumes.size()));
                for(int c:e.costumes)out.put(c);
            }
        }
        out.put(checksum(out.bytes));
        return std::move(out.bytes);
    }
    static bool decode(std::string bytes,State& dest){
        if(bytes.size()<10)return false;
        Input in{bytes,bytes.size()-4};
        auto stamp=in.get();
        bytes.resize(bytes.size()-4);
        if(stamp!=checksum(bytes))return false;
        const bool doubles=bytes.compare(0,6,"EMMA06")==0;
        const bool current=doubles || bytes.compare(0,6,"EMMA05")==0;
        const bool timed=current || bytes.compare(0,6,"EMMA04")==0;
        const bool study=timed || bytes.compare(0,6,"EMMA03")==0;
        bool recipes=study || bytes.compare(0,6,"EMMA02")==0;
        if(!recipes && bytes.compare(0,6,"EMMA01")!=0)return false;
        in.pos=6;
        State s;
        unsigned digits=in.get();
        if(!digits||digits>bytes.size()-in.pos||bytes[in.pos]=='0')return false;
        s.level.clear();
        while(digits--){
            char digit=bytes[in.pos++];
            if(digit<'0'||digit>'9')return false;
            s.level+=wchar_t(digit);
        }
        s.xp=in.get(99);s.satiety=in.get(100);s.firstDay=in.get(INT_MAX);s.drainMs=in.get(449999);
        s.totalMeals=in.wide();s.totalFocus=in.wide();s.totalTouches=in.wide();
        s.favored=Food(in.get(7));s.care=in.get(1)!=0;s.social=in.get(1)!=0;
        s.lastGiftDay=in.get(INT_MAX);s.careDay=in.get(INT_MAX);s.careCount=in.get(2);
        s.touchDay=in.get(INT_MAX);s.touchCount=in.get(3);
        s.lastGiftUtc=in.utc();s.lastSeenUtc=in.utc();s.lastCareUtc=in.utc();s.lastSocialUtc=in.utc();
        if(recipes){
            s.recipe=in.get(124);s.favoredRecipe=in.get(124);
            if(s.favorites.size()>bytes.size()-in.pos)return false;
            for(size_t j=s.favorites.size();j>0;--j){
                char b=bytes[in.pos++];
                if(b!='1'&&b!='0')return false;
                s.favorites[j-1]=b=='1';
            }
        }
        if(study){
            s.lastMinutes=in.get(180);s.focusCarry=in.get(24);s.allowSlacking=in.get(1)!=0;
            if(!s.lastMinutes)return false;
        }
        if(timed)s.totalFocusMs=in.wide();
        if(current)s.milestone=in.get(4);
        const auto days=in.get(30);
        for(unsigned d=0;d<days;++d){
            Day day{int(in.get(INT_MAX)),{}};
            if(!s.days.empty()&&s.days.back().day<=day.day)return false;
            auto rows=in.get();
            if(!rows||rows>(bytes.size()-in.pos)/24)return false;
            for(unsigned j=0;j<rows;++j){
                auto k=Kind(in.get(uint32_t(current?Kind::Theatre:Kind::ReunionGift)));
                bool food=k==Kind::Meal||k==Kind::Gift||k==Kind::ReunionGift;
                Entry e{k,int(in.get(food?7:k==Kind::Touch?2:k==Kind::Focus && study?180:9)),int(in.get(124)),{},in.get()};
                auto participants=in.get(8);
                if(!e.count||!participants)return false;
                const bool match=doubles && k==Kind::Play && e.detail==3;
                const bool pair=k==Kind::Theatre || match;
                if(k>=Kind::Play && (e.detail>((k==Kind::Milestone || match)?3:2) || e.recipe ||
                    participants!=(pair?2u:1u)))return false;
                while(participants--){
                    // Diary IDs are historical facts, not active menu indices.
                    e.costumes.push_back(int(in.get(INT_MAX)));
                }
                if(!in.valid)return false;
                // Older saves only kept durations in the rolling diary.
                // A missing duration denotes the original 25-minute session.
                if(!timed && e.kind==Kind::Focus)
                    s.addFocusTime(60000ULL*(e.detail?e.detail:25)*e.count);
                day.entries.push_back(std::move(e));
            }
            s.days.push_back(std::move(day));
        }
        if(!in.valid||in.pos!=bytes.size())return false;
        dest=std::move(s);
        return true;
    }
public:
    Store()=default;
    Store(const Store&)=delete;
    Store& operator=(const Store&)=delete;
    ~Store(){if(lock!=INVALID_HANDLE_VALUE)CloseHandle(lock);}

    Load open(const std::wstring& dir,State& s,std::string* original=nullptr) {
        if(dir.empty()||lock!=INVALID_HANDLE_VALUE)return Load::Error;
        if(!CreateDirectoryW(dir.c_str(),nullptr)&&GetLastError()!=ERROR_ALREADY_EXISTS)return Load::Error;
        lock=CreateFileW((dir+L"\\companion.lock").c_str(),GENERIC_WRITE,0,nullptr,OPEN_ALWAYS,0,nullptr);
        if(lock==INVALID_HANDLE_VALUE)return GetLastError()==ERROR_SHARING_VIOLATION?Load::Busy:Load::Error;
        file=dir+L"\\companion.dat";temp=dir+L"\\companion.tmp";
        auto result=read(file,s,original);
        if(result==Load::Fresh)s=State{};
        writable=result==Load::Loaded || result==Load::Fresh;
        return result;
    }
    static Load read(const std::wstring& path,State& s,std::string* original=nullptr){
        HANDLE h=CreateFileW(path.c_str(),GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,0,nullptr);
        if(h==INVALID_HANDLE_VALUE) {
            if(GetLastError()!=ERROR_FILE_NOT_FOUND)return Load::Error;
            return Load::Fresh;
        }
        LARGE_INTEGER size{};
        if(!GetFileSizeEx(h,&size)){CloseHandle(h);return Load::Error;}
        if(size.QuadPart>int64_t(limit)){CloseHandle(h);return Load::Error;}
        if(size.QuadPart<=0){CloseHandle(h);return Load::Invalid;}
        std::string bytes(size_t(size.QuadPart),'\0');
        DWORD n=0;
        bool ok=ReadFile(h,bytes.data(),DWORD(bytes.size()),&n,nullptr)&&n==bytes.size();
        CloseHandle(h);
        if(!ok)return Load::Error;
        if(bytes.size()>=6 && bytes.compare(0,4,"EMMA")==0 &&
           bytes[4]>='0' && bytes[4]<='9' && bytes[5]>='0' && bytes[5]<='9' &&
           bytes.compare(0,6,"EMMA06")>0)return Load::Newer;
        if(original)*original=std::move(bytes);
        if(!(original?decode(*original,s):decode(std::move(bytes),s)))return Load::Invalid;
        return Load::Loaded;
    }
    bool save(const State& s) const {
        return writable && write(file,temp,encode(s));
    }
private:
    // A packaged launcher may redirect LocalAppData to a different drive.
    // Keep the normal rename atomic. For ERROR_NOT_SAME_DEVICE only, retry
    // beside the flushed staging file in its actual directory. Never copy
    // over a live save, or fall back after a sharing/permission error.
    static bool commit(const std::wstring& staging,const std::wstring& path,DWORD flags){
        if(MoveFileExW(staging.c_str(),path.c_str(),flags))return true;
        if(GetLastError()!=ERROR_NOT_SAME_DEVICE)return false;
        const auto slash=path.find_last_of(L"\\/");
        if(slash==std::wstring::npos || slash!=staging.find_last_of(L"\\/") ||
           staging.compare(0,slash+1,path,0,slash+1)!=0)return false;
        HANDLE h=CreateFileW(staging.c_str(),FILE_READ_ATTRIBUTES,FILE_SHARE_READ,nullptr,
                             OPEN_EXISTING,FILE_FLAG_OPEN_REPARSE_POINT,nullptr);
        if(h==INVALID_HANDLE_VALUE)return false;
        std::wstring resolved(512,L'\0');
        auto count=GetFinalPathNameByHandleW(h,resolved.data(),DWORD(resolved.size()),0);
        if(count>=resolved.size() && count<32768){
            resolved.resize(count+1);
            count=GetFinalPathNameByHandleW(h,resolved.data(),DWORD(resolved.size()),0);
        }
        CloseHandle(h);
        if(!count || count>=resolved.size())return false;
        resolved.resize(count);
        const auto pos=resolved.find_last_of(L"\\");
        if(pos==std::wstring::npos || resolved.compare(pos+1,std::wstring::npos,staging,slash+1)!=0)return false;
        const auto destination=resolved.substr(0,pos+1)+path.substr(slash+1);
        return MoveFileExW(resolved.c_str(),destination.c_str(),flags)!=FALSE;
    }
    static bool write(const std::wstring& path,const std::wstring& staging,const std::string& bytes,bool replace=true){
        if(bytes.size()>limit)return false;
        HANDLE h=CreateFileW(staging.c_str(),GENERIC_WRITE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);
        if(h==INVALID_HANDLE_VALUE)return false;
        DWORD n=0;
        bool ok=WriteFile(h,bytes.data(),DWORD(bytes.size()),&n,nullptr)&&n==bytes.size()&&FlushFileBuffers(h);
        CloseHandle(h);
        if(ok && commit(staging,path,(replace?MOVEFILE_REPLACE_EXISTING:0)|MOVEFILE_WRITE_THROUGH))return true;
        DeleteFileW(staging.c_str());
        return false;
    }
};
}
