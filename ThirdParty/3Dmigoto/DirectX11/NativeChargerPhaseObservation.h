#pragma once
// Temporary bounded CPU-only draw-order observation, never a render policy.
#include <cstdint>
#include <cstdio>

namespace NativeChargerPhaseObservation {
struct Entry {
    unsigned frame=0,type=0,count=0,instances=0,outputs=0;
    int nativeSlot=-1;
    uint64_t vs=0,ps=0,rtv[8]={},depth=0,textures[4]={};
    uint64_t ambientBuffer=0,lightBuffer=0;
    unsigned ambientFrame=0,lightFrame=0,ambient[4]={},light[8]={};
    bool ambientValid=false,lightValid=false;
};
class Recorder {
    static const unsigned Capacity=8192;
    Entry entries_[2][Capacity];
    unsigned counts_[2]={},frames_[2]={},mask_=0,learnFrame_=0;
    bool scheduled_[2]={},finished_[2]={},changed_[2]={},overflow_[2]={};
    bool learned_=false,expired_=false,away_=false;
    uint64_t learnedAt_=0,awayAt_=0;
public:
    void Native(unsigned frame,unsigned slot,uint64_t now) {
        if(learned_||slot>=6)return;
        if(frame!=learnFrame_){learnFrame_=frame;mask_=0;}
        mask_|=1u<<slot;
        if(mask_==63){learned_=true;learnedAt_=now;}
    }
    int Tick(bool known,bool out,unsigned frame,uint64_t now) {
        if(!learned_||Done())return -1;
        for(unsigned k=0;k<2;++k){
            if(scheduled_[k]&&frame>frames_[k])finished_[k]=true;
            if(scheduled_[k]&&frame==frames_[k]&&(!known||out!=(k==0)))changed_[k]=true;
        }
        if(now-learnedAt_>90000){expired_=true;return -1;}
        if(Done())return -1;
        if(!known){away_=false;return -1;}
        if(!out&&!scheduled_[0]){learned_=false;mask_=0;away_=false;return -1;}
        // Do not consume the away sample before the out reference completes.
        if(out){away_=false;}
        else if(finished_[0]&&!away_){away_=true;awayAt_=now;}
        const unsigned kind=out?0:1;
        if(!scheduled_[kind] && ((out&&now-learnedAt_>=3000)
            || (!out&&away_&&now-awayAt_>=1000))) {
            scheduled_[kind]=true;frames_[kind]=frame+1;
        }
        return scheduled_[kind]&&!finished_[kind]&&frame==frames_[kind]?int(kind):-1;
    }
    void Add(unsigned kind,const Entry& e) {
        if(kind>1||!scheduled_[kind]||finished_[kind]||e.frame!=frames_[kind])return;
        if(counts_[kind]==Capacity){overflow_[kind]=true;return;}
        entries_[kind][counts_[kind]++]=e;
    }
    bool Done()const{return expired_||(finished_[0]&&finished_[1]);}
    unsigned Count(unsigned k)const{return k<2?counts_[k]:0;}
    bool Changed(unsigned k)const{return k<2&&changed_[k];}
    bool Overflow(unsigned k)const{return k<2&&overflow_[k];}
    bool Write(FILE* f)const {
        if(!f||!Done())return false;
        std::fprintf(f,"{\"schema\":1,\"source\":\"logical_binding_cpu_snapshots\",\"expired\":%s,\"segments\":[",expired_?"true":"false");
        for(unsigned k=0;k<2;++k){
            std::fprintf(f,"%s{\"charger_out\":%s,\"frame\":%u,\"finished\":%s,\"state_changed\":%s,\"overflow\":%s,\"entries\":[",k?",":"",k?"false":"true",frames_[k],finished_[k]?"true":"false",changed_[k]?"true":"false",overflow_[k]?"true":"false");
            for(unsigned n=0;n<counts_[k];++n){const auto&e=entries_[k][n];
                std::fprintf(f,"%s{\"ordinal\":%u,\"type\":%u,\"count\":%u,\"instances\":%u,\"native_slot\":%d,\"vs\":\"%016llX\",\"ps\":\"%016llX\",\"output_count\":%u,\"depth\":\"%016llX\",\"rtv\":[",n?",":"",n,e.type,e.count,e.instances,e.nativeSlot,(unsigned long long)e.vs,(unsigned long long)e.ps,e.outputs,(unsigned long long)e.depth);
                for(unsigned i=0;i<8;++i)std::fprintf(f,"%s\"%016llX\"",i?",":"",(unsigned long long)e.rtv[i]);
                std::fprintf(f,"],\"textures\":[");for(unsigned i=0;i<4;++i)std::fprintf(f,"%s\"%016llX\"",i?",":"",(unsigned long long)e.textures[i]);
                std::fprintf(f,"],\"ambient_buffer\":\"%016llX\",\"light_buffer\":\"%016llX\",\"ambient_frame\":%u,\"light_frame\":%u,\"ambient_valid\":%s,\"light_valid\":%s,\"ambient_words\":[",(unsigned long long)e.ambientBuffer,(unsigned long long)e.lightBuffer,e.ambientFrame,e.lightFrame,e.ambientValid?"true":"false",e.lightValid?"true":"false");
                for(unsigned i=0;i<4;++i)std::fprintf(f,"%s%u",i?",":"",e.ambient[i]);
                std::fprintf(f,"],\"light_words\":[");for(unsigned i=0;i<8;++i)std::fprintf(f,"%s%u",i?",":"",e.light[i]);
                std::fprintf(f,"]}");
            }
            std::fprintf(f,"]}");
        }
        std::fprintf(f,"]}\n");return std::ferror(f)==0;
    }
};
}
