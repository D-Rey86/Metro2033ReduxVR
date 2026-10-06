// Diagnostic build only: first four grabs, at most 2048 fixed records per grab.
// No per-frame formatting, allocations, scans or file I/O. Flush only on release.
#if defined(METRO_HEALING_TRACE)
struct HealingTraceRow {unsigned frame,event,state,flags,count;int slot;float value[16];};
static HealingTraceRow sHealingTraceRows[2048];
static unsigned sHealingTraceCount=0,sHealingTraceSessions=0;
static bool sHealingTraceActive=false;
static float HealingTraceHealth(void* player){
    if(!player)return -1;
    __try {return *(float*)((BYTE*)player+0x308);}
    __except(EXCEPTION_EXECUTE_HANDLER){return -2;}
}
static void HealingTraceBegin(){
    sHealingTraceActive=sHealingTraceSessions<4;sHealingTraceCount=0;
    if(sHealingTraceActive)++sHealingTraceSessions;
}
static void HealingTraceWrite(HealingTraceRow row,void* player){
    if(!sHealingTraceActive||sHealingTraceCount>=2048)return;
    row.frame=G->frame_no;row.value[0]=HealingTraceHealth(player);
    sHealingTraceRows[sHealingTraceCount++]=row;
}
static void HealingTraceEvent(unsigned event,void* player){
    HealingTraceRow row={};row.event=event;HealingTraceWrite(row,player);
}
static void HealingTraceEnd(){
    if(!sHealingTraceActive)return;sHealingTraceActive=false;
    FILE* file=nullptr;
    if(fopen_s(&file,"VisualGestures/healing-trace.bin",sHealingTraceSessions==1?"wb":"ab")||!file)return;
    const unsigned header[4]={0x4845414c,sizeof(HealingTraceRow),sHealingTraceCount,sHealingTraceSessions};
    fwrite(header,sizeof(header),1,file);fwrite(sHealingTraceRows,sizeof(HealingTraceRow),sHealingTraceCount,file);fclose(file);
}
#endif
