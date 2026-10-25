// Exact Next-Gen normal-firearm seam. No legacy installer/resolver is enabled.
static SRWLOCK sNextGenAimLock=SRWLOCK_INIT;
struct NextGenAimSnapshot {
    unsigned frame=~0u;uint64_t epoch=0;float forward[3]={},right[3]={},translation[3]={};
    float worldContact[12]={};const void* weaponReference=nullptr;bool contact=false;
};
static NextGenAimSnapshot sNextGenAim;
void NoteNextGenWeaponMounted(bool mounted,uint64_t epoch,const float *affine) {
    NextGenAimSnapshot next;
    float head[12];
    if(mounted && affine && G->vrStereoParamsValid) {
        NativeVisualReplay::MountMultiply(G->vrViewCorrection3x4,affine,head);
        if(NextGenWeaponAim::RenderedBasis(head,G->vrCachedView3x4,next.forward,next.right)
            && NextGenWeaponAim::RenderedTranslation(G->vrCachedView3x4,G->vrViewCorrection3x4,
                G->vrEyeOffsetView[0],next.translation)) {
            next.frame=G->frame_no;next.epoch=epoch;
            next.contact=GetNextGenWorldWeaponContact(next.frame,epoch,next.worldContact,&next.weaponReference);
        }
    }
    AcquireSRWLockExclusive(&sNextGenAimLock);sNextGenAim=next;ReleaseSRWLockExclusive(&sNextGenAimLock);
}
static bool NextGenAimForShot(NextGenAimSnapshot& snapshot) {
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
    return true;
}
static bool NextGenShotWeapon(const void* reference,const void* anchor){
    if(!reference||!anchor)return false;
    __try{return *static_cast<const void*const*>(reference)==anchor;}
    __except(EXCEPTION_EXECUTE_HANDLER){return false;}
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
    __declspec(align(16)) float forwardVR[4]={},rightVR[4]={},originVR[4]={};
    NextGenAimSnapshot snapshot;
    if (direction && right && origin && NativeVisualReplay::MountFinite(origin,3)
        &&NextGenLocalShot(player)&&NextGenAimForShot(snapshot)
        &&(!snapshot.contact||NextGenShotWeapon(weapon,snapshot.weaponReference))) {
        // Preserve the native firearm/pellet offset and homogeneous lanes.
        // Add the matching render's central-camera translation, then its
        // admitted world contact, as in Legacy. Native spread, effects,
        // collision and damage keep ownership.
        std::memcpy(originVR,origin,sizeof(originVR));
        for(unsigned i=0;i<3;++i)originVR[i]+=snapshot.translation[i];
        if(NativeVisualReplay::MountFinite(originVR,3)
            &&(!snapshot.contact||NextGenWeaponAim::ContactOrigin(originVR,snapshot.worldContact,originVR))) {
            std::memcpy(forwardVR,snapshot.forward,12);std::memcpy(rightVR,snapshot.right,12);
            forwardVR[3]=direction[3]; rightVR[3]=right[3];
            origin=originVR;direction=forwardVR;right=rightVR;
        }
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
