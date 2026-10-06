#pragma once
#include <cstdint>
#include <cstdio>
#include <cstring>

namespace NativeChargerAnimationObservation {
struct Sample {
    uint64_t ms=0;
    unsigned frame=0,sourceFrame=0,mask=0,pumpSerial=0;
    bool known=false,out=false,trigger=false,valid=false;
    float palette[160]={};
};
// Render-thread-only bounded diagnostic. One frame's identified native passes
// are aggregated before publication. A stale/reused buffer is never evidence
// of animation availability without an identified body draw in that frame.
class Recorder {
    Sample samples_[320],pending_;
    unsigned count_=0,outFrames_=0,awayFrames_=0,outBody_=0,awayBody_=0;
    uint64_t start_=0,last_=0,awayAt_=0;
    bool started_=false,haveFrame_=false,sampleFrame_=false,away_=false,done_=false;
    bool serialKnown_=false,sawPump_=false,timedOut_=false;
    unsigned lastSerial_=0,discarded_=0;
    void Discard(){
        ++discarded_;count_=outFrames_=awayFrames_=outBody_=awayBody_=0;
        started_=haveFrame_=sampleFrame_=away_=sawPump_=false;last_=0;
    }
    void Flush(){
        if(!haveFrame_)return;
        if(pending_.known){
            if(pending_.out){++outFrames_;if(pending_.mask&1)++outBody_;}
            else{++awayFrames_;if(pending_.mask&1)++awayBody_;}
        }
        if(sampleFrame_&&count_<320){samples_[count_++]=pending_;last_=pending_.ms;}
        haveFrame_=false;
    }
public:
    void Frame(uint64_t now,unsigned frame,bool known,bool out,bool trigger,unsigned pumpSerial){
        if(done_)return;
        const bool newPump=serialKnown_&&pumpSerial!=lastSerial_;
        serialKnown_=true;lastSerial_=pumpSerial;
        if(!started_){if(!known||!out)return;started_=true;start_=now;}
        if(haveFrame_&&pending_.frame==frame)return;
        Flush();
        sawPump_=sawPump_||newPump;
        // An equipment-state blip or a no-pump automatic draw must not consume
        // the one-shot capture. Keep waiting for the user's actual pump session.
        if(!sawPump_&&((known&&!out)||now-start_>=30000)){Discard();return;}
        if(!known||out)away_=false;
        else if(!away_){away_=true;awayAt_=now;}
        timedOut_=now-start_>=30000;
        if(timedOut_ || (away_&&now-awayAt_>=3000)){done_=true;return;}
        pending_.ms=now-start_;pending_.frame=frame;pending_.sourceFrame=0;
        pending_.known=known;pending_.out=out;pending_.trigger=trigger;
        pending_.pumpSerial=pumpSerial;
        pending_.mask=0;pending_.valid=false;
        sampleFrame_=count_==0||pending_.ms-last_>=100;haveFrame_=true;
    }
    void Pass(unsigned slot){if(haveFrame_&&!done_&&slot<6)pending_.mask|=1u<<slot;}
    bool NeedBody()const{return haveFrame_&&!done_&&sampleFrame_&&!pending_.valid;}
    void Body(unsigned sourceFrame,const void* bytes,unsigned size){
        if(!NeedBody()||!bytes||size<sizeof(pending_.palette))return;
        pending_.sourceFrame=sourceFrame;
        if(sourceFrame!=pending_.frame)return;
        std::memcpy(pending_.palette,bytes,sizeof(pending_.palette));pending_.valid=true;
    }
    bool Done()const{return done_;}
    unsigned Count()const{return count_;}
    bool Write(const wchar_t* path)const{
        if(!done_)return false;
        FILE*f=nullptr;if(_wfopen_s(&f,path,L"wb")||!f)return false;
        std::fprintf(f,"{\"schema\":2,\"source\":\"identified_native_body_pre_patch_cpu\",\"pump_observed\":%s,\"discarded_no_pump_sessions\":%u,\"timed_out\":%s,\"out_frames\":%u,\"away_frames\":%u,\"out_body_frames\":%u,\"away_body_frames\":%u,\"samples\":[",sawPump_?"true":"false",discarded_,timedOut_?"true":"false",outFrames_,awayFrames_,outBody_,awayBody_);
        for(unsigned n=0;n<count_;++n){const auto&s=samples_[n];
            std::fprintf(f,"%s{\"ms\":%llu,\"frame\":%u,\"source_frame\":%u,\"known\":%s,\"out\":%s,\"trigger_down\":%s,\"pump_serial\":%u,\"pass_mask\":%u,\"valid\":%s,\"palette_words\":[",n?",":"",s.ms,s.frame,s.sourceFrame,s.known?"true":"false",s.out?"true":"false",s.trigger?"true":"false",s.pumpSerial,s.mask,s.valid?"true":"false");
            if(s.valid)for(unsigned i=0;i<160;++i){unsigned word;std::memcpy(&word,&s.palette[i],4);std::fprintf(f,"%s%u",i?",":"",word);}
            std::fprintf(f,"]}");
        }
        std::fprintf(f,"]}\n");const bool ok=std::ferror(f)==0;return std::fclose(f)==0&&ok;
    }
};
}
