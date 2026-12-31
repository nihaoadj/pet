#pragma once
#include "version.h"
#include "update_key.h"
#include <windows.h>
#include <bcrypt.h>
#include <winhttp.h>
#include <array>
#include <atomic>
#include <string>
#include <vector>
#include <algorithm>
#pragma comment(lib,"bcrypt.lib")
#pragma comment(lib,"winhttp.lib")

namespace garden::updates {
using Path=std::wstring;
inline constexpr wchar_t channel[]=L"/nihaoadj/pet/releases/";
inline constexpr DWORD maxPackage=64*1024*1024;
struct Handle {
    HANDLE h=nullptr;
    explicit Handle(HANDLE value):h(value){}
    Handle(const Handle&)=delete;
    explicit operator bool()const{return h && h!=INVALID_HANDLE_VALUE;}
    ~Handle(){if(*this)CloseHandle(h);}
};
struct Hash {
    BCRYPT_HASH_HANDLE h=nullptr;
    Hash(){BCryptCreateHash(BCRYPT_SHA256_ALG_HANDLE,&h,nullptr,0,nullptr,0,0);}
    Hash(const Hash&)=delete;
    ~Hash(){if(h)BCryptDestroyHash(h);}
    bool add(const void* data,DWORD n){
        return h && BCryptHashData(h,(PUCHAR)data,n,0)>=0;
    }
    bool finish(BYTE (&value)[32]){return h && BCryptFinishHash(h,value,32,0)>=0;}
};
inline bool authentic(const std::string& data){
    if(data.size()<=64 || data.size()>1024)return false;
    BYTE digest[32];Hash hash;
    if(!hash.add(data.data(),DWORD(data.size()-64)) || !hash.finish(digest))return false;
    BCRYPT_KEY_HANDLE key=nullptr;
    if(BCryptImportKeyPair(BCRYPT_ECDSA_P256_ALG_HANDLE,nullptr,BCRYPT_ECCPUBLIC_BLOB,&key,
        (PUCHAR)publicKey,sizeof publicKey,0)<0)return false;
    auto result=BCryptVerifySignature(key,nullptr,digest,sizeof digest,(PUCHAR)data.data()+data.size()-64,64,0);
    BCryptDestroyKey(key);
    return result>=0;
}
inline unsigned number(const std::string& value,unsigned max){
    if(value.empty() || (value.size()>1 && value[0]=='0'))return UINT_MAX;
    unsigned n=0;
    for(auto c:value){
        if(c<'0' || c>'9' || n>(max-unsigned(c-'0'))/10)return UINT_MAX;
        n=n*10+c-'0';
    }
    return n;
}
inline unsigned long long versionCode(const std::string& text){
    auto a=text.find('.'),b=text.rfind('.');
    if(a==b)return 0;
    unsigned x=number(text.substr(0,a),9999),y=number(text.substr(a+1,b-a-1),9999),z=number(text.substr(b+1),9999);
    if(x>9999 || y>9999 || z>9999)return 0;
    return x*100000000ULL+y*10000+z;
}
inline const auto current=versionCode(GARDEN_LABEL);
enum class Feature { General,Skin,Action };
struct Release {
    unsigned long long code=0;
    Path version,notes[2];
    DWORD size=0;
    std::string sha;
    Feature feature=Feature::General;
};
inline bool parse(const std::string& data,Release& output){
    // Signature covers the exact UTF-8 bytes. No URL or filename is supplied by the feed.
    if(!authentic(data))return false;
    std::vector<std::string> fields(1);
    for(size_t i=0;i<data.size()-64;++i){
        auto c=data[i];
        if(c=='\n')fields.emplace_back();
        else if((unsigned char)c<32)return false;
        else fields.back()+=c;
    }
    if(fields.size()<6 || fields.size()>7 || fields[0]!="GARDENER-PIXEL-1")return false;
    Release r;r.code=versionCode(fields[1]);r.size=number(fields[2],maxPackage);r.sha=fields[3];
    if(!r.code || !r.size || r.size>maxPackage || r.sha.size()!=64 ||
       r.sha.find_first_not_of("0123456789ABCDEF")!=std::string::npos)return false;
    r.version.assign(fields[1].begin(),fields[1].end());
    if(fields[4]=="skin")r.feature=Feature::Skin;
    else if(fields[4]=="action")r.feature=Feature::Action;
    else if(fields[4]!="general")return false;
    for(size_t i=5;i<fields.size();++i){
        wchar_t s[18]{};
        if(!MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,fields[i].c_str(),-1,s,18) || !*s)return false;
        r.notes[i-5]=s;
    }
    output=std::move(r);return true;
}
inline std::string readSmall(const Path& path){
    Handle file(CreateFileW(path.c_str(),GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,0,nullptr));
    char data[1025];DWORD n=0;
    if(!file || !ReadFile(file.h,data,sizeof data,&n,nullptr) || n>1024)return {};
    return {data,n};
}
inline bool commit(const Path& from,const Path& to){
    return MoveFileExW(from.c_str(),to.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)!=FALSE;
}
inline bool writeSmall(const Path& path,const std::string& data){
    auto temp=path+L".part";DeleteFileW(temp.c_str());
    {
        Handle file(CreateFileW(temp.c_str(),GENERIC_WRITE,0,nullptr,CREATE_NEW,0,nullptr));
        DWORD n=0;
        if(!file || !WriteFile(file.h,data.data(),DWORD(data.size()),&n,nullptr) ||
           n!=data.size() || !FlushFileBuffers(file.h))return false;
    }
    return commit(temp,path);
}
inline std::string hashFile(const Path& path,DWORD expected=0){
    Handle file(CreateFileW(path.c_str(),GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,
        FILE_FLAG_SEQUENTIAL_SCAN,nullptr));
    LARGE_INTEGER size{};
    if(!file || !GetFileSizeEx(file.h,&size) || size.QuadPart<=0 || size.QuadPart>maxPackage ||
       (expected && size.QuadPart!=expected))return {};
    Hash hash;BYTE block[32768],value[32];
    DWORD n=0;
    for(;;){
        if(!ReadFile(file.h,block,sizeof block,&n,nullptr))return {};
        if(!n)break;
        if(!hash.add(block,n))return {};
    }
    if(!hash.finish(value))return {};
    std::string result;
    for(BYTE b:value){
        constexpr char digits[]="0123456789ABCDEF";
        result+=digits[b>>4];result+=digits[b&15];
    }
    return result;
}
struct Files {
    Path root,dir,config,manifest,image,helper;
    explicit Files(Path base):root(std::move(base)),dir(root+L"\\updates\\"),config(dir+L"settings.ini"),
        manifest(dir+L"pending.update"),image(dir+L"GardenerPixel.exe"),helper(dir+L"apply.exe"){}
    bool init()const{
        if(root.empty())return false;
        auto folder=root+L"\\updates";
        if(!CreateDirectoryW(folder.c_str(),nullptr) && GetLastError()!=ERROR_ALREADY_EXISTS)return false;
        auto a=GetFileAttributesW(folder.c_str());
        return (a&FILE_ATTRIBUTE_DIRECTORY) && !(a&FILE_ATTRIBUTE_REPARSE_POINT);
    }
    unsigned long long get(const wchar_t* name)const{
        wchar_t text[32]{};GetPrivateProfileStringW(L"Update",name,L"0",text,32,config.c_str());
        return _wcstoui64(text,nullptr,10);
    }
    bool put(const wchar_t* name,unsigned long long value)const{
        return WritePrivateProfileStringW(L"Update",name,std::to_wstring(value).c_str(),config.c_str())!=FALSE;
    }
    bool staged(Release& r)const{return parse(readSmall(manifest),r) && r.code>current && hashFile(image,r.size)==r.sha;}
};
struct Internet {
    HINTERNET h;
    ~Internet(){if(h)WinHttpCloseHandle(h);}
};
template<class Consume>
bool fetch(const Path& relative,DWORD limit,const std::atomic<bool>& stop,Consume consume){
    if(stop)return false;
    Internet session{WinHttpOpen(L"GardenerPixel/" GARDEN_LABEL,WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY,
                                  WINHTTP_NO_PROXY_NAME,WINHTTP_NO_PROXY_BYPASS,0)};
    if(!session.h || !WinHttpSetTimeouts(session.h,5000,6000,8000,12000))return false;
    Internet host{WinHttpConnect(session.h,L"github.com",INTERNET_DEFAULT_HTTPS_PORT,0)};
    if(!host.h)return false;
    Internet request{WinHttpOpenRequest(host.h,L"GET",(Path(channel)+relative).c_str(),nullptr,
        WINHTTP_NO_REFERER,WINHTTP_DEFAULT_ACCEPT_TYPES,WINHTTP_FLAG_SECURE|WINHTTP_FLAG_REFRESH)};
    DWORD policy=WINHTTP_OPTION_REDIRECT_POLICY_DISALLOW_HTTPS_TO_HTTP;
    if(!request.h || !WinHttpSetOption(request.h,WINHTTP_OPTION_REDIRECT_POLICY,&policy,sizeof policy) ||
       !WinHttpSendRequest(request.h,WINHTTP_NO_ADDITIONAL_HEADERS,0,nullptr,0,0,0) ||
       !WinHttpReceiveResponse(request.h,nullptr))return false;
    DWORD code=0,len=sizeof code;
    if(!WinHttpQueryHeaders(request.h,WINHTTP_QUERY_STATUS_CODE|WINHTTP_QUERY_FLAG_NUMBER,
        WINHTTP_HEADER_NAME_BY_INDEX,&code,&len,nullptr) || code!=200)return false;
    char buffer[32768];DWORD read=0;
    while(!stop){
        if(!WinHttpReadData(request.h,buffer,sizeof buffer,&read) || read>limit)return false;
        if(!read)return true;
        limit-=read;
        if(!consume(buffer,read))return false;
    }
    return false;
}
inline bool download(const Files& f,const Release& r,const std::string& data,const std::atomic<bool>& stop){
    auto temp=f.image+L".part";DeleteFileW(temp.c_str());
    bool ok=false;
    {
        Handle file(CreateFileW(temp.c_str(),GENERIC_WRITE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr));
        if(!file)return false;
        ok=fetch(L"download/v"+r.version+L"/GardenerPixel.exe",r.size,stop,[&](const char* p,DWORD n){
            DWORD written=0;return WriteFile(file.h,p,n,&written,nullptr) && written==n;
        }) && FlushFileBuffers(file.h);
    }
    if(ok && !stop && hashFile(temp,r.size)==r.sha && !stop && commit(temp,f.image) &&
       writeSmall(f.manifest,data))return true;
    DeleteFileW(temp.c_str());return false;
}
}
