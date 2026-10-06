#pragma once
#include <cstdint>
#include <cstdio>
#include <cstring>
namespace NativeGaugeObservation {
struct Sample {
    uint64_t ms=0,buffer=0;
    unsigned frame=0,sourceFrame=0;
    bool valid=false;
    bool triggerDown=false;
    float needle[12]={},root[12]={};
};
class Recorder {
    Sample samples_[320];
    unsigned count_=0;
    uint64_t start_=0,last_=0;
    bool started_=false,done_=false;
public:
    void Start(uint64_t now){if(!started_){started_=true;start_=now;}}
    void Tick(bool out,uint64_t now){if(started_&&(!out||now-start_>=30000))done_=true;}
    bool Due(uint64_t now)const{return started_&&!done_&&count_<320&&(!count_||now-last_>=100);}
    void Add(uint64_t now,Sample s){if(!Due(now))return;s.ms=now-start_;samples_[count_++]=s;last_=now;}
    bool Done()const{return done_;}
    unsigned Count()const{return count_;}
    bool Write(const wchar_t* path)const{
        if(!done_)return false;
        FILE*f=nullptr;if(_wfopen_s(&f,path,L"wb")||!f)return false;
        std::fprintf(f,"{\"schema\":1,\"source\":\"pre_patch_cpu_bone_palette\",\"needle_offset\":12,\"root_offset\":36,\"samples\":[");
        for(unsigned i=0;i<count_;++i){const auto&s=samples_[i];
            std::fprintf(f,"%s{\"ms\":%llu,\"frame\":%u,\"source_frame\":%u,\"buffer\":\"%016llX\",\"valid\":%s,\"needle_words\":[",i?",":"",s.ms,s.frame,s.sourceFrame,s.buffer,s.valid?"true":"false");
            for(unsigned j=0;j<12;++j){unsigned word;std::memcpy(&word,&s.needle[j],4);std::fprintf(f,"%s%u",j?",":"",word);}
            std::fprintf(f,"],\"trigger_down\":%s,\"root_words\":[",s.triggerDown?"true":"false");
            for(unsigned j=0;j<12;++j){unsigned word;std::memcpy(&word,&s.root[j],4);std::fprintf(f,"%s%u",j?",":"",word);}
            std::fprintf(f,"]}");
        }
        std::fprintf(f,"]}\n");const bool ok=std::ferror(f)==0;return std::fclose(f)==0&&ok;
    }
};
}
