// Private diagnostic only. One request, at most 64 records, 15-second exception
// window. Writes occur at action boundaries, never in an idle/render-frame loop.
static HANDLE sHealingCrashFile=INVALID_HANDLE_VALUE;
static volatile LONG sHealingCrashCount=0,sHealingCrashFault=0;
static ULONGLONG sHealingCrashUntil=0;
struct HealingCrashRecord {
    unsigned magic,size,event,thread;
    unsigned long long tick,a,b,c;
};
static void HealingCrashMark(unsigned event,unsigned long long a=0,
    unsigned long long b=0,unsigned long long c=0)
{
    if(sHealingCrashFile==INVALID_HANDLE_VALUE||InterlockedIncrement(&sHealingCrashCount)>64)return;
    HealingCrashRecord row={0x48435231,sizeof(row),event,GetCurrentThreadId(),GetTickCount64(),a,b,c};
    DWORD written=0;WriteFile(sHealingCrashFile,&row,sizeof(row),&written,nullptr);
    FlushFileBuffers(sHealingCrashFile);
}
static LONG CALLBACK HealingCrashException(EXCEPTION_POINTERS* info)
{
    if(!info||!info->ExceptionRecord||!info->ContextRecord||!sHealingCrashUntil
        ||GetTickCount64()>sHealingCrashUntil)return EXCEPTION_CONTINUE_SEARCH;
    const DWORD code=info->ExceptionRecord->ExceptionCode;
    if(code!=EXCEPTION_ACCESS_VIOLATION&&code!=EXCEPTION_ILLEGAL_INSTRUCTION
        &&code!=EXCEPTION_STACK_OVERFLOW&&code!=EXCEPTION_INT_DIVIDE_BY_ZERO
        &&code!=0xC0000409&&code!=0x40000015)return EXCEPTION_CONTINUE_SEARCH;
    if(InterlockedCompareExchange(&sHealingCrashFault,1,0))return EXCEPTION_CONTINUE_SEARCH;
    HealingCrashMark(100,code,info->ContextRecord->Rip,info->ContextRecord->Rsp);
    HealingCrashMark(101,info->ContextRecord->Rcx,info->ContextRecord->Rdx,info->ContextRecord->R8);
    HealingCrashMark(102,info->ContextRecord->R9,info->ContextRecord->Rax,info->ContextRecord->Rbx);
    if(info->ExceptionRecord->NumberParameters>=2)
        HealingCrashMark(103,info->ExceptionRecord->ExceptionInformation[0],info->ExceptionRecord->ExceptionInformation[1]);
    HealingCrashMark(104,info->ContextRecord->Rsi,info->ContextRecord->Rdi,info->ContextRecord->R15);
    // At the observed loader fault RBX is its incoming filename pointer.
    if(info->ContextRecord->Rip==(DWORD64)sHealingNativeBase+0x86D2BF){
        __try {
            unsigned long long path[33]={};char* out=(char*)path;
            const char* in=(const char*)info->ContextRecord->Rbx;
            for(unsigned i=0;i<260&&in[i];++i)out[i]=in[i];
            for(unsigned i=0;i<11;++i)HealingCrashMark(200+i,path[i*3],path[i*3+1],path[i*3+2]);
        } __except(EXCEPTION_EXECUTE_HANDLER){}
    }
    // Use Windows unwind metadata to retain call provenance instead of guessing
    // which stack words are return addresses. Never alter the exception/context.
    CONTEXT context=*info->ContextRecord;
    __try {
        for(unsigned i=0;i<16&&context.Rip;++i){
            HealingCrashMark(110+i,context.Rip,context.Rsp);
            DWORD64 imageBase=0;auto function=RtlLookupFunctionEntry(context.Rip,&imageBase,nullptr);
            if(function){
                PVOID data=nullptr;DWORD64 establisher=0;
                RtlVirtualUnwind(UNW_FLAG_NHANDLER,imageBase,context.Rip,function,&context,&data,&establisher,nullptr);
            }else{context.Rip=*(DWORD64*)context.Rsp;context.Rsp+=8;}
        }
    } __except(EXCEPTION_EXECUTE_HANDLER){}
    return EXCEPTION_CONTINUE_SEARCH;
}
static void HealingCrashBegin(void* player,unsigned bits)
{
    static bool attempted=false;if(attempted)return;attempted=true;
    char name[MAX_PATH];sprintf_s(name,"VisualGestures/healing-crash-%lu.bin",GetCurrentProcessId());
    sHealingCrashFile=CreateFileA(name,GENERIC_WRITE,FILE_SHARE_READ,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL|FILE_FLAG_WRITE_THROUGH,nullptr);
    if(sHealingCrashFile==INVALID_HANDLE_VALUE)return;
    sHealingCrashUntil=GetTickCount64()+15000;
    HealingCrashMark(1,(unsigned long long)sHealingNativeBase,(unsigned long long)GetModuleHandleA("d3d11.dll"),GetCurrentProcessId());
    HealingCrashMark(2,(unsigned long long)player,bits);
    HealingCrashMark(3,(unsigned long long)AddVectoredExceptionHandler(1,HealingCrashException));
}
