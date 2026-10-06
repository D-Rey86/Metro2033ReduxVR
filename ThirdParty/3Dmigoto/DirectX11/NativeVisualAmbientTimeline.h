#pragma once
// Temporary CPU-only observer. Caller supplies existing lighting snapshots.
// No D3D calls, allocation or file I/O while collecting a draw sequence.
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <cwchar>

namespace NativeVisualAmbientTimeline {
struct Entry {
    unsigned frame=0,ordinal=0,indices=0,instances=0;
    uint64_t vs=0,ps=0,ambientBuffer=0,lightBuffer=0;
    unsigned ambientFrame=0,lightFrame=0;
    bool ambientValid=false,lightValid=false;
    unsigned ambient[4]={},light[8]={};
};
class Recorder {
    static const unsigned Capacity=256;
    Entry entries_[2][Capacity];
    unsigned counts_[2]={},frames_[2]={},ordinals_[2]={};
    bool scheduled_[2]={},finished_[2]={},overflow_[2]={},stateChanged_[2]={};
    uint64_t learnedAt_=0,awayAt_=0;
    bool learned_=false,awaySeen_=false,expired_=false;
public:
    void Learn(uint64_t now){if(!learned_){learned_=true;learnedAt_=now;}}
    // Arm the NEXT frame so collection never starts halfway through a phase.
    // Complete a frame even when no matching draws appear: missing data must
    // be reported, not silently retried until a favorable sequence is found.
    int Tick(bool out,unsigned frame,uint64_t now) {
        if(!learned_||Done())return -1;
        if(now-learnedAt_>120000){expired_=true;return -1;}
        for(unsigned i=0;i<2;++i)if(scheduled_[i]&&frame>frames_[i])finished_[i]=true;
        for(unsigned i=0;i<2;++i)if(scheduled_[i]&&frame==frames_[i]&&out!=(i==0))stateChanged_[i]=true;
        if(Done())return -1;
        if(out&&!scheduled_[1])awaySeen_=false;
        if(!out&&!awaySeen_){awaySeen_=true;awayAt_=now;}
        const unsigned kind=out?0:1;
        const uint64_t since=out?learnedAt_:awayAt_;
        if(!scheduled_[kind]&&now-since>=3000){scheduled_[kind]=true;frames_[kind]=frame+1;}
        return scheduled_[kind]&&!finished_[kind]&&frames_[kind]==frame?int(kind):-1;
    }
    void Add(unsigned kind,Entry entry) {
        if(kind>1||finished_[kind]||!scheduled_[kind]||entry.frame!=frames_[kind])return;
        entry.ordinal=ordinals_[kind]++;
        if(counts_[kind]==Capacity){overflow_[kind]=true;return;}
        entries_[kind][counts_[kind]++]=entry;
    }
    bool Done()const{return expired_||(finished_[0]&&finished_[1]);}
    unsigned Count(unsigned kind)const{return kind<2?counts_[kind]:0;}
    bool Write(const wchar_t* path)const {
        if(!Done())return false;
        FILE*f=nullptr;if(_wfopen_s(&f,path,L"wb")||!f)return false;
        std::fprintf(f,"{\"schema\":1,\"source\":\"existing_cpu_snapshots\",\"expired\":%s,\"segments\":[",expired_?"true":"false");
        for(unsigned k=0;k<2;++k){
            std::fprintf(f,"%s{\"charger_out\":%s,\"frame\":%u,\"finished\":%s,\"overflow\":%s,\"state_changed\":%s,\"entries\":[",k?",":"",k?"false":"true",frames_[k],finished_[k]?"true":"false",overflow_[k]?"true":"false",stateChanged_[k]?"true":"false");
            for(unsigned i=0;i<counts_[k];++i){const auto&e=entries_[k][i];
                std::fprintf(f,"%s{\"ordinal\":%u,\"vs\":\"%016llX\",\"ps\":\"%016llX\",\"indices\":%u,\"instances\":%u,\"ambient_buffer\":\"%016llX\",\"light_buffer\":\"%016llX\",\"ambient_frame\":%u,\"light_frame\":%u,\"ambient_valid\":%s,\"light_valid\":%s,\"ambient_words\":[",i?",":"",e.ordinal,e.vs,e.ps,e.indices,e.instances,e.ambientBuffer,e.lightBuffer,e.ambientFrame,e.lightFrame,e.ambientValid?"true":"false",e.lightValid?"true":"false");
                for(unsigned w=0;w<4;++w)std::fprintf(f,"%s%u",w?",":"",e.ambient[w]);
                std::fprintf(f,"],\"light_words\":[");for(unsigned w=0;w<8;++w)std::fprintf(f,"%s%u",w?",":"",e.light[w]);
                std::fprintf(f,"]}");
            }
            std::fprintf(f,"]}");
        }
        std::fprintf(f,"]}\n");const bool ok=std::ferror(f)==0;std::fclose(f);return ok;
    }
};
}
