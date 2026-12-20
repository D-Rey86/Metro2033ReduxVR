static const char* scenes[] = {"gameplay", "main_menu", "loading", "pause", "other", "range"};

const char* SampleHeader(FrameSample)
{
    return "relative_ms,frame,render_mode,render_eye,paused,pose_valid,submit_left,submit_right,"
        "wait_result,wait_ms,runtime_timing_valid,runtime_presents,runtime_dropped,"
        "runtime_reprojection_flags,compositor_gpu_ms,total_gpu_ms,xr_period_ms,xr_should_render,"
        "scene,frame_ms,present_thread_cpu_ms,submit_ms,present_ms,d3d11_span_ms,draws,"
        "other_read_maps,other_read_ms,depth_maps,depth_ms,other_polls,other_poll_ms,"
        "occlusion_polls,occlusion_ms,twin_draws,twin_ms,primary_draws,primary_ms,single_pass_draws,single_pass_ms,base_w,base_h,scene_w,scene_h,eye_w,eye_h,capture";
}

void Value(FILE* file, double value)
{
    if (value >= 0) fprintf(file,"%.4f",value);
    fputc(',',file);
}

void WriteSample(FILE* file, const FrameSample& s)
{
    fprintf(file, "%u,%u,%u,%d,%d,%d,%d,%d,%.3f,%d,", s.frame, s.mode, s.eye,
        s.paused, s.poseValid, s.submitLeft, s.submitRight, s.waitResult, s.waitMs, s.hasCompositorTiming);
    if (s.hasCompositorTiming) {
        fprintf(file,"%u,%u,%u,",s.presents,s.dropped,s.reprojection);
        Value(file,s.compositorGpuMs > 0 ? s.compositorGpuMs : -1);
        Value(file,s.totalGpuMs > 0 ? s.totalGpuMs : -1);
    } else fputs(",,,,,",file);
    Value(file,s.predictedPeriodMs > 0 ? s.predictedPeriodMs : -1);
    if (s.xrShouldRender >= 0) fprintf(file,"%d",s.xrShouldRender);
    fprintf(file,",%s,",scenes[s.scene]);
    Value(file,s.interval);
    Value(file,s.cpu);
    Value(file,s.submit);
    Value(file,s.present);
    Value(file,s.span);
    // Capture starts at a pose boundary. No draw interval precedes that first sample.
    if (s.interval < 0) {
        fputc(',',file);
        for (unsigned i=0; i<ProbeCount; ++i) fputs(",,",file);
    } else {
        fprintf(file,"%u,",s.draws);
        for (unsigned i=0; i<ProbeCount; ++i) fprintf(file,"%u,%.4f,",s.calls[i],s.ms[i]);
    }
    for (auto size : {s.baseW,s.baseH,s.width,s.height,s.eyeW,s.eyeH}) {
        if (size) fprintf(file,"%u",size);
        fputc(',',file);
    }
    fprintf(file,"%llu\n",frames.marker);
}

bool Summary()
{
    const wchar_t* path = L"vr_diagnostics\\frame-summary.txt";
    const wchar_t* temp = L"vr_diagnostics\\frame-summary.txt.tmp";
    auto f = _wfsopen(temp,L"wb",_SH_DENYRW);
    if (!f) return false;
    const auto& start = frames.samples[0];
    fprintf(f,"session=%llu capture=%llu display_hz=%.3f scale=%.3f expanded=%d background=%d disable_dof=%d\n",
        sessionId,frames.marker,displayHz,start.scale,start.expanded,start.background,start.dof);
    fputs("Intervals end at pose return. First interval and intervals crossing scenes excluded from percentiles.\n"
          "Wait, submit, DXGI present and Map are elapsed calls. CPU is Present thread execution (coarse OS ticks, average across frames).\n"
          "D3D11 span is GPU timestamps after pose wait through next Present entry, including idle.\n"
          "Draws are original hooks. Primary includes shared mono dispatch. Twin is inline second-eye dispatch. Single-pass covers both eyes.\n"
          "Depth is the known Metro readback call site. Timing columns overlap. Do not sum them.\n"
          "OpenVR compositor sampled every fourth frame. Empty or negative metrics unavailable. "
          "Bottleneck unknown without corroborating evidence.\n",f);
    double durations[capacity];
    for (unsigned scene=0; scene<ARRAYSIZE(scenes); ++scene) {
        unsigned count=0, n=0, missing=0, runtime=0, budgets=0, over=0, mismatch=0, worst=0;
        double sum=0, peak=0, wait=0, submit=0, present=0, span=0, depth=0, cpu=0;
        unsigned depthFrames=0, spans=0, submits=0, presents=0, cpus=0;
        for (unsigned i=0; i<frames.count; ++i) {
            const auto& s=frames.samples[i];
            if (s.scene!=scene) continue;
            ++count;
            missing += s.span<0;
            runtime += s.hasCompositorTiming;
            if (!i || frames.samples[i-1].scene!=scene || s.interval<=0) continue;
            durations[n++]=s.interval;
            sum+=s.interval;
            wait+=s.waitMs;
            if (s.calls[DepthMap]) { depth+=s.ms[DepthMap]; ++depthFrames; }
            if (s.submit>=0) { submit+=s.submit; ++submits; }
            if (s.present>=0) { present+=s.present; ++presents; }
            if (s.span>=0) { span+=s.span; ++spans; }
            if (s.cpu>=0) { cpu+=s.cpu; ++cpus; }
            if (s.interval>peak) { peak=s.interval; worst=s.frame; }
            double period=s.predictedPeriodMs>0 ? s.predictedPeriodMs : displayHz>0 ? 1000/displayHz : 0;
            if (period>0) {
                ++budgets;
                over += s.interval>period;
                mismatch += displayHz>0 && fabs(period*displayHz-1000)>20;
            }
        }
        if (!count) continue;
        fprintf(f,"scene=%s samples=%u intervals=%u d3d_missing=%u compositor_valid=%u ",scenes[scene],count,n,missing,runtime);
        if (n) {
            std::sort(durations,durations+n);
            fprintf(f,"fps=%.2f median_ms=%.3f p95_ms=%.3f p99_ms=%.3f worst_ms=%.3f worst_frame=%u ",
                1000*n/sum,(durations[(n-1)/2]+durations[n/2])/2,durations[(95*n-1)/100],
                durations[(99*n-1)/100],peak,worst);
        }
        if (n) fprintf(f,"mean_wait_ms=%.3f depth_frames=%u ",wait/n,depthFrames);
        if (depthFrames) fprintf(f,"mean_depth_ms=%.3f ",depth/depthFrames);
        if (cpus) fprintf(f,"mean_thread_cpu_ms=%.3f ",cpu/cpus);
        if (submits) fprintf(f,"mean_submit_ms=%.3f ",submit/submits);
        if (presents) fprintf(f,"mean_present_ms=%.3f ",present/presents);
        if (spans) fprintf(f,"mean_span_ms=%.3f ",span/spans);
        if (budgets) fprintf(f,"over_period=%u/%u (strict, not drops) period_disagreement_gt2pct=%u",over,budgets,mismatch);
        fputc('\n',f);
    }
    // Keep the startup evidence paired with this capture after the next log rotation.
    // Only known machine fields are eligible. Never copy arbitrary log contents.
    auto session = _wfsopen(L"vr_compatibility_log.txt",L"rb",_SH_DENYNO);
    if (session) {
        char line[1025];
        for (unsigned lines=0; lines<256 && fgets(line,sizeof(line),session); ++lines) {
            const char* field = strstr(line, " ms] ");
            if (!field || line[0]!='[' || !strchr(line,'\n')) continue;
            field+=5;
            for (auto prefix : {"cpu=", "windows_build=", "store_hint=", "game_image_timestamp=",
                    "game_adapter=", "game_adapter_umd_version=", "vr_adapter_index=", "interface=",
                    "openvr_recommended_per_eye=", "active_weapon_hand=", "scene_base=", "submitted_eyes="}) {
                if (strncmp(field,prefix,strlen(prefix))==0) { fputs(field,f); break; }
            }
        }
        fclose(session);
    }
    ResourceHistory copy;
    AcquireSRWLockShared(&resourceLock);
    copy = resources;
    ReleaseSRWLockShared(&resourceLock);
    fputs("relative_ms,process_pct_one_core_100,peak_logical_mhz,adapter_busiest_node_pct,peak_node_mhz,"
          "local_used_mib,local_budget_mib,free_ram_mib,working_set_mib,logical_cpu_pct...\n",f);
    if (copy.capture == frames.marker)
        for (unsigned i=0; i<copy.count; ++i) {
            const auto& r=copy.samples[i];
            fprintf(f,"%.3f,%.2f,%d,%.2f,%d,%d,%d,%d,%d",r.at-start.at,r.process,r.cpuMHz,
                r.gpu,r.gpuMHz,r.localMiB,r.budgetMiB,r.freeMiB,r.workingMiB);
            for (unsigned j=0; j<r.count; ++j) fprintf(f,",%d",r.cores[j]);
            fputc('\n',f);
        }
    bool good=!ferror(f);
    if (fclose(f) || !good || !MoveFileExW(temp,path,MOVEFILE_REPLACE_EXISTING)) {
        DeleteFileW(temp);
        return false;
    }
    return true;
}
