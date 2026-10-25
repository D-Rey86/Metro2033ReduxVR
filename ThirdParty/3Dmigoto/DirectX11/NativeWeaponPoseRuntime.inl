// Source data is copied from an admitted, unmodified native hand draw. Neither
// startup controller orientation nor a frame-end GPU map defines this mount.
static SRWLOCK sNativeWeaponPalmLock=SRWLOCK_INIT;
static SRWLOCK sNativeWeaponAffineLock=SRWLOCK_INIT;
static float sNativeWeaponPalm[12];
static float sNativeWeaponHandBounds[6];static bool sNativeWeaponHandBoundsValid=false;
static unsigned sNativeWeaponPalmFrame=~0u;
static unsigned long long sNativeWeaponPalmGeneration=0;
static unsigned sNativeWeaponAffineFrame=~0u,sNativeWeaponAffineRevision=~0u;
static unsigned sNativeWeaponAffineSourceFrame=~0u;
static unsigned long long sNativeWeaponAffineGeneration=0;
static float sNativeWeaponAffine[12];
static bool sNativeWeaponAffineValid=false;

static bool SharedWeaponAdjustmentAllowed() {
    return G->vrCachedViewValid&&!VRMenu::GetSettings().gamepadMode
        &&!IsChargerVisualActive()&&!IsJournalPresented()&&!IsNativePrimaryEmptyForFreeHand()
        &&!ScriptedHandPerformanceActive();
}
static bool NativeWeaponPalmAllowed() {
    return SharedWeaponAdjustmentAllowed()&&!VRMenu::GetSettings().leftHandedMode;
}
static bool ReadWeaponGraspPose(bool left,float out[12]) {
    // Hand calibration is defined only in HandModel space. If the driver has
    // no palm, use its actual named grasp origin without reinterpreting that
    // calibration in another space. All alternatives reuse the pose cache.
    return GetControllerHandModelPoseHeadRelative(left,out)
        ||GetControllerAttachmentPoseHeadRelative(left,ControllerGripPose::Space::OpenXRGrip,out)
        ||GetControllerAttachmentPoseHeadRelative(left,ControllerGripPose::Space::HandGrip,out);
}
static bool ReadWeaponBarrelPose(float out[12],bool left=false) {
    float grip[12],aim[12];
    if(!GetControllerAttachmentPoseHeadRelative(left,ControllerGripPose::Space::Aim,aim)
        ||!ReadWeaponGraspPose(left,grip))return false;
    return ControllerWeaponMount::AtGripPoint(aim,grip,out);
}
#if defined(METRO_NEXTGEN_EXPERIMENTAL)
static bool TryNextGenWeaponSupportContact(bool& inside) {
    float barrel[12],adjusted[12],left[12],affine[12];
    const auto offset=SharedWeaponOffset();
    const float palm[12]={1,0,0,0,0,1,0,0,0,0,1,0};
    if(!ReadWeaponBarrelPose(barrel)||!ReadWeaponGraspPose(true,left)
        ||!offset.Apply(barrel,adjusted)
        ||!ControllerWeaponMount::FromBarrelPose(adjusted,palm,nullptr,1.f,1.f,affine))return false;
    const float point[3]={left[3],left[7],-left[11]};
    return ControllerWeaponMount::SupportContains(affine,palm,point,1.f,inside);
}
bool GetNextGenControllerWeaponAffine(const float nativePalm[12], float out[12], uint64_t *epoch) {
    // This first NextGen route preserves native animation and only moves its
    // complete assembly. Do not call unported equipment/collision functions or
    // publish the legacy shot/effects affine from this rendering-only stage.
    using namespace CameraCreditAdapter;
    if (epoch) *epoch = 0;
    if (!NativeGameBuild::ExperimentalNextGen() || !nativePalm || !out || !epoch
        || !G->vrCachedViewValid || !IsGameplayModeActive() || IsNativeMainMenuCached()
        || IsStartupIntro() || VRMenu::IsOpen() || IsPauseMenuExpected()
        || VRMenu::GetSettings().gamepadMode || VRMenu::GetSettings().leftHandedMode
        || !InterlockedCompareExchange(&ready,0,0) || !NativeStateFollowSelected()
        || InterlockedCompareExchange(&sUpstreamCameraYieldingToScript,0,0)
        || !current.valid || !current.identified || current.epoch != uint64_t(Epoch())) return false;
    *epoch = current.epoch;
    float barrel[12], adjusted[12];
    const auto offset = SharedWeaponOffset();
    if (!ReadWeaponBarrelPose(barrel) || !offset.Apply(barrel,adjusted)
        || !ControllerWeaponMount::FromBarrelPose(adjusted,nativePalm,nullptr,
            GetTrackingWorldScale(),1.f,out)) return false;
    return true;
}
#endif
void NoteNativeWeaponPalm(const float nativeViewPalm[12],unsigned long long generation,const float* bounds) {
    if(!generation||!nativeViewPalm||!NativeWeaponPalmAllowed()
        ||!ControllerGripPose::Orthogonal(nativeViewPalm,true))return;
    AcquireSRWLockExclusive(&sNativeWeaponPalmLock);
    memcpy(sNativeWeaponPalm,nativeViewPalm,sizeof(sNativeWeaponPalm));
    sNativeWeaponPalmFrame=G->frame_no;sNativeWeaponPalmGeneration=generation;
    sNativeWeaponHandBoundsValid=bounds&&NativeVisualReplay::MountFinite(bounds,6);
    if(sNativeWeaponHandBoundsValid)memcpy(sNativeWeaponHandBounds,bounds,sizeof(sNativeWeaponHandBounds));
    ReleaseSRWLockExclusive(&sNativeWeaponPalmLock);
}
bool GetControllerWeaponAffine(float out[12],float meshScale) {
    if(!out||!std::isfinite(meshScale)||meshScale<=0||!NativeWeaponPalmAllowed())return false;
    float source[12],handBounds[6];bool handBoundsValid;unsigned sourceFrame;unsigned long long generation;
    AcquireSRWLockShared(&sNativeWeaponPalmLock);
    sourceFrame=sNativeWeaponPalmFrame;generation=sNativeWeaponPalmGeneration;memcpy(source,sNativeWeaponPalm,sizeof(source));
    handBoundsValid=sNativeWeaponHandBoundsValid;memcpy(handBounds,sNativeWeaponHandBounds,sizeof(handBounds));
    ReleaseSRWLockShared(&sNativeWeaponPalmLock);
    // Shots can be produced before the next native hand draw. The immediately
    // preceding reference is usable for that phase only; absent draws expire.
    if(sourceFrame==~0u||sourceFrame>G->frame_no||G->frame_no-sourceFrame>1)return false;
    unsigned revision=0;const auto offset=SharedWeaponOffset(&revision);
    EnsureWeaponDeltasForFrame();
    AcquireSRWLockExclusive(&sNativeWeaponAffineLock);
    if(sNativeWeaponAffineFrame!=G->frame_no||sNativeWeaponAffineRevision!=revision
        ||sNativeWeaponAffineSourceFrame!=sourceFrame||sNativeWeaponAffineGeneration!=generation){
        sNativeWeaponAffineFrame=G->frame_no;sNativeWeaponAffineRevision=revision;
        sNativeWeaponAffineSourceFrame=sourceFrame;sNativeWeaponAffineGeneration=generation;
        sNativeWeaponAffineValid=false;
        float barrel[12],adjusted[12],support[9];
        if(ReadWeaponBarrelPose(barrel)&&offset.Apply(barrel,adjusted)){
            // Keep the geometry-gated support constraint, cancelling the full
            // legacy base rather than assuming its rounded matrix is unitary.
            if(ControllerWeaponMount::SupportRotationDelta(sTwoHandActive&&sCachedRotValid,
                sCachedRot,sCachedOneHandRot,support))
                sNativeWeaponAffineValid=ControllerWeaponMount::FromBarrelPose(adjusted,source,support,
                    GetTrackingWorldScale(),1.f,sNativeWeaponAffine);
            if(sNativeWeaponAffineValid)ConstrainWorldWeaponAffine(sNativeWeaponAffine,source,generation,handBoundsValid?handBounds:nullptr);
        }
    }
    const bool valid=sNativeWeaponAffineValid;
    if(valid)memcpy(out,sNativeWeaponAffine,sizeof(sNativeWeaponAffine));
    ReleaseSRWLockExclusive(&sNativeWeaponAffineLock);
    if(!valid)return false;
    // Scale around the anatomical palm, retaining its exact position.
    if(meshScale!=1.f)for(unsigned r=0;r<3;++r){
        const float anchor=out[r*4]*source[3]+out[r*4+1]*source[7]+out[r*4+2]*source[11]+out[r*4+3];
        for(unsigned c=0;c<3;++c)out[r*4+c]*=meshScale;
        out[r*4+3]=anchor-out[r*4]*source[3]-out[r*4+1]*source[7]-out[r*4+2]*source[11];
    }
    return true;
}
static bool TryNativeWeaponSupportContact(bool& inside) {
    float palm[12],affine[12],source[12];
    if(!ReadWeaponGraspPose(true,palm)||!GetControllerWeaponAffine(affine,1.f))return false;
    AcquireSRWLockShared(&sNativeWeaponAffineLock);
    AcquireSRWLockShared(&sNativeWeaponPalmLock);
    const bool current=sNativeWeaponAffineValid&&sNativeWeaponAffineFrame==G->frame_no
        &&sNativeWeaponAffineSourceFrame==sNativeWeaponPalmFrame
        &&sNativeWeaponAffineGeneration==sNativeWeaponPalmGeneration;
    memcpy(source,sNativeWeaponPalm,sizeof(source));
    ReleaseSRWLockShared(&sNativeWeaponPalmLock);
    ReleaseSRWLockShared(&sNativeWeaponAffineLock);
    if(!current)return false;
    const float units=GetTrackingWorldScale();
    const float point[3]={units*palm[3],units*palm[7],-units*palm[11]};
    return ControllerWeaponMount::SupportContains(affine,source,point,units,inside);
}
bool GetSharedWeaponLegacyCorrection(float out[12]) {
    if(!out||!SharedWeaponAdjustmentAllowed())return false;
    const auto offset=SharedWeaponOffset();bool edited=false;
    for(unsigned i=0;i<3;++i)edited=edited||offset.position[i]!=0||offset.rotation[i]!=0;
    if(!edited||!out)return false;
    float barrel[12];
    // The common file is aim-local on every route, including legacy base
    // placement and the left-handed compatibility path. Missing aim metadata
    // must not reinterpret it in palm axes or guessed raw-controller axes.
    return ReadWeaponBarrelPose(barrel,VRMenu::GetSettings().leftHandedMode)
        &&ControllerWeaponMount::LocalCorrection(barrel,offset,GetTrackingWorldScale(),out);
}
