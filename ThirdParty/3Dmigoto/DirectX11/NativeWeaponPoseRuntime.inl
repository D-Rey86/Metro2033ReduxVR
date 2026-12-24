// Source data is copied from an admitted, unmodified native hand draw. Neither
// startup controller orientation nor a frame-end GPU map defines this mount.
static SRWLOCK sNativeWeaponPalmLock=SRWLOCK_INIT;
static SRWLOCK sNativeWeaponAffineLock=SRWLOCK_INIT;
static float sNativeWeaponPalm[12];
static unsigned sWeaponGripScene=~0u;
static float sEquippedPalm[12];
static float sNativeWeaponHandBounds[6];static bool sNativeWeaponHandBoundsValid=false;
static unsigned sNativeWeaponPalmFrame=~0u;
static unsigned long long sNativeWeaponPalmGeneration=0;
static unsigned sNativeWeaponAffineFrame=~0u,sNativeWeaponAffineRevision=~0u;
static unsigned sNativeWeaponAffineSourceFrame=~0u;
static unsigned long long sNativeWeaponAffineGeneration=0;
static float sNativeWeaponAffineGunScale=1.f;
static std::atomic<float> sGunSizeFactor{1.f};
static void RefreshGunSizeFactor(const void* model);

float GetHeldGunScale() {
    return VRMenu::GetSettings().gunScale * sGunSizeFactor.load(std::memory_order_relaxed);
}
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
// Protected by the same lock as the affine used to draw this attachment.
static TrackedLaserOrigin::Sample sTrackedLaser;
#if defined(METRO_WEAPON_HOLSTER)
// These are in the same native, unmounted view as the palm. Publish both
// with one generation and snapshot them together when resolving an affine.
static bool ObservedModelAnchor(float out[3]);
static float sPalmAttachment[3],sAffineAttachment[3];
static bool sPalmAttachmentValid=false,sAffineAttachmentValid=false;
#endif
static TrackedLaserOrigin::View sTrackedView;
// A frame can contain several perspective cameras. Only the one used
// during the validated hand draw belongs to this palm generation.
static TrackedLaserOrigin::View sPalmView;
void NoteTrackedView(const float view[12],const float eye[3]) {
    AcquireSRWLockExclusive(&sNativeWeaponAffineLock);
    memcpy(sTrackedView.matrix,view,sizeof(sTrackedView.matrix));
    memcpy(sTrackedView.eye,eye,sizeof(sTrackedView.eye));
    sTrackedView.frame=G->frame_no;
    ReleaseSRWLockExclusive(&sNativeWeaponAffineLock);
}
void NoteTrackedLaser(const float eyeBeam[12]) {
    AcquireSRWLockExclusive(&sNativeWeaponAffineLock);
    if (sNativeWeaponAffineValid && sNativeWeaponAffineFrame==G->frame_no) {
        for (unsigned i=0; i<3; ++i)
            sTrackedLaser.head[i]=eyeBeam[4*i+3]+G->vrCachedViewEyeOffset[i];
        memcpy(sTrackedLaser.mount,sNativeWeaponAffine,sizeof(sTrackedLaser.mount));
        sTrackedLaser.frame=G->frame_no;
        sTrackedLaser.generation=sNativeWeaponAffineGeneration;
    }
    ReleaseSRWLockExclusive(&sNativeWeaponAffineLock);
}
// Called while the affine lock still protects the exact mount returned for
// this shot. Never reread the renderer's live buffers after resolving it.
static void ResolveHipReference(HipReference& ref) {
    const unsigned frame=sNativeWeaponAffineFrame;
    const auto& view=ref.grouped ? ref.draw : sTrackedView;
    if (!sLastPolledPoseValid || !view.Current(frame)) return;
    float local[3];
    if (ref.sighted) {
        // Same view center as the surface marker. CurrentGunSightZero
        // may subsequently replace this with a measured scope pupil.
        static const float identity[12]={1,0,0,0, 0,1,0,0, 0,0,1,0};
        static const float center[3]={};
        ref.Resolve(center,identity,view.matrix,view.eye,true);
        return;
    }
    const bool laser=sTrackedLaser.Current(frame,sNativeWeaponAffineGeneration);
    if (laser) {
        if (!TrackedLaserOrigin::LocalPoint(sTrackedLaser,local)) return;
    }
#if defined(METRO_WEAPON_HOLSTER)
    else if (sAffineAttachmentValid) memcpy(local,sAffineAttachment,sizeof(local));
#endif
    else return;
    ref.Resolve(local,sNativeWeaponAffine,view.matrix,view.eye,!laser);
}
static bool AlignTrackedHipOrigin(const float axis[3],float origin[4],const HipReference& ref) {
    return TrackedLaserOrigin::AlignReference(ref,axis,origin);
}
static HandCalibration::Frame ReadFitAnchor(bool support,float out[12]) {
    using Frame=HandCalibration::Frame;
    using Space=ControllerGripPose::Space;
    if(GetControllerHandModelPoseHeadRelative(support,out))return Frame::Palm;
    if(GetControllerAttachmentPoseHeadRelative(support,Space::OpenXRGrip,out))return Frame::XRGrip;
    if(GetControllerAttachmentPoseHeadRelative(support,Space::HandGrip,out))return Frame::Grip;
    return Frame::Wrist;
}
static bool ReadWeaponGraspPose(bool support,float out[12]) {
    return ReadFitAnchor(support,out)!=HandCalibration::Frame::Wrist;
}
// Read one unedited mount for the selected physical hand. The hand model
// and runtime aim have different axes. Never derive aim from an animated
// wrist or reinterpret a palm edit in a fallback device chart.
struct WeaponFitPose {
    float palm[12],barrel[12],base[12];
    HandCalibration::Fit fit;
    HandCalibration::Frame frame;
    bool Read() {
        float aim[12];
        if(!GetControllerAttachmentPoseHeadRelative(false,ControllerGripPose::Space::Aim,aim))return false;
        frame=ReadFitAnchor(false,palm);
        if(frame==HandCalibration::Frame::Wrist)return false;
        if(!ControllerWeaponMount::AtGripPoint(aim,palm,barrel))return false;
        AcquireSRWLockShared(&sGripCalibrationLock);
        fit=sHandFits[PhysicalHandIsLeft(false)?0:1].preview;
        const auto gun=fit.defaults?sDefaultGun:sLegacyGun;
        ReleaseSRWLockShared(&sGripCalibrationLock);
        return gun.Apply(barrel,base);
    }
    bool Adjusted(float out[12]) const {
        if(fit.frame!=frame){std::memcpy(out,base,sizeof(base));return true;}
        return HandCalibration::Apply(palm,base,fit.edit,out);
    }
};
static SRWLOCK sCalibrationWeaponLock=SRWLOCK_INIT;
static float sCalibrationWeaponInTracking[12];
static std::atomic<unsigned> sCalibrationWeaponOrigin{~0u};
static std::atomic<bool> sCalibrationWeaponLocked{false};
enum class FitSource { None, Weapon, PrimaryPalm, Palm, OpeningWrist, Wrist };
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
    ++sHandRevision;
    ReleaseSRWLockExclusive(&sCalibrationWeaponLock);
}
// Equipment and grab logic continue to receive the live input pose.
static bool FreeHandAvailable(bool support) {
    if(!(sEmptyHandRoles.load(std::memory_order_relaxed)&(support?1u:2u))
        || VRMenu::GetSettings().gamepadMode || IsJournalPresented() || IsChargerVisualActive()
        || (ScriptedHandPerformanceActive() && !NativeUnarmedControllerHands()))return false;
    return support || IsNativePrimaryEmptyForFreeHand() || NativeUnarmedControllerHands();
}
static bool EmptyFitEnabled(bool support) {
    return (!support||sEmptyFitEnabled[PhysicalHandIsLeft(support)?0:1].load(std::memory_order_relaxed))
        && FreeHandAvailable(support);
}
static FitSource CalibrationSource(CalibrationTarget target) {
    const bool support=(target==CalibrationTarget::Left)==PhysicalHandIsLeft(true);
    if(!support&&sLastPolledPoseValid&&NativeWeaponPalmAllowed()&&IsWeaponBodyRecentlySeen(2)
        &&!sTwoHandActive&&!WeaponSupportGripHeld())return FitSource::Weapon;
    if(!sLastPolledPoseValid||!FreeHandAvailable(support))return FitSource::None;
    if(support)return SupportFitSource();
    const auto frame=unsigned(InterlockedCompareExchange(&sGripHandAppliedFrame[1],0,0));
    return frame<=G->frame_no && G->frame_no-frame<=2?FitSource::PrimaryPalm:FitSource::None;
}
static bool ReadHandBasis(FitSource source,float pose[12]) {
    if(source==FitSource::Palm||source==FitSource::PrimaryPalm)
        return GetControllerHandModelPoseHeadRelative(source==FitSource::Palm,pose);
    if(!ReadWristController(pose))return false;
    ConvertWristSpace(pose,1.f/GetTrackingWorldScale());
    return true;
}
static bool PrimaryOpenPalmBase(const float palm[12],float base[12]) {
    float aim[12];
    if(!GetControllerAttachmentPoseHeadRelative(false,ControllerGripPose::Space::Aim,aim))return false;
    // Only the shared primary palm uses this path. Independent imported
    // empty-hand fits and the support hand retain their own references.
    float source[12];
    AcquireSRWLockShared(&sNativeWeaponPalmLock);
    const bool known=sNativeWeaponPalmGeneration && sWeaponGripScene==sSceneLoadGeneration.load(std::memory_order_relaxed);
    if(known)memcpy(source,sEquippedPalm,sizeof(source));
    ReleaseSRWLockShared(&sNativeWeaponPalmLock);
    if(known&&ControllerWeaponMount::MatchedOpenPalm(palm,aim,source,sDefaultGun,VRMenu::LeftHandedActive(),base))
        return true;
    return ControllerWeaponMount::OpenPalmBase(palm,aim,sDefaultGun,base);
}
static bool ApplyEmptyFit(bool support,const float pose[12],float out[12]) {
    AcquireSRWLockShared(&sGripCalibrationLock);
    const auto& fit=sHandFits[PhysicalHandIsLeft(support)?0:1];
    if(!support&&(!sImportedHandProfile||fit.preview.defaults)
        &&fit.preview.frame==HandCalibration::Frame::Palm){
        const auto edit=fit.preview.edit;
        ReleaseSRWLockShared(&sGripCalibrationLock);
        float base[12];
        return PrimaryOpenPalmBase(pose,base)&&HandCalibration::Apply(pose,base,edit,out);
    }
    NativeVisualReplay::MountMultiply(pose,fit.empty,out);
    ReleaseSRWLockShared(&sGripCalibrationLock);
    return ControllerGripPose::Rigid(out);
}
// Opening and late rigs render a controller wrist instead of a palm.
// Their imported base stays wrist-local. Transform the common edit through
// the same named anchor used by the palm and held-model paths.
static HandCalibration::Frame WristAnchor(const float wrist[12],float anchor[12]) {
    const auto frame=ReadFitAnchor(true,anchor);
    if(frame==HandCalibration::Frame::Wrist)std::memcpy(anchor,wrist,12*sizeof(float));
    return frame;
}
static bool ApplyWristFit(const float wrist[12],float out[12]) {
    AcquireSRWLockShared(&sGripCalibrationLock);
    const auto& hand=sHandFits[PhysicalHandIsLeft(true)?0:1];
    const auto fit=hand.preview;
    const auto legacy=hand.legacyEmpty;
    ReleaseSRWLockShared(&sGripCalibrationLock);
    float anchor[12];
    if(fit.defaults)std::memcpy(out,wrist,12*sizeof(float));
    else if(!legacy.Apply(wrist,out))return false;
    if(!HandCalibration::Changed(fit.edit)||WristAnchor(wrist,anchor)!=fit.frame)return true;
    return HandCalibration::Apply(anchor,out,fit.edit,out);
}
static bool WristSource(FitSource source) {
    return source==FitSource::OpeningWrist||source==FitSource::Wrist;
}
bool LockCalibrationWeaponPose(CalibrationTarget target) {
    float barrel[12],adjusted[12],head[12];
    const auto source=CalibrationSource(target);
    if(source==FitSource::None)return false;
    if(source!=FitSource::Weapon){
        if(!ReadCalibrationHead(head)||!ReadHandBasis(source,barrel))return false;
        if(WristSource(source)){
            if(!ApplyWristFit(barrel,adjusted))return false;
        }else if(!ApplyEmptyFit(source==FitSource::Palm,barrel,adjusted))return false;
    }else{
        WeaponFitPose pose;
        if(!pose.Read()||!ReadCalibrationHead(head)||!pose.Adjusted(adjusted))return false;
    }
    AcquireSRWLockExclusive(&sCalibrationWeaponLock);
    sFitSource=source;
    NativeVisualReplay::MountMultiply(head,adjusted,sCalibrationWeaponInTracking);
    sCalibrationWeaponOrigin=GetControllerRecenterGeneration();
    sCalibrationWeaponLocked.store(true,std::memory_order_release);
    ++sHandRevision;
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
bool GetFreeHandPreviewPose(bool support,float out[12]) {
    if(ReadLockedCalibrationWeapon(out,support?FitSource::Palm:FitSource::PrimaryPalm))return true;
    if(!GetControllerHandModelPoseHeadRelative(support,out))return false;
    if(EmptyFitEnabled(support)){
        float adjusted[12];
        if(ApplyEmptyFit(support,out,adjusted))memcpy(out,adjusted,sizeof(adjusted));
    }
    return true;
}
void PreviewSupportWrist(bool opening,float position[3],float rotation[9]) {
    if(sWristFrame.load(std::memory_order_relaxed)!=G->frame_no){
        sOpeningWrist.store(opening,std::memory_order_relaxed);
        sWristFrame.store(G->frame_no,std::memory_order_release);
    }
    float frozen[12];
    if(!ReadLockedCalibrationWeapon(frozen,opening?FitSource::OpeningWrist:FitSource::Wrist)){
        if(!EmptyFitEnabled(true))return;
        float basis[12];
        for(unsigned i=0;i<3;++i){
            memcpy(basis+i*4,rotation+i*3,3*sizeof(float));
            basis[i*4+3]=position[i];
        }
        ConvertWristSpace(basis,1.f/GetTrackingWorldScale());
        if(!ApplyWristFit(basis,frozen))return;
    }
    ConvertWristSpace(frozen,GetTrackingWorldScale());
    for(unsigned i=0;i<3;++i){
        memcpy(rotation+i*3,frozen+i*4,3*sizeof(float));
        position[i]=frozen[i*4+3];
    }
}
bool SaveMatchedWeaponPose(CalibrationTarget target) {
    const unsigned physical=target==CalibrationTarget::Left?0:1;
    float reference[12];
    const auto source=CalibrationSource(target);
    if(source==FitSource::None||!ReadLockedCalibrationWeapon(reference,source))return false;
    HandCalibration::Fit next;
    if(source==FitSource::Weapon){
        WeaponFitPose pose;
        if(!pose.Read())return false;
        next=pose.fit;
        next.frame=pose.frame;
        if(!HandCalibration::Solve(pose.palm,pose.base,reference,next.edit))return false;
    }else{
        float palm[12],base[12];
        if(!ReadHandBasis(source,palm))return false;
        AcquireSRWLockShared(&sGripCalibrationLock);
        next=sHandFits[physical].preview;
        const auto legacy=sHandFits[physical].legacyEmpty;
        const bool shared=source==FitSource::PrimaryPalm&&(!sImportedHandProfile||next.defaults);
        ReleaseSRWLockShared(&sGripCalibrationLock);
        if(shared){
            if(!PrimaryOpenPalmBase(palm,base))return false;
        }else if(next.defaults)std::memcpy(base,palm,sizeof(base));
        else if(!legacy.Apply(palm,base))return false;
        float anchor[12];
        next.frame=WristSource(source)?WristAnchor(palm,anchor):HandCalibration::Frame::Palm;
        if(!HandCalibration::Solve(WristSource(source)?anchor:palm,base,reference,next.edit))return false;
    }
    if(!CalibrationWeaponPoseLocked()||!PersistHandFit(physical,&next))return false;
    ClearCalibrationWeaponPose();
    return true;
}
void NoteNativeWeaponPalm(const float nativeViewPalm[12],unsigned long long generation,const float* bounds) {
    if(!generation||!nativeViewPalm||!NativeWeaponPalmAllowed()
        ||!ControllerGripPose::Orthogonal(nativeViewPalm,true))return;
    AcquireSRWLockExclusive(&sNativeWeaponPalmLock);
    memcpy(sNativeWeaponPalm,nativeViewPalm,sizeof(sNativeWeaponPalm));
#if defined(METRO_WEAPON_HOLSTER)
    // Retain the one-handed grip before the put-away animation bends the
    // wrist. Do not change the live pose used for weapon rendering or shots.
    if(sStableWeaponGrip.load(std::memory_order_relaxed)){
        memcpy(sEquippedPalm,nativeViewPalm,sizeof(sEquippedPalm));
        sWeaponGripScene=sSceneLoadGeneration.load(std::memory_order_relaxed);
    }
#endif
    memcpy(sPalmView.matrix,G->vrCachedView3x4,sizeof(sPalmView.matrix));
    memcpy(sPalmView.eye,G->vrCachedViewEyeOffset,sizeof(sPalmView.eye));
    sPalmView.frame=G->vrCachedViewValid ? G->frame_no : ~0u;
#if defined(METRO_WEAPON_HOLSTER)
    sPalmAttachmentValid=ObservedModelAnchor(sPalmAttachment);
#endif
    sNativeWeaponPalmFrame=G->frame_no;sNativeWeaponPalmGeneration=generation;
    sNativeWeaponHandBoundsValid=bounds&&NativeVisualReplay::MountFinite(bounds,6);
    if(sNativeWeaponHandBoundsValid)memcpy(sNativeWeaponHandBounds,bounds,sizeof(sNativeWeaponHandBounds));
    ReleaseSRWLockExclusive(&sNativeWeaponPalmLock);
}
static bool ResolveControllerWeaponAffine(float out[12],float meshScale,WeaponHandReflection* weaponHand,
    HipReference* ref) {
    if(weaponHand)*weaponHand={};
    if(!out||!std::isfinite(meshScale)||meshScale<=0||!NativeWeaponPalmAllowed())return false;
    float source[12],handBounds[6];bool handBoundsValid;unsigned sourceFrame;unsigned long long generation;
    AcquireSRWLockShared(&sNativeWeaponPalmLock);
    if(ref && ref->grouped) ref->draw=sPalmView;
    sourceFrame=sNativeWeaponPalmFrame;generation=sNativeWeaponPalmGeneration;memcpy(source,sNativeWeaponPalm,sizeof(source));
#if defined(METRO_WEAPON_HOLSTER)
    const bool hasAnchor=sPalmAttachmentValid;
    float anchorPoint[3];
    if(hasAnchor)memcpy(anchorPoint,sPalmAttachment,sizeof(anchorPoint));
#endif
    handBoundsValid=sNativeWeaponHandBoundsValid;memcpy(handBounds,sNativeWeaponHandBounds,sizeof(handBounds));
    ReleaseSRWLockShared(&sNativeWeaponPalmLock);
    // Shots can be produced before the next native hand draw. The immediately
    // preceding reference is usable for that phase only; absent draws expire.
    if(sourceFrame==~0u||sourceFrame>G->frame_no||G->frame_no-sourceFrame>1)return false;
    const unsigned revision=sHandRevision.load(std::memory_order_acquire);
    const bool original =
#if defined(METRO_WEAPON_HOLSTER)
        UsesOriginalLeftHandWeaponOrientation();
#else
        false;
#endif
    EnsureWeaponDeltasForFrame();
    const float gunScale=GetHeldGunScale();
    AcquireSRWLockExclusive(&sNativeWeaponAffineLock);
    if(sNativeWeaponAffineFrame!=G->frame_no||sNativeWeaponAffineRevision!=revision
        ||sNativeWeaponAffineSourceFrame!=sourceFrame||sNativeWeaponAffineGeneration!=generation
        ||sNativeWeaponAffineOriginal!=original||sNativeWeaponAffineGunScale!=gunScale){
        sNativeWeaponAffineGunScale=gunScale;
        sNativeWeaponAffineFrame=G->frame_no;sNativeWeaponAffineRevision=revision;
        sNativeWeaponAffineSourceFrame=sourceFrame;sNativeWeaponAffineGeneration=generation;
        sNativeWeaponAffineOriginal=original;
#if defined(METRO_WEAPON_HOLSTER)
        sAffineAttachmentValid=hasAnchor;
        if(hasAnchor)memcpy(sAffineAttachment,anchorPoint,sizeof(anchorPoint));
#endif
        sNativeWeaponAffineValid=false;
        WeaponFitPose pose;
        float adjusted[12],support[9];
        const bool frozen=ReadLockedCalibrationWeapon(adjusted);
        if(frozen||(pose.Read()&&pose.Adjusted(adjusted))){
            if(!frozen)TrackedRecoil::Raise(adjusted,sGunKick.load(std::memory_order_relaxed).Current(G->frame_no));
            // Keep the geometry-gated support constraint, cancelling the full
            // legacy base rather than assuming its rounded matrix is unitary.
            if(ControllerWeaponMount::SupportRotationDelta(!frozen&&sTwoHandActive&&sCachedRotValid,
                sCachedRot,sCachedOneHandRot,support))
                sNativeWeaponAffineValid=ControllerWeaponMount::FromBarrelPose(adjusted,source,support,
                    GetTrackingWorldScale(),gunScale,sNativeWeaponAffine,VRMenu::LeftHandedActive()&&!original);
            if(sNativeWeaponAffineValid&&!frozen)ConstrainWorldWeaponAffine(sNativeWeaponAffine,source,generation,
                handBoundsValid?handBounds:nullptr,original);
        }
    }
    const bool valid=sNativeWeaponAffineValid;
    if(valid) {
        memcpy(out,sNativeWeaponAffine,sizeof(sNativeWeaponAffine));
        if(ref){
            if(ref->checkRevolverIrons&&ControllerWeaponMount::RevolverIronsAligned(
                sNativeWeaponAffine,source,G->vrEyeOffsetView))ref->sighted=true;
            ResolveHipReference(*ref);
        }
    }
    ReleaseSRWLockExclusive(&sNativeWeaponAffineLock);
    if(!valid)return false;
    if(weaponHand)*weaponHand={original,source[3],source[7],source[11],true,gunScale};
    // Scale around the anatomical palm, retaining its exact position.
    if(meshScale!=1.f)for(unsigned r=0;r<3;++r){
        const float anchor=out[r*4]*source[3]+out[r*4+1]*source[7]+out[r*4+2]*source[11]+out[r*4+3];
        for(unsigned c=0;c<3;++c)out[r*4+c]*=meshScale;
        out[r*4+3]=anchor-out[r*4]*source[3]-out[r*4+1]*source[7]-out[r*4+2]*source[11];
    }
    return true;
}
bool GetControllerWeaponAffine(float out[12],float meshScale,WeaponHandReflection* weaponHand) {
    return ResolveControllerWeaponAffine(out,meshScale,weaponHand,nullptr);
}
#if defined(METRO_WEAPON_HOLSTER)
// The 4x lens is rendered from its own bone, not the iron sight frame.
// Cache the unmounted optical axis with the generation of the matching hand.
static struct {
    unsigned frame;
    unsigned long long generation;
    float yaw, pitch;
    unsigned eye;
    bool valid;
} sHellbreathLens = {};

static bool ReadHellbreathScopeEye(const BYTE* optic, float sensitivity, bool& aligned) {
    if (!G->vrCachedViewValid) return false;
    float mount[12];
    AcquireSRWLockShared(&sNativeWeaponAffineLock);
    const bool valid = sNativeWeaponAffineValid && G->frame_no - sNativeWeaponAffineFrame <= 2;
    const auto generation = sNativeWeaponAffineGeneration;
    const float gunScale = sNativeWeaponAffineGunScale;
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
        const float x = scope[2], y = scope[6], z = scope[10];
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
        if (scope[10] < 0.75f * units * gunScale || depth < 0.035f || depth > 0.16f + sensitivity)
            return true;
        // Project the barrel axis back to the eye plane, then test either eye.
        const float eyeX = centre[0] - centre[2] * scope[2] / scope[10];
        const float eyeY = centre[1] - centre[2] * scope[6] / scope[10];
        const float dx = (std::min)(fabsf(eyeX - G->vrEyeOffsetView[0][0]),
            fabsf(eyeX - G->vrEyeOffsetView[1][0]));
        aligned = dx*dx + eyeY*eyeY < sensitivity*sensitivity*units*units;
        if (aligned && z > 0.f) {
            const float yaw = atan2f(x,z), pitch = atan2f(y,hypotf(x,z));
            AcquireSRWLockExclusive(&sNativeWeaponAffineLock);
            sHellbreathLens.frame = G->frame_no;
            sHellbreathLens.generation = generation;
            sHellbreathLens.eye = fabsf(eyeX - G->vrEyeOffsetView[1][0])
                < fabsf(eyeX - G->vrEyeOffsetView[0][0]) ? 1u : 0u;
            sHellbreathLens.yaw = yaw;
            sHellbreathLens.pitch = pitch;
            sHellbreathLens.valid = true;
            ReleaseSRWLockExclusive(&sNativeWeaponAffineLock);
        }
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}

static LONG TrackedScopeMagnification() {
    const bool withinReach = IsScopeWithinReach();
    if (!IsScopeNearEye() && !withinReach && !sCheckOuterScopePupil) return 1000;
    const BYTE* hellbreath = nullptr;
    const LONG scale = ReadActiveScopeScaleMilli(&hellbreath, !IsScopeNearEye());
    if (hellbreath && (withinReach || sCheckOuterScopePupil)) {
        const float margin = GetRequestedScopeMagnification() > 3.f ? kAimReleaseHysteresisMeters : 0.f;
        bool aligned = false;
        // The extra lateral band requires the eye to be inside the actual
        // 4x rear lens radius (PipScope::kEyepieces), without hysteresis.
        const float tolerance = withinReach ? kAimToleranceMeters + margin : 0.0165f;
        if (ReadHellbreathScopeEye(hellbreath, tolerance, aligned))
            return aligned ? scale : 1000;
    }
    return IsScopeNearEye() ? scale : 1000;
}
#endif
static bool TryNativeWeaponSupportContact(bool& inside) {
    float palm[12],affine[12],source[12];
    WeaponHandReflection mount;
    if(!ReadWeaponGraspPose(true,palm)||!GetControllerWeaponAffine(affine,1.f,&mount))return false;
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
    return ControllerWeaponMount::SupportContains(affine,source,point,units*mount.gunScale,inside);
}
bool GetSharedWeaponLegacyCorrection(float out[12]) {
    if(!out||!SharedWeaponAdjustmentAllowed())return false;
    WeaponFitPose pose;
    float adjusted[12];
    return pose.Read()&&pose.Adjusted(adjusted)
        &&std::memcmp(pose.barrel,adjusted,sizeof(adjusted))!=0
        &&ControllerWeaponMount::PoseCorrection(pose.barrel,adjusted,GetTrackingWorldScale(),out);
}
