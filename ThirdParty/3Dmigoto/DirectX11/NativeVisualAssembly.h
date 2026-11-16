#pragma once
#include "NativeVisualPass.h"

namespace NativeVisualReplay {
// Non-owning coordinator: the six acquired Pass objects must outlive this.
// Configure once on acquisition; reset before releasing/replacing assets.
// Boundary gate remains responsible for one ordered invocation per frame.
class Assembly {
    Pass* passes_[6]={};
    ID3D11DeviceContext1* context_=nullptr;
    unsigned long long generation_=0;
public:
    void Reset(){for(auto&p:passes_)p=nullptr;context_=nullptr;generation_=0;}
    bool Configure(ID3D11DeviceContext1* context,unsigned long long generation,Pass* const (&passes)[6]){
        Reset();if(!context||!generation)return false;
        for(unsigned i=0;i<6;++i){
            if(!passes[i]||!passes[i]->ReadyFor(context,i==0?1:i==5?3:2,i==0?3:1))return false;
            for(unsigned j=0;j<i;++j)if(passes[j]==passes[i])return false;
        }
        for(unsigned i=0;i<6;++i)passes_[i]=passes[i];
        context_=context;generation_=generation;return true;
    }
    struct Result { bool complete=false;unsigned draws=0; };
    bool Preflight(unsigned phase,unsigned frame,unsigned long long generation,const EyeBindings (&inputs)[6][2],unsigned eyeCount=2)const{
        if(!context_||generation!=generation_||phase<1||phase>3||(eyeCount!=1&&eyeCount!=2))return false;
        const unsigned begin=phase==1?0:phase==2?1:5,end=phase==1?1:phase==2?5:6;
        // Validate every pass and active eye before the first state swap/upload.
        for(unsigned i=begin;i<end;++i){
            for(unsigned e=0;e<eyeCount;++e)
                if(inputs[i][e].frame!=frame||inputs[i][e].generation!=generation)return false;
            if(!passes_[i]->CanReplayEyes(context_,inputs[i],eyeCount))return false;
        }
        return true;
    }
    Result Replay(unsigned phase,unsigned frame,unsigned long long generation,const EyeBindings (&inputs)[6][2],unsigned eyeCount=2){
        Result result;if(!Preflight(phase,frame,generation,inputs,eyeCount))return result;
        const unsigned begin=phase==1?0:phase==2?1:5,end=phase==1?1:phase==2?5:6;
        for(unsigned i=begin;i<end;++i){
            if(!passes_[i]->ReplayEyes(context_,inputs[i],eyeCount))return result;
            result.draws+=eyeCount;
        }
        result.complete=true;return result;
    }
};
}
