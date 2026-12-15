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
static bool sNativeWeaponAffineOriginal=false;

static bool SharedWeaponAdjustmentAllowed() {
    return G->vrCachedViewValid&&!VRMenu::GetSettings().gamepadMode
        &&!IsChargerVisualActive()&&!IsJournalPresented()&&!IsNativePrimaryEmptyForFreeHand()
        &&!ScriptedHandPerformanceActive();
}
static bool NativeWeaponPalmAllowed() {
    return SharedWeaponAdjustmentAllowed();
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
static SRWLOCK sCalibrationWeaponLock=SRWLOCK_INIT;
static float sCalibrationWeaponInTracking[12];
static std::atomic<unsigned> sCalibrationWeaponOrigin{~0u};
static std::atomic<bool> sCalibrationWeaponLocked{false};
enum class FitSource { None, Weapon, Palm, OpeningWrist, Wrist };
static FitSource sFitSource=FitSource::None; // protected by sCalibrationWeaponLock
static std::atomic<unsigned> sWristFrame{~0u};
static std::atomic<bool> sOpeningWrist{false};
static FitSource SupportFitSource() {
    if(!sLastPolledPoseValid||ScriptedHandPerformanceActive()||WeaponSupportGripHeld()
        ||IsWorldGripActive(true)||HasTwoHandEquipmentCarry()||IsChargerVisualActive()
        ||IsJournalPresented()||VRMenu::GetSettings().gamepadMode)return FitSource::None;
    if(GripHandApplied(true))return FitSource::Palm;
    const auto frame=sWristFrame.load(std::memory_order_acquire);
    if(frame>G->frame_no||G->frame_no-frame>2)return FitSource::None;
    return sOpeningWrist.load(std::memory_order_relaxed)?FitSource::OpeningWrist:FitSource::Wrist;
}
static bool ReadWristController(float pose[12]) {
    float p[3],r[9];
    if(!GetLeftHandControllerRelativeToHead(p)||!GetLeftHandControllerRotationRelativeToHead(r))return false;
    for(unsigned i=0;i<3;++i){
        memcpy(pose+i*4,r+i*3,3*sizeof(float));
        pose[i*4+3]=p[i];
    }
    return ControllerGripPose::Rigid(pose);
}
// Same Z reflection as GetLeftHandControllerRotationRelativeToHead.
// Only the head-relative translation changes units.
static void ConvertWristSpace(float pose[12],float scale) {
    for(unsigned i:{2u,6u,8u,9u})pose[i]=-pose[i];
    pose[3]*=scale;pose[7]*=scale;pose[11]*=-scale;
}

bool CalibrationWeaponPoseLocked() {
    return sCalibrationWeaponLocked.load(std::memory_order_acquire)
        && sLastPolledPoseValid && sCalibrationWeaponOrigin.load(std::memory_order_relaxed)==GetControllerRecenterGeneration();
}
static bool ReadCalibrationHead(float out[12]) {
    AcquireSRWLockShared(&sGripPoseLock);
    const auto head=sGripPoseHead;
    const bool valid=sGripPoseHeadValid;
    ReleaseSRWLockShared(&sGripPoseLock);
    if(!valid||!ControllerGripPose::Rigid(&head.m[0][0]))return false;
    memcpy(out,head.m,sizeof(head.m));
    return true;
}
void ClearCalibrationWeaponPose() {
    AcquireSRWLockExclusive(&sCalibrationWeaponLock);
    sCalibrationWeaponLocked.store(false,std::memory_order_release);
    ReleaseSRWLockExclusive(&sCalibrationWeaponLock);
}
bool CanCalibrateWeaponPose() {
    float pose[12];
    return sLastPolledPoseValid&&NativeWeaponPalmAllowed()
        &&IsWeaponBodyRecentlySeen(2)&&ReadWeaponBarrelPose(pose);
}
bool LockCalibrationWeaponPose(bool support) {
    float barrel[12],adjusted[12],head[12];
    const auto source=support?SupportFitSource():FitSource::Weapon;
    if(source==FitSource::None)return false;
    if(support){
        if(!ReadCalibrationHead(head))return false;
        if(source==FitSource::Palm){
            if(!GetControllerHandModelPoseHeadRelative(true,adjusted))return false;
        }else{
            if(!ReadWristController(adjusted))return false;
            ConvertWristSpace(adjusted,1.f/GetTrackingWorldScale());
        }
    }else if(!CanCalibrateWeaponPose()||!ReadWeaponBarrelPose(barrel)
        ||!ReadCalibrationHead(head)||!SharedWeaponOffset().Apply(barrel,adjusted))return false;
    AcquireSRWLockExclusive(&sCalibrationWeaponLock);
    sFitSource=source;
    NativeVisualReplay::MountMultiply(head,adjusted,sCalibrationWeaponInTracking);
    sCalibrationWeaponOrigin=GetControllerRecenterGeneration();
    sCalibrationWeaponLocked.store(true,std::memory_order_release);
    ReleaseSRWLockExclusive(&sCalibrationWeaponLock);
    return true;
}
static bool ReadLockedCalibrationWeapon(float adjusted[12],FitSource source=FitSource::Weapon) {
    if(!sCalibrationWeaponLocked.load(std::memory_order_relaxed))return false;
    AcquireSRWLockShared(&sCalibrationWeaponLock);
    float head[12],inverse[12];
    const bool valid=sFitSource==source&&CalibrationWeaponPoseLocked()
        &&ReadCalibrationHead(head)&&NativeVisualReplay::MountInverse(head,inverse);
    if(valid)NativeVisualReplay::MountMultiply(inverse,sCalibrationWeaponInTracking,adjusted);
    ReleaseSRWLockShared(&sCalibrationWeaponLock);
    return valid;
}
// Freeze only the displayed palm. Gameplay and the matching calculation must
// continue to receive the live controller pose.
bool GetSupportHandPreviewPose(float out[12]) {
    return ReadLockedCalibrationWeapon(out,FitSource::Palm)||GetControllerHandModelPoseHeadRelative(true,out);
}
void PreviewSupportWrist(bool opening,float position[3],float rotation[9]) {
    if(sWristFrame.load(std::memory_order_relaxed)!=G->frame_no){
        sOpeningWrist.store(opening,std::memory_order_relaxed);
        sWristFrame.store(G->frame_no,std::memory_order_release);
    }
    float frozen[12];
    if(!ReadLockedCalibrationWeapon(frozen,opening?FitSource::OpeningWrist:FitSource::Wrist))return;
    ConvertWristSpace(frozen,GetTrackingWorldScale());
    for(unsigned i=0;i<3;++i){
        memcpy(rotation+i*3,frozen+i*4,3*sizeof(float));
        position[i]=frozen[i*4+3];
    }
}
static bool SaveMatchedWrist(bool opening,float reference[12]) {
    float controller[12],p[3],r[3];
    if(!ReadWristController(controller))return false;
    ConvertWristSpace(reference,GetTrackingWorldScale());
    if(opening){
        GetPrologueLeftHandOffsetAdjust(p);
        GetPrologueLeftHandRotationAdjust(r);
    }else{
        GetLeftHandOffsetAdjust(p);
        GetLeftHandRotationAdjust(r);
    }
    if(!WristCalibration::Match(controller,reference,p,r))return false;
    const char* file=opening?"vr_prologue_left_hand_offset.txt":"vr_left_hand_offset.txt";
    const char* temp=opening?"vr_prologue_left_hand_offset.txt.tmp":"vr_left_hand_offset.txt.tmp";
    FILE* f=nullptr;
    if(fopen_s(&f,temp,"w")||!f)return false;
    const int written=std::fprintf(f,"%.9g %.9g %.9g %.9g %.9g %.9g\n",p[0],p[1],p[2],r[0],r[1],r[2]);
    if(std::fclose(f)!=0||written<=0||!MoveFileExA(temp,file,MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH))
        return false;
    memcpy(opening?sPrologueLeftHandAdjust:sLeftHandAdjust,p,sizeof(p));
    memcpy(opening?sPrologueLeftHandRotationAdjust:sLeftHandRotationAdjust,r,sizeof(r));
    ClearCalibrationWeaponPose();
    return true;
}
bool SaveMatchedWeaponPose(bool support) {
    float tracked[12],reference[12];
    SharedWeaponCalibration::Offset fit;
    const auto source=support?SupportFitSource():FitSource::Weapon;
    if(source==FitSource::None||!ReadLockedCalibrationWeapon(reference,source))return false;
    if(source==FitSource::OpeningWrist||source==FitSource::Wrist)
        return SaveMatchedWrist(source==FitSource::OpeningWrist,reference);
    if(support){
        if(!ReadControllerAttachmentPose(true,ControllerGripPose::Space::HandModel,tracked,true)
            ||!SharedWeaponCalibration::MatchPose(tracked,reference,fit))return false;
        LoadGripCalibration();
        const unsigned physical=PhysicalHandIsLeft(true)?0:1;
        AcquireSRWLockExclusive(&sGripCalibrationLock);
        const auto previous=sGripCalibration.preview[physical];
        sGripCalibration.preview[physical]=fit;
        ReleaseSRWLockExclusive(&sGripCalibrationLock);
        if(!SaveGripCalibration(true)){
            AcquireSRWLockExclusive(&sGripCalibrationLock);
            sGripCalibration.preview[physical]=previous;
            ReleaseSRWLockExclusive(&sGripCalibrationLock);
            return false;
        }
        ClearCalibrationWeaponPose();
        return true;
    }
    if(!ReadWeaponBarrelPose(tracked)||!SharedWeaponCalibration::MatchPose(tracked,reference,fit))return false;
    AcquireSRWLockExclusive(&sSharedWeaponCalibrationLock);
    const auto previous=sSharedWeaponCalibration.preview;
    sSharedWeaponCalibration.preview=fit;
    ++sSharedWeaponCalibrationRevision;
    ReleaseSRWLockExclusive(&sSharedWeaponCalibrationLock);
    if(!SaveSharedWeaponCalibration()){
        AcquireSRWLockExclusive(&sSharedWeaponCalibrationLock);
        sSharedWeaponCalibration.preview=previous;
        ++sSharedWeaponCalibrationRevision;
        ReleaseSRWLockExclusive(&sSharedWeaponCalibrationLock);
        return false;
    }
    ClearCalibrationWeaponPose();
    return true;
}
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
bool GetControllerWeaponAffine(float out[12],float meshScale,WeaponHandReflection* weaponHand) {
    if(weaponHand)*weaponHand={};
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
    const bool original =
#if defined(METRO_WEAPON_HOLSTER)
        UsesOriginalLeftHandWeaponOrientation();
#else
        false;
#endif
    EnsureWeaponDeltasForFrame();
    AcquireSRWLockExclusive(&sNativeWeaponAffineLock);
    if(sNativeWeaponAffineFrame!=G->frame_no||sNativeWeaponAffineRevision!=revision
        ||sNativeWeaponAffineSourceFrame!=sourceFrame||sNativeWeaponAffineGeneration!=generation
        ||sNativeWeaponAffineOriginal!=original){
        sNativeWeaponAffineFrame=G->frame_no;sNativeWeaponAffineRevision=revision;
        sNativeWeaponAffineSourceFrame=sourceFrame;sNativeWeaponAffineGeneration=generation;
        sNativeWeaponAffineOriginal=original;
        sNativeWeaponAffineValid=false;
        float barrel[12],adjusted[12],support[9];
        const bool frozen=ReadLockedCalibrationWeapon(adjusted);
        if(frozen||(ReadWeaponBarrelPose(barrel)&&offset.Apply(barrel,adjusted))){
            // Keep the geometry-gated support constraint, cancelling the full
            // legacy base rather than assuming its rounded matrix is unitary.
            if(ControllerWeaponMount::SupportRotationDelta(!frozen&&sTwoHandActive&&sCachedRotValid,
                sCachedRot,sCachedOneHandRot,support))
                sNativeWeaponAffineValid=ControllerWeaponMount::FromBarrelPose(adjusted,source,support,
                    GetTrackingWorldScale(),1.f,sNativeWeaponAffine,VRMenu::LeftHandedActive()&&!original);
            if(sNativeWeaponAffineValid&&!frozen)ConstrainWorldWeaponAffine(sNativeWeaponAffine,source,generation,
                handBoundsValid?handBounds:nullptr,original);
        }
    }
    const bool valid=sNativeWeaponAffineValid;
    if(valid)memcpy(out,sNativeWeaponAffine,sizeof(sNativeWeaponAffine));
    ReleaseSRWLockExclusive(&sNativeWeaponAffineLock);
    if(!valid)return false;
    if(weaponHand)*weaponHand={original,source[3]};
    // Scale around the anatomical palm, retaining its exact position.
    if(meshScale!=1.f)for(unsigned r=0;r<3;++r){
        const float anchor=out[r*4]*source[3]+out[r*4+1]*source[7]+out[r*4+2]*source[11]+out[r*4+3];
        for(unsigned c=0;c<3;++c)out[r*4+c]*=meshScale;
        out[r*4+3]=anchor-out[r*4]*source[3]-out[r*4+1]*source[7]-out[r*4+2]*source[11];
    }
    return true;
}
#if defined(METRO_WEAPON_HOLSTER)
static bool ReadHellbreathScopeEye(const BYTE* optic, float sensitivity, bool& aligned) {
    if (!G->vrCachedViewValid) return false;
    float mount[12];
    AcquireSRWLockShared(&sNativeWeaponAffineLock);
    const bool valid = sNativeWeaponAffineValid && G->frame_no - sNativeWeaponAffineFrame <= 2;
    if (valid) memcpy(mount, sNativeWeaponAffine, sizeof(mount));
    ReleaseSRWLockShared(&sNativeWeaponAffineLock);
    if (!valid) return false;
    __try {
        const auto* hud = *reinterpret_cast<const BYTE* const*>(optic + 0x4f8);
        if (!hud || *reinterpret_cast<const BYTE* const*>(hud + 0x110) != optic + 8) return false;
        const auto* ref = *reinterpret_cast<const BYTE* const*>(hud + 8);
        const auto* model = ref ? *reinterpret_cast<const BYTE* const*>(ref) : nullptr;
        const auto* resource = model ? *reinterpret_cast<const BYTE* const*>(model + 8) : nullptr;
        if (!resource || resource[0x89] != 1) return false;
        const auto* skin = *reinterpret_cast<const float* const*>(resource + 0x50);
        if (!skin || !ControllerGripPose::Rigid(skin + 12)) return false;
        float world[12], inverse[12], view[12], scope[12];
        const auto* matrix = reinterpret_cast<const float*>(hud + 0x80);
        for (unsigned row = 0; row < 3; ++row)
            for (unsigned col = 0; col < 4; ++col)
                world[4*row+col] = matrix[4*col+row];
        using NativeVisualReplay::MountMultiply;
        if (!NativeVisualReplay::MountInverse(G->vrViewCorrection3x4, inverse)) return false;
        MountMultiply(inverse, G->vrCachedView3x4, view);
        MountMultiply(view, world, scope);
        MountMultiply(scope, skin + 12, scope);
        MountMultiply(mount, scope, scope);
        if (!NativeVisualReplay::MountFinite(scope, 12)) return false;
        // Rear lens centre in ventil_optika's one-bone LOD0, in native model units.
        constexpr float lens[] = {-0.0001831f, 0.0629883f, -0.3012085f};
        float centre[3];
        for (unsigned i = 0; i < 3; ++i)
            centre[i] = scope[4*i]*lens[0] + scope[4*i+1]*lens[1]
                + scope[4*i+2]*lens[2] + scope[4*i+3];
        const float units = GetTrackingWorldScale();
        const float depth = centre[2] / units;
        aligned = false;
        if (scope[10] < 0.75f * units || depth < 0.035f || depth > 0.16f + sensitivity)
            return true;
        // Project the barrel axis back to the eye plane, then test either eye.
        const float eyeX = centre[0] - centre[2] * scope[2] / scope[10];
        const float eyeY = centre[1] - centre[2] * scope[6] / scope[10];
        const float dx = (std::min)(fabsf(eyeX - G->vrEyeOffsetView[0][0]),
            fabsf(eyeX - G->vrEyeOffsetView[1][0]));
        aligned = dx*dx + eyeY*eyeY < sensitivity*sensitivity*units*units;
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}

static LONG TrackedScopeMagnification() {
    const bool withinReach = IsScopeWithinReach();
    if (!IsScopeNearEye() && !withinReach) return 1000;
    const BYTE* hellbreath = nullptr;
    const LONG scale = ReadActiveScopeScaleMilli(&hellbreath, !IsScopeNearEye());
    if (hellbreath && withinReach) {
        const float margin = GetRequestedScopeMagnification() > 3.f ? kAimReleaseHysteresisMeters : 0.f;
        bool aligned = false;
        if (ReadHellbreathScopeEye(hellbreath, kAimToleranceMeters + margin, aligned))
            return aligned ? scale : 1000;
    }
    return IsScopeNearEye() ? scale : 1000;
}
#endif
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
    return ReadWeaponBarrelPose(barrel)
        &&ControllerWeaponMount::LocalCorrection(barrel,offset,GetTrackingWorldScale(),out);
}
