// Development-only, bounded acquisition. Never enabled in a release build.
// Count matching schedules evidence collection; it does NOT identify the mask.
static void ObserveNativeGasMaskCapture(HackerContext* context, UINT indices)
{
    static bool checked=false, armed=false, baseline=false, candidate=false;
    static unsigned frame=~0u, activeFrames=0, seenCandidate=~0u;
    if(!checked){
        checked=true;
        wchar_t path[MAX_PATH]={};
        armed=BuildVisualChargerPath(L"capture_native_gas_mask.txt",path)
            &&GetFileAttributesW(path)!=INVALID_FILE_ATTRIBUTES;
    }
    if(!armed||!context||(baseline&&candidate))return;
    if(!VRPose::IsGameplayModeActive()||VRMenu::IsOpen())return;
    // Schedule at a subsequent frame boundary so the candidate draw itself is
    // included by the FrameAnalysisContext wrapper, not just later submissions.
    if(frame!=G->frame_no){
        frame=G->frame_no;
        ++activeFrames;
        const bool dueCandidate=!candidate&&seenCandidate!=~0u&&frame!=seenCandidate;
        const bool dueBaseline=!baseline&&activeFrames>=120;
        if((dueCandidate||dueBaseline)&&!G->analyse_frame){
            void* analysis=nullptr;
            if(FAILED(context->QueryInterface(IID_FrameAnalysisContext,&analysis))||!analysis){
                armed=false;return;
            }
            static_cast<IUnknown*>(analysis)->Release();
            wchar_t path[MAX_PATH]={};
            if(!GetModuleFileNameW(migoto_handle,path,MAX_PATH)){armed=false;return;}
            wchar_t* slash=wcsrchr(path,L'\\');
            if(!slash){armed=false;return;}
            slash[1]=0;
            SYSTEMTIME now;GetLocalTime(&now);
            wchar_t folder[128];
            swprintf_s(folder,L"FrameAnalysis-GasMask-%s-%04u%02u%02u-%02u%02u%02u-%03u",
                dueCandidate?L"candidate":L"control",now.wYear,now.wMonth,now.wDay,
                now.wHour,now.wMinute,now.wSecond,now.wMilliseconds);
            if(wcscat_s(path,MAX_PATH,folder)||!CreateDirectoryEnsuringAccess(path)){
                armed=false;return;
            }
            wcscpy_s(G->ANALYSIS_PATH,MAX_PATH,path);
            const auto options=FrameAnalysisOptions(
                int(FrameAnalysisOptions::DUMP_SRV)|int(FrameAnalysisOptions::DUMP_CB)
                |int(FrameAnalysisOptions::DUMP_VB)|int(FrameAnalysisOptions::DUMP_IB)
                |int(FrameAnalysisOptions::FMT_2D_DDS)|int(FrameAnalysisOptions::FMT_BUF_TXT)
                |int(FrameAnalysisOptions::FMT_BUF_BIN)|int(FrameAnalysisOptions::MONO)
                |int(FrameAnalysisOptions::SHARE_DEDUPED));
            G->def_analyse_options=G->cur_analyse_options=options;
            G->frame_analysis_seen_rts.clear();G->analyse_frame_no=1;G->analyse_frame=true;
            context->FrameAnalysisTrigger(FrameAnalysisOptions(int(options)|int(FrameAnalysisOptions::PERSIST)));
            if(dueCandidate)candidate=true;
            baseline=true;
        }
    }
    if(indices==5706&&!candidate)seenCandidate=G->frame_no;
}
