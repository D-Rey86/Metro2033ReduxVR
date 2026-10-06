// Opt-in, once-per-part native-vs-archive compatibility check. Read-only and
// independent of the cold preflight lifetime, which ends before native actions.
static void ChargerPipelineTimeline(ID3D11DeviceContext1*context,int slot) {
    using namespace NativeVisualReplay;
    static bool checked=false,enabled=false;static ULONGLONG started=0;
    static unsigned seen=0,written=0;
    if(!checked){checked=true;wchar_t path[MAX_PATH];enabled=BuildVisualChargerPath(
        L"trace_native_charger_pipeline.txt",path)&&GetFileAttributesW(path)!=INVALID_FILE_ATTRIBUTES;}
    if(!enabled||slot!=0)return;
    const ULONGLONG now=GetTickCount64();if(!started)started=now;
    const unsigned sample=unsigned((now-started)/1000);if(sample>4){enabled=false;return;}
    if(seen&(1u<<sample))return;seen|=1u<<sample;
    PipelineRecipe recipe;wchar_t path[MAX_PATH],name[96];
    if(CapturePipelineRecipe(context,0,G->frame_no,AcquisitionProbe::Spec(0).samplers,&recipe)){
        swprintf_s(name,L"native_charger_pipeline_body_%u.bin",sample);
        if(BuildVisualChargerPath(name,path)&&WritePipelineRecipe(path,recipe))written|=1u<<sample;
    }
    if(sample!=4)return;
    enabled=false;FILE*f=nullptr;
    if(BuildVisualChargerPath(L"native_charger_pipeline_body_timeline.json",path)&&!_wfopen_s(&f,path,L"wb")&&f){
        fprintf(f,"{\"schema\":1,\"frame\":%u,\"seen\":%u,\"written\":%u,\"elapsed_ms\":%llu}\n",
            G->frame_no,seen,written,now-started);fclose(f);
    }
}
static void ChargerPipelineCheck(ID3D11DeviceContext1*context,int slot) {
    using namespace NativeVisualReplay;
    static bool checked=false,enabled=false;
    static unsigned seen=0,baseOnly=0,matched=0;
    if(!checked){checked=true;wchar_t path[MAX_PATH];enabled=BuildVisualChargerPath(
        L"check_native_charger_pipeline.txt",path)&&GetFileAttributesW(path)!=INVALID_FILE_ATTRIBUTES;}
    if(!enabled||slot<0||slot>=6||(seen&(1u<<slot)))return;
    seen|=1u<<slot;PipelineRecipe observed;
    if(CapturePipelineRecipe(context,unsigned(slot),G->frame_no,AcquisitionProbe::Spec(unsigned(slot)).samplers,&observed)){
        baseOnly|=1u<<slot;wchar_t name[100],path[MAX_PATH];FILE*f=nullptr;
        swprintf_s(name,L"cached-native-charger\\pipeline\\native_charger_pipeline_%u.bin",unsigned(slot));
        if(BuildVisualChargerPath(name,path)&&!_wfopen_s(&f,path,L"rb")&&f){
            PipelineRecipe saved;
            const bool read=fread(&saved,1,sizeof(saved),f)==sizeof(saved)&&fgetc(f)==EOF;fclose(f);
            observed.frame=saved.frame;
            if(read&&ValidPipelineRecipe(saved)&&!memcmp(&saved,&observed,sizeof(saved)))matched|=1u<<slot;
        }
    }
    if(seen!=63)return;
    enabled=false;wchar_t path[MAX_PATH];FILE*f=nullptr;
    if(BuildVisualChargerPath(L"native_charger_pipeline_check.json",path)&&!_wfopen_s(&f,path,L"wb")&&f){
        fprintf(f,"{\"schema\":1,\"frame\":%u,\"seen\":%u,\"base_only\":%u,\"matched\":%u}\n",
            G->frame_no,seen,baseOnly,matched);fclose(f);
    }
}
