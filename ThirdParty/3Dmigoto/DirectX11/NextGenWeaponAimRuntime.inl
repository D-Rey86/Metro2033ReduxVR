// Exact Next-Gen normal-firearm seam. No legacy installer/resolver is enabled.
static SRWLOCK sNextGenAimLock=SRWLOCK_INIT;
struct NextGenAimSnapshot {unsigned frame=~0u;uint64_t epoch=0;float forward[3]={},right[3]={};};
static NextGenAimSnapshot sNextGenAim;
void NoteNextGenWeaponMounted(bool mounted,uint64_t epoch,const float *affine) {
    NextGenAimSnapshot next;
    float head[12];
    if(mounted && affine) {
        NativeVisualReplay::MountMultiply(G->vrViewCorrection3x4,affine,head);
        if(NextGenWeaponAim::RenderedBasis(head,G->vrCachedView3x4,next.forward,next.right)) {
            next.frame=G->frame_no;next.epoch=epoch;
        }
    }
    AcquireSRWLockExclusive(&sNextGenAimLock);sNextGenAim=next;ReleaseSRWLockExclusive(&sNextGenAimLock);
}
static bool NextGenAimBasis(float forward[3],float right[3]) {
    NextGenAimSnapshot snapshot;
    AcquireSRWLockShared(&sNextGenAimLock);snapshot=sNextGenAim;ReleaseSRWLockShared(&sNextGenAimLock);
    if (!NativeGameBuild::ExperimentalNextGen() || !G->vrCachedViewValid
        || snapshot.frame>G->frame_no || G->frame_no-snapshot.frame>1
        || !snapshot.epoch || snapshot.epoch!=uint64_t(CameraCreditAdapter::Epoch())
        || !IsGameplayModeActive() || IsNativeMainMenuCached() || IsStartupIntro()
        || VRMenu::IsOpen() || IsPauseMenuExpected() || !NativeStateFollowSelected()
        || VRMenu::GetSettings().gamepadMode || VRMenu::GetSettings().leftHandedMode
        || InterlockedCompareExchange(&sUpstreamCameraYieldingToScript,0,0)) return false;
    // Validate current cached tracking, but consume the completed render's
    // matching camera/aim snapshot. Mixing a newer head sample with an older
    // view introduces a head-velocity-dependent steering error.
    float tracked[12];if(!ReadWeaponBarrelPose(tracked))return false;
    std::memcpy(forward,snapshot.forward,12);std::memcpy(right,snapshot.right,12);return true;
}
static bool NextGenLocalShot(const void *reference) {
    void *player=nullptr;
    if (!reference || !NativeGameBuild::ResolveExperimentalCameraPlayer(&player)) return false;
    __try {
        const auto anchor=*static_cast<const BYTE *const *>(reference);
        const auto target=anchor?*reinterpret_cast<const BYTE *const *>(anchor):nullptr;
        return target && target-0xA0==player;
    } __except(EXCEPTION_EXECUTE_HANDLER) {return false;}
}
// STATIC + LIVE: twelve arguments. Float spread is argument five; weak player
// and weapon references are arguments eight/nine. The native function builds
// an orthonormal spread basis, draws native random samples, then calls 279250.
typedef void (__fastcall *NextGenSpreadFn)(void *,const float *,const float *,const float *,
    float,void *,void *,void *,void *,unsigned,unsigned,unsigned);
static NextGenSpreadFn sNextGenSpread=nullptr;
static void __fastcall NextGenSpread(void *handler,const float *origin,const float *direction,
    const float *right,float spread,void *parameters,void *modifier,void *player,
    void *weapon,unsigned a10,unsigned a11,unsigned a12) {
    __declspec(align(16)) float forwardVR[4]={},rightVR[4]={};
    if (direction && right && NextGenLocalShot(player)
        && NextGenAimBasis(forwardVR,rightVR)) {
        // Preserve native homogeneous lanes and every origin/dispersion/owner
        // argument. Never relocate a hit, invoke damage, or rewrite NPC rays.
        forwardVR[3]=direction[3]; rightVR[3]=right[3];
        direction=forwardVR;right=rightVR;
    }
    sNextGenSpread(handler,origin,direction,right,spread,parameters,modifier,player,weapon,a10,a11,a12);
}
static void InstallNextGenWeaponAim() {
    static bool tried=false;
    if (tried || !NativeGameBuild::ExperimentalNextGen()) return;
    tried=true;
    const auto base=reinterpret_cast<const BYTE *>(GetModuleHandleW(nullptr));
    const BYTE signature[]={0x48,0x8B,0xC4,0x48,0x89,0x58,0x10,0x55,0x56,0x57,0x48,0x81,0xEC,0xC0,0,0,0};
    if (memcmp(base+0x278F40,signature,sizeof(signature))) return;
    SIZE_T id=0;
    const DWORD error=cHookMgr.Hook(&id,reinterpret_cast<LPVOID *>(&sNextGenSpread),
        const_cast<BYTE *>(base+0x278F40),NextGenSpread);
    LogInfo("VRPose NextGen: native spread aim %s (err=0x%x)\n",!error&&sNextGenSpread?"installed":"unavailable",error);
}
