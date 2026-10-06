#pragma once
#include <cstdint>
#include <cstdio>
namespace ChargerReleaseTrace {
struct Event { uint64_t ms; int kind,a,b,c,d; };
// Caller serializes access. Fixed-size diagnostic ring, no per-event I/O.
class Recorder {
    Event events_[1024]={};
    unsigned total_=0;
    uint64_t start_=0,endAt_=0;
    bool started_=false,ending_=false,done_=false;
public:
    void Start(uint64_t now){if(!started_){start_=now;started_=true;}}
    bool Started()const{return started_;}
    bool Done()const{return done_;}
    void Add(uint64_t now,int kind,int a,int b,int c,int d){
        if(started_&&!done_)events_[total_++%1024]={now-start_,kind,a,b,c,d};
    }
    void Tick(uint64_t now,bool known,bool out){
        if(!started_||done_)return;
        if(known&&!out&&!ending_){ending_=true;endAt_=now;}
        // Keep the final 500ms of action dispatch after first away transition.
        if((ending_&&now-endAt_>=500)||now-start_>=30000)done_=true;
    }
    bool Write(const wchar_t* path)const{
        if(!done_)return false;
        FILE*f=nullptr;if(_wfopen_s(&f,path,L"wb")||!f)return false;
        const unsigned count=total_<1024?total_:1024,first=total_-count;
        std::fprintf(f,"{\"schema\":1,\"total\":%u,\"overflow\":%s,\"ended_after_holster\":%s,\"events\":[",total_,total_>1024?"true":"false",ending_?"true":"false");
        for(unsigned i=0;i<count;++i){const auto&e=events_[(first+i)%1024];
            std::fprintf(f,"%s{\"ms\":%llu,\"kind\":%d,\"a\":%d,\"b\":%d,\"c\":%d,\"d\":%d}",i?",":"",e.ms,e.kind,e.a,e.b,e.c,e.d);}
        std::fprintf(f,"]}\n");bool ok=std::ferror(f)==0;return std::fclose(f)==0&&ok;
    }
};
}
