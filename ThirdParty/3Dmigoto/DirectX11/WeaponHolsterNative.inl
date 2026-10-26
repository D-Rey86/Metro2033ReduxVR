// Opt-in prototype. Native equipment requests run on the existing input
// dispatcher; completed equipment state and rendering remain engine-owned.
static volatile LONG sWeaponHolsterPending=0;
static volatile LONG sWeaponHolsterOwned=0;
static volatile PVOID sWeaponHolsterEquipment=NULL;
static volatile LONG sWeaponHolsterTick=0;
static volatile LONG sWeaponHolsterCompleted=0;
static volatile LONG sWeaponFreePrimaryEmpty=0;
static volatile LONG sWeaponHolsterSavedKind=0xffff;
// The frame poll and native input dispatcher may run on different threads.
// Never observe or cancel a half-written request. Neither path waits on a lock.
static volatile LONG sWeaponHolsterBusy=0;
static WeaponHolster::Press sWeaponShoulderPress;
static WeaponHolster::EntryFeedback sWeaponShoulderFeedback;
static BYTE* sWeaponHolsterNativeBase=NULL;
typedef void*(*tWeaponPrimaryFallback)(void*,void*,int,int);
static tWeaponPrimaryFallback sWeaponPrimaryFallback=NULL;
typedef void(*tWeaponEquipmentCommit)(void*,int,BYTE,int,int,int,int,int);
static tWeaponEquipmentCommit sWeaponEquipmentCommit=NULL;
static bool WeaponHolsterSuppressFire(){return InterlockedCompareExchange(&sWeaponHolsterOwned,0,0)!=0;}

static void ResetWeaponHolster(){
    InterlockedExchange(&sWeaponHolsterOwned,0);
    InterlockedExchange(&sWeaponHolsterPending,0);
    InterlockedExchange(&sWeaponHolsterCompleted,0);
    InterlockedExchange(&sWeaponFreePrimaryEmpty,0);
    InterlockedExchangePointer(&sWeaponHolsterEquipment,NULL);
    InterlockedExchange(&sWeaponHolsterSavedKind,0xffff);
}
struct WeaponNativeSnapshot {
    void* equipment;
    WORD kind,pendingKind;
    BYTE state,pendingState;
    bool quiet;
};
static bool ReadWeaponNative(void* player,WeaponNativeSnapshot* out){
    if(!player||!out)return false;
    __try {
        BYTE* base=sWeaponHolsterNativeBase;
        BYTE* e=*(BYTE**)((BYTE*)player+0xB70);
        void** vt=e?*(void***)e:NULL;
#if defined(METRO_NEXTGEN_EXPERIMENTAL)
        const bool nextGen=NativeGameBuild::ExperimentalNextGen();
        if(nextGen){
            if(!base||!vt||vt[0x48/8]!=base+0x4E5B00||vt[0xC8/8]!=base+0x4E3B80
                ||vt[0x230/8]!=base+0x4EC070||*(DWORD*)(e+0xE8)!=1)return false;
        }else
#endif
        if(!base||!vt||vt[0x48/8]!=base+0x4F8D30||vt[0xC8/8]!=base+0x4F70D0
            ||vt[0x230/8]!=base+0x4FE470||*(DWORD*)(e+0xE8)!=1)return false;
        const WORD slot=*(WORD*)(e+0x6A0);
        if(slot<1||slot>3)return false;
        const BYTE* record=e+0x100+(slot-1)*0x1E0;
        WeaponNativeSnapshot next={e,*(WORD*)record,*(WORD*)(e+0x6B0),record[2],e[0x6B2],true};
        // Authored inventory restrictions take precedence, including towns.
        next.quiet=*(WORD*)((BYTE*)player+0x15D2)==0&&*(LONG*)((BYTE*)player+0x15DC)==0
            &&*(WORD*)(record+0x12)==0&&*(WORD*)(e+0x6C2)==0&&*(void**)(e+0x6E0)==NULL;
#if defined(METRO_NEXTGEN_EXPERIMENTAL)
        if(nextGen){int mode=-1,previous=-1;
            next.quiet=next.quiet&&ReadNativeMenuMode(&mode,&previous)&&mode==0;
        }else
#endif
        {
            BYTE* manager=*(BYTE**)(base+0xD01E50);
            BYTE* menu=manager?*(BYTE**)(manager+8):NULL;
            next.quiet=next.quiet&&menu&&*(DWORD*)(menu+0x128)==0;
        }
        for(unsigned i=0x1A;i<=0x21;++i)
            if(i==0x1A?(record[i]!=0xFF||e[0x6B0+i]!=0xFF):(record[i]!=0||e[0x6B0+i]!=0))next.quiet=false;
        if(e!=*(BYTE**)((BYTE*)player+0xB70)||slot!=*(WORD*)(e+0x6A0))return false;
        *out=next;return true;
    }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
static void* HookedWeaponPrimaryFallback(void* equipment,void* record,int flags,int alternate){
    // The only direct caller is the native request normalizer. Allow it to
    // resolve every ordinary request; suppress replacement solely for our
    // empty-primary request on the current player's equipment.
    void* result=sWeaponPrimaryFallback(equipment,record,flags,alternate);
    if(WeaponHolsterSuppressFire()&&equipment==InterlockedCompareExchangePointer(&sWeaponHolsterEquipment,NULL,NULL)
        &&(DWORD)(GetTickCount()-(DWORD)InterlockedCompareExchange(&sWeaponHolsterTick,0,0))<250){
        __try {
            const BYTE* r=(const BYTE*)record;
            const BYTE type=result?*((const BYTE*)result+0xAA):0xFF;
            if(r&&WeaponHolster::EmptyPrimary(*(WORD*)r,r[2])&&(type==1||type==2||type==16))return NULL;
        }__except(EXCEPTION_EXECUTE_HANDLER){}
    }
    return result;
}
static void InstallWeaponHolsterNative(){
    static bool attempted=false;
    if(attempted)return;
    BYTE* base=(BYTE*)GetModuleHandleA(NULL);
    if(!base)return;
    sWeaponHolsterNativeBase=base;
#if defined(METRO_NEXTGEN_EXPERIMENTAL)
    if(NativeGameBuild::ExperimentalNextGen()){
        // Traced request normalizer +4EB786 is the sole direct fallback caller.
        // The measured commit retains the native ready/permission guards and
        // dispatches the unchanged pending record through equipment slot230.
        attempted=true;
        static const BYTE pick[]={0x40,0x53,0x57,0x41,0x54,0x41,0x55,0x48,0x83,0xEC,0x28,0x48,0x8B,0x81,0xE0,0x06,0,0};
        static const BYTE commit[]={0x48,0x89,0x5C,0x24,0x08,0x48,0x89,0x6C,0x24,0x10,0x48,0x89,0x74,0x24,0x18};
        if(memcmp(base+0x4E4E90,pick,sizeof(pick))||memcmp(base+0x4F5AB0,commit,sizeof(commit)))return;
        SIZE_T id=0;
        const DWORD error=cHookMgr.Hook(&id,(LPVOID*)&sWeaponPrimaryFallback,base+0x4E4E90,HookedWeaponPrimaryFallback);
        if(!error&&sWeaponPrimaryFallback)sWeaponEquipmentCommit=(tWeaponEquipmentCommit)(base+0x4F5AB0);
        LogInfo("VRPose NextGen weapon holster: native request adapter ready=%u error=%u\n",sWeaponEquipmentCommit?1u:0u,(unsigned)error);
        return;
    }
#endif
    static const BYTE pick[]={0x44,0x89,0x44,0x24,0x18,0x53,0x57,0x41,0x55,0x48,0x83,0xEC,0x40};
    static const BYTE commit[]={0x48,0x89,0x5C,0x24,0x08,0x48,0x89,0x6C,0x24,0x10,0x48,0x89,0x74,0x24,0x18};
    if(memcmp(base+0x4F82F0,pick,sizeof(pick))||memcmp(base+0x502E00,commit,sizeof(commit)))return;
    attempted=true;SIZE_T id=0;
    const DWORD error=cHookMgr.Hook(&id,(LPVOID*)&sWeaponPrimaryFallback,base+0x4F82F0,HookedWeaponPrimaryFallback);
    if(!error&&sWeaponPrimaryFallback)sWeaponEquipmentCommit=(tWeaponEquipmentCommit)(base+0x502E00);
    LogInfo("VRPose weapon holster: native request adapter ready=%u error=%u\n",sWeaponEquipmentCommit?1u:0u,(unsigned)error);
}
static void DispatchWeaponHolsterLocked(){
    if(!InterlockedExchange(&sWeaponHolsterPending,0)||!sWeaponEquipmentCommit)return;
    if(VRMenu::IsOpen()||IsPauseMenuExpected()||IsNativeMainMenuActive()||IsJournalPresented())return;
    void* player=NULL;WeaponNativeSnapshot native={};
    if(!ResolveCameraPlayer(&player)||!ReadWeaponNative(player,&native)||!native.quiet
        ||native.equipment!=InterlockedCompareExchangePointer(&sWeaponHolsterEquipment,NULL,NULL))return;
    const bool draw=WeaponHolsterSuppressFire();
    const unsigned savedKind=(unsigned)InterlockedCompareExchange(&sWeaponHolsterSavedKind,0,0);
    if(!WeaponHolster::ToggleAllowed(draw,savedKind,native.kind,native.state,native.pendingKind,native.pendingState))return;
    BYTE* e=(BYTE*)native.equipment;
    __try {
        InterlockedExchange(&sWeaponFreePrimaryEmpty,0);
        if(draw){
            InterlockedExchange(&sWeaponHolsterOwned,0);
            InterlockedExchange(&sWeaponHolsterCompleted,0);
            *(WORD*)(e+0x6B0)=(WORD)savedKind;e[0x6B2]=1;
        }else {
            InterlockedExchange(&sWeaponHolsterSavedKind,native.kind);
            InterlockedExchange(&sWeaponHolsterCompleted,0);
            InterlockedExchange(&sWeaponHolsterOwned,1);
            *(WORD*)(e+0x6B0)=0xFFFF;e[0x6B2]=0xFF;
        }
        // Same update entry/arguments used after native weapon selection.
        sWeaponEquipmentCommit(e,0,0xFF,1,0,1,0,0);
    }__except(EXCEPTION_EXECUTE_HANDLER){
        __try {*(WORD*)(e+0x6B0)=native.pendingKind;e[0x6B2]=native.pendingState;}
        __except(EXCEPTION_EXECUTE_HANDLER){}
        ResetWeaponHolster();
    }
}
static void DispatchWeaponHolster(){
    if(InterlockedCompareExchange(&sWeaponHolsterBusy,1,0))return;
    __try {DispatchWeaponHolsterLocked();}
    __finally {InterlockedExchange(&sWeaponHolsterBusy,0);}
}
static void UpdateWeaponShoulderLocked(bool haveRight,bool grip,bool blocked){
    InstallWeaponHolsterNative();
    EquipmentSnapshot pose={};void* player=NULL;WeaponNativeSnapshot native={};
    const bool context=!VRMenu::GetSettings().gamepadMode&&IsGameplayModeActive()&&!IsNativeMainMenuActive()
        &&!ScriptedHandPerformanceActive()
        &&ResolveCameraPlayer(&player)&&ReadWeaponNative(player,&native);
    if(!context){ResetWeaponHolster();sWeaponShoulderPress.Update(false,true,~0u,0,grip,{},{});
        sWeaponShoulderFeedback.Update(false,0);return;}
    if(native.equipment!=InterlockedCompareExchangePointer(&sWeaponHolsterEquipment,NULL,NULL)){
        ResetWeaponHolster();InterlockedExchangePointer(&sWeaponHolsterEquipment,native.equipment);
    }
    if(WeaponHolsterSuppressFire()){
        if(WeaponHolster::EmptyPrimary(native.kind,native.state))InterlockedExchange(&sWeaponHolsterCompleted,1);
        // A native selection, refusal, or authored restoration wins even if
        // the empty state was never reached. This also releases fire ownership
        // after the fallback lease expires during a long frame stall.
        else if(WeaponHolster::PrimaryWeapon(native.kind)&&native.state==1
            &&native.pendingKind==native.kind&&native.pendingState==1){
            ResetWeaponHolster();InterlockedExchangePointer(&sWeaponHolsterEquipment,native.equipment);
        }
    }
    InterlockedExchange(&sWeaponFreePrimaryEmpty,
        WeaponHolster::FreeHandPrimary(native.kind,native.state,native.pendingKind,native.pendingState,native.quiet)?1:0);
    const DWORD now=GetTickCount();InterlockedExchange(&sWeaponHolsterTick,(LONG)now);
    const bool poseValid=haveRight&&GetEquipmentSnapshot(pose)&&pose.rightValid&&pose.body.valid;
    const auto p=pose.body.ToLocal({pose.right[3],pose.right[7],pose.right[11]});
    const bool unavailable=blocked||!native.quiet||!sWeaponEquipmentCommit||IsPauseMenuExpected()||IsJournalPresented();
    if(sWeaponShoulderPress.Update(poseValid,unavailable,sHealingInputRightIndex,pose.body.epoch,grip,p,{}))
        InterlockedCompareExchange(&sWeaponHolsterPending,1,0);
    const bool feedbackReady=sVRSystem&&poseValid&&!unavailable
        &&sHealingInputRightIndex<vr::k_unMaxTrackedDeviceCount
        &&sWeaponShoulderPress.Ready(p,{})
        &&!InterlockedCompareExchange(&sWeaponHolsterPending,0,0)
        &&WeaponHolster::ToggleAllowed(WeaponHolsterSuppressFire(),
            (unsigned)InterlockedCompareExchange(&sWeaponHolsterSavedKind,0,0),
            native.kind,native.state,native.pendingKind,native.pendingState);
    if(sWeaponShoulderFeedback.Update(feedbackReady,now))
        sVRSystem->TriggerHapticPulse(sHealingInputRightIndex,0,1800);
}
static void UpdateWeaponShoulder(bool haveRight,bool grip,bool blocked){
    if(InterlockedCompareExchange(&sWeaponHolsterBusy,1,0))return;
    __try {UpdateWeaponShoulderLocked(haveRight,grip,blocked);}
    __finally {InterlockedExchange(&sWeaponHolsterBusy,0);}
}
#if defined(METRO_SHARED_BODY_GRAB)
// The broad mask-removal head sphere overlaps the requested head/shoulder
// draw area. Reserve that area while we own the holster; retained ownership and
// measured filter contact still take priority in the shared router.
// Only atomic ownership is read here: the press state remains behind its
// existing busy gate. An unarmed repeat in this area must not remove the mask.
static bool WeaponShoulderDrawAreaOwned(const EquipmentSnapshot& snapshot){
    const WeaponHolster::Shoulder shoulder;
    return WeaponHolsterSuppressFire()
        &&WeaponHolster::PrimaryWeapon((unsigned)InterlockedCompareExchange(&sWeaponHolsterSavedKind,0,0))
        &&shoulder.Contains(snapshot.body.ToLocal(
            {snapshot.right[3],snapshot.right[7],snapshot.right[11]}),shoulder.radius);
}
#endif
