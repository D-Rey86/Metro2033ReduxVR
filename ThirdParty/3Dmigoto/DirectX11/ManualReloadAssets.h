#pragma once
#include <cstdio>
#include <cstring>
#include <cwchar>
#if defined(METRO_EMBEDDED_RELOAD)
#include <windows.h>
#endif

namespace ManualReloadAssets {
struct View { const unsigned char* data=nullptr; size_t size=0; };

// Keep the existing loaders and asset checks. Only the manual reload subtree
// is backed by resources, and loose files cannot override its release data.
inline bool IsEmbedded(const wchar_t* path, View& result) {
    result={};
#if defined(METRO_EMBEDDED_RELOAD)
    if(!path)return false;
    const auto slash=[](wchar_t c){return c==L'/'||c==L'\\';};
    constexpr wchar_t prefix[]=L"VisualGestures/manual-reload/";
    constexpr size_t length=sizeof(prefix)/sizeof(*prefix)-1;
    for(const wchar_t* segment=path;*segment;++segment){
        if(segment!=path&&!slash(segment[-1]))continue;
        size_t n=0;
        while(n<length&&segment[n]&&(prefix[n]==segment[n]||(prefix[n]==L'/'&&slash(segment[n]))))++n;
        if(n!=length)continue;
        wchar_t name[128]=L"MR_";size_t i=3;
        for(auto p=segment+length;*p;++p){
            if(i+1>=sizeof(name)/sizeof(*name))return true;
            const auto c=*p;
            name[i++]=(slash(c)||c==L'.'||c==L'-')?L'_':c>=L'a'&&c<=L'z'?c-L'a'+L'A':c;
        }
        static const HMODULE module=[]{
            HMODULE self=nullptr;
            GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                reinterpret_cast<LPCWSTR>(&IsEmbedded),&self);
            return self;
        }();
        if(!module)return true;
        const HRSRC handle=FindResourceW(module,name,MAKEINTRESOURCEW(10)); // RT_RCDATA
        if(!handle)return true;
        const HGLOBAL loaded=LoadResource(module,handle);
        if(loaded)result={static_cast<const unsigned char*>(LockResource(loaded)),SizeofResource(module,handle)};
        return true;
    }
#else
    (void)path;
#endif
    return false;
}

class Reader {
    FILE* file_=nullptr;
    View view_;
public:
    Reader()=default;
    Reader(const Reader&)=delete;
    Reader& operator=(const Reader&)=delete;
    ~Reader(){Close();}
    bool Open(const wchar_t* path){
        Close();
        if(!path)return false;
        if(IsEmbedded(path,view_))return view_.data&&view_.size;
        return _wfopen_s(&file_,path,L"rb")==0&&file_;
    }
    void Close(){if(file_){std::fclose(file_);file_=nullptr;}view_={};}
    bool Read(void* dest,size_t bytes){
        if(file_)return std::fread(dest,1,bytes,file_)==bytes;
        if(!view_.data||bytes>view_.size)return false;
        std::memcpy(dest,view_.data,bytes);view_.data+=bytes;view_.size-=bytes;return true;
    }
    bool End(){return file_?std::fgetc(file_)==EOF:view_.data&&view_.size==0;}
    bool HasTail(size_t bytes){
        if(!file_)return view_.data&&view_.size==bytes;
        const long current=std::ftell(file_);
        return current>=0&&!std::fseek(file_,0,SEEK_END)&&std::ftell(file_)==current+long(bytes);
    }
};
}
