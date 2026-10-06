// Development-only, read-only startup census. Observe ordinary shared-shader
// draws BEFORE the first native charger draw, then compare exact identities
// against that positive control. No route publication, resource copy or replay.
static void ChargerStartupProbe(int nativeSlot,UINT64 ps,bool boundary)
{
    using NativeVisualReplay::ComPtr;
    static bool checked=false,enabled=false,done=false,known=false,out=false;
    static unsigned frame=~0u,firstFrame=0,lastBefore=0,firstNative=0,seenNative=0;
    static ULONGLONG began=0,now=0;
    static unsigned long long generation=0;
    static bool changed=false;
    struct Sample {
        ComPtr<ID3D11RenderTargetView> outputs[3];
        ComPtr<ID3D11DepthStencilView> depth;
        ComPtr<ID3D11ShaderResourceView> sampledDepth;
        ComPtr<ID3D11Buffer> camera;
        unsigned draws=0,frames=0,last=~0u,first=0,conflicts=0,badCount=0;
        bool nativeMatch=false;
    };
    static Sample samples[3];
    if(!checked){checked=true;wchar_t path[MAX_PATH];enabled=BuildVisualChargerPath(
        L"observe_native_charger_startup.txt",path)&&GetFileAttributesW(path)!=INVALID_FILE_ATTRIBUTES;}
    if(!enabled||done||boundary)return;
    if(frame!=G->frame_no){
        frame=G->frame_no;now=GetTickCount64();
        known=VRPose::IsGameplayModeActive()&&!VRMenu::IsOpen()&&VRPose::GetChargerOutForDiagnostics(&out);
        if(known&&!began){began=now;firstFrame=frame;generation=StereoTwin::gViewGeneration;}
        if(began&&generation!=StereoTwin::gViewGeneration)changed=true;
    }
    if(!began)return;
    // Stop collecting as soon as a charger draw is actually observed, even if
    // semantic state is unknown that frame. Never contaminate pre-draw samples.
    if(nativeSlot>=0&&!firstNative)firstNative=frame;
    int source=ps==0xC60F5D5B4F618297ULL?0:ps==0x62476B887061B62EULL?1:
        ps==0xAAC376CA15A8A7B4ULL?2:-1;
    if(known&&!out&&!firstNative&&source>=0){
        auto&s=samples[source];const UINT count=source==0?3:1;
        if(sBoundRTVCount!=count)++s.badCount;
        else {
            bool same=true;
            for(UINT i=0;i<count;++i)same=same&&s.outputs[i].Get()==sBoundRTVs[i];
            same=same&&s.depth.Get()==sBoundDSV&&s.camera.Get()==sBoundVSCB[1];
            if(source==1)same=same&&s.sampledDepth.Get()==sBoundPSSRVs[2];
            if(!s.draws){
                for(UINT i=0;i<count;++i)s.outputs[i]=sBoundRTVs[i];
                s.depth=sBoundDSV;s.camera=sBoundVSCB[1];s.first=frame;
                if(source==1)s.sampledDepth=sBoundPSSRVs[2];
            }else if(!same)++s.conflicts;
            ++s.draws;if(s.last!=frame){++s.frames;s.last=frame;}
            lastBefore=frame;
        }
    }
    const int control=nativeSlot==0?0:nativeSlot==3?1:nativeSlot==5?2:-1;
    if(control>=0&&!(seenNative&(1u<<control))){
        seenNative|=1u<<control;auto&s=samples[control];const UINT count=control==0?3:1;
        bool same=s.draws&&sBoundRTVCount==count&&s.depth.Get()==sBoundDSV
            &&s.camera.Get()==sBoundVSCB[1];
        for(UINT i=0;i<count;++i)same=same&&s.outputs[i].Get()==sBoundRTVs[i];
        if(control==1)same=same&&s.sampledDepth.Get()==sBoundPSSRVs[2];
        s.nativeMatch=same&&!s.conflicts&&!s.badCount&&!changed;
    }
    // Single bounded receipt on complete native control or 60s of gameplay.
    if(seenNative!=7&&now-began<60000)return;
    done=true;wchar_t path[MAX_PATH];FILE*f=nullptr;
    if(BuildVisualChargerPath(L"native_charger_startup.json",path)&&!_wfopen_s(&f,path,L"wb")&&f){
        fprintf(f,"{\"schema\":1,\"read_only\":true,\"render_ready\":false,\"generation\":%llu,"
            "\"generation_changed\":%s,\"first_gameplay_frame\":%u,\"last_pre_native_frame\":%u,"
            "\"first_native_frame\":%u,\"native_mask\":%u,\"samples\":[",
            generation,changed?"true":"false",firstFrame,lastBefore,firstNative,seenNative);
        for(unsigned i=0;i<3;++i){const auto&s=samples[i];
            fprintf(f,"%s{\"role\":%u,\"draws\":%u,\"frames\":%u,\"first\":%u,"
                "\"conflicts\":%u,\"bad_count\":%u,\"native_match\":%s,\"camera\":\"%p\","
                "\"outputs\":[\"%p\",\"%p\",\"%p\"],\"depth\":\"%p\",\"sampled_depth\":\"%p\"}",
                i?",":"",i,s.draws,s.frames,s.first,s.conflicts,s.badCount,s.nativeMatch?"true":"false",
                s.camera.Get(),s.outputs[0].Get(),s.outputs[1].Get(),s.outputs[2].Get(),
                s.depth.Get(),s.sampledDepth.Get());
        }
        fprintf(f,"]}\n");fclose(f);
    }
    for(auto&s:samples)s=Sample{};
}
