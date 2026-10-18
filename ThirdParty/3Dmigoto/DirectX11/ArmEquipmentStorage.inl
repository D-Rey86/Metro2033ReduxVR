// Shared arm attachment snapshot. Render publishes completed bones and stages
// placement results; input alone loads/saves the versioned user calibration.
static SRWLOCK sArmKnifeLock=SRWLOCK_INIT;
static volatile LONG sArmKnifeRevision=0;
struct ArmKnifeState {
    ArmEquipment::Frame arm;
    ArmEquipment::Placement saved,preview,defaults,pending;
    ArmEquipment::Drag drag;
    float head[12]={},correction[12]={},eye[3]={},trackingMount[12]={};
    float units=1;
    bool valid=false,mountValid=false,savedReady=false,defaultReady=false,savePending=false;
    unsigned requestFrame=~0u;
    bool grips[2]={},tracked[2]={},hits[2]={},usable=false;
    int eventOwner=-1,event=0;
};
static ArmKnifeState sArmKnife;
static bool ArmKnifeAttachmentEnabled(){
#if defined(METRO_IK_ARMS)
    return VRMenu::GetSettings().ikArms;
#else
    return false;
#endif
}
unsigned LeftArmEquipmentRevision(){return unsigned(InterlockedCompareExchange(&sArmKnifeRevision,0,0));}
static void RebuildArmKnifeMount(){
    HandFingerPose::Affine pose;
    sArmKnife.mountValid=sArmKnife.valid&&sArmKnife.savedReady
        &&ArmEquipment::Pose(sArmKnife.arm,sArmKnife.preview,pose)
        &&ArmEquipmentSpace::ToTracking(pose.m,sArmKnife.head,sArmKnife.correction,sArmKnife.eye,sArmKnife.units,sArmKnife.trackingMount);
    InterlockedIncrement(&sArmKnifeRevision);
}
static void LoadArmKnifePlacement(){
    FILE* f=nullptr;if(fopen_s(&f,"vr_knife_arm_mount.txt","r")||!f)return;
    unsigned version=0;ArmEquipment::Placement p;
    bool valid=fscanf_s(f,"METRO_ARM_KNIFE %u %u",&version,&p.segment)==2&&version==1;
    for(unsigned i=0;i<12&&valid;++i)valid=fscanf_s(f," %f",p.local.m+i)==1;
    if(valid){int c;do{c=fgetc(f);}while(c!=EOF&&isspace(c));valid=c==EOF&&ArmEquipment::Valid(p);}
    fclose(f);
    if(valid){AcquireSRWLockExclusive(&sArmKnifeLock);sArmKnife.saved=sArmKnife.preview=p;sArmKnife.savedReady=true;ReleaseSRWLockExclusive(&sArmKnifeLock);}
    else InterlockedExchange(&sEquipmentCalibrationStatus,16);
}
static bool SaveArmKnifePlacement(const ArmEquipment::Placement& p){
    if(!ArmEquipment::Valid(p))return false;
    FILE* f=nullptr;if(fopen_s(&f,"vr_knife_arm_mount.tmp","w")||!f)return false;
    bool ok=fprintf(f,"METRO_ARM_KNIFE 1 %u\n",p.segment)>0;
    for(unsigned i=0;i<12;++i)ok=(fprintf(f,"%s%.9g",i?" ":"",p.local.m[i])>0)&&ok;
    ok=(fprintf(f,"\n")>0)&&ok;ok=fclose(f)==0&&ok;
    if(ok&&GetFileAttributesA("vr_knife_arm_mount.txt")!=INVALID_FILE_ATTRIBUTES)
        ok=CopyFileA("vr_knife_arm_mount.txt","vr_knife_arm_mount.bak",FALSE)!=0;
    return ok&&MoveFileExA("vr_knife_arm_mount.tmp","vr_knife_arm_mount.txt",MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)!=0;
}
void ResetLeftArmEquipmentFrame(){
    AcquireSRWLockExclusive(&sArmKnifeLock);
    sArmKnife.valid=sArmKnife.mountValid=sArmKnife.savePending=false;
    sArmKnife.drag.Cancel(sArmKnife.grips);sArmKnife.preview=sArmKnife.saved;
    ReleaseSRWLockExclusive(&sArmKnifeLock);InterlockedIncrement(&sArmKnifeRevision);
}
static int ArmKnifeCalibrationOwner(){
    AcquireSRWLockShared(&sArmKnifeLock);const int owner=sArmKnife.drag.Owner();ReleaseSRWLockShared(&sArmKnifeLock);return owner;
}
static void StageArmKnifeCalibration(const bool grips[2],const bool tracked[2],const bool hits[2],bool usable){
    AcquireSRWLockExclusive(&sArmKnifeLock);
    for(unsigned h=0;h<2;++h){sArmKnife.grips[h]=grips[h];sArmKnife.tracked[h]=tracked[h];sArmKnife.hits[h]=hits[h];}
    sArmKnife.usable=usable;sArmKnife.requestFrame=G->frame_no;
    if(!usable){
        const bool owned=sArmKnife.drag.Owner()>=0;
        sArmKnife.drag.Cancel(grips);sArmKnife.preview=sArmKnife.saved;
        if(owned){sArmKnife.savePending=false;sArmKnife.event=4;RebuildArmKnifeMount();}
    }
    ReleaseSRWLockExclusive(&sArmKnifeLock);
}
// Returns a one-shot haptic owner. No disk work occurs without an explicit
// completed placement; the normal render/frame path never opens a file.
static int ConsumeArmKnifeCalibration(){
    AcquireSRWLockExclusive(&sArmKnifeLock);
    const int owner=sArmKnife.eventOwner,event=sArmKnife.event;sArmKnife.event=0;
    const bool pending=sArmKnife.savePending;const auto candidate=sArmKnife.pending;
    const auto placementFrame=sArmKnife.arm;
    sArmKnife.savePending=false;ReleaseSRWLockExclusive(&sArmKnifeLock);
    if(event==1)InterlockedExchange(&sEquipmentCalibrationStatus,17);
    if(event==4)InterlockedExchange(&sEquipmentCalibrationStatus,20);
    if(pending){
        EquipmentSnapshot current;
        const bool poseValid=GetEquipmentSnapshot(current)&&current.leftValid
            &&current.body.epoch==placementFrame.epoch&&current.recenter==placementFrame.recenter
            &&current.frame-placementFrame.frame<=1
            &&placementFrame.generation==unsigned(InterlockedCompareExchange(&StereoTwin::gViewGeneration,0,0));
        const bool ok=poseValid&&SaveArmKnifePlacement(candidate);
        AcquireSRWLockExclusive(&sArmKnifeLock);
        if(ok)sArmKnife.saved=candidate;else sArmKnife.preview=sArmKnife.saved;
        RebuildArmKnifeMount();ReleaseSRWLockExclusive(&sArmKnifeLock);
        InterlockedExchange(&sEquipmentCalibrationStatus,ok?18:19);
    }
    return event==1||pending?owner:-1;
}
static bool ResetArmKnifePlacement(){
    AcquireSRWLockShared(&sArmKnifeLock);const auto p=sArmKnife.defaults;const bool ready=sArmKnife.defaultReady;ReleaseSRWLockShared(&sArmKnifeLock);
    if(!ready)return false;
    if(!SaveArmKnifePlacement(p))return false;
    AcquireSRWLockExclusive(&sArmKnifeLock);
    sArmKnife.saved=sArmKnife.preview=p;sArmKnife.savedReady=true;sArmKnife.savePending=false;sArmKnife.drag.Cancel(sArmKnife.grips);
    RebuildArmKnifeMount();ReleaseSRWLockExclusive(&sArmKnifeLock);return true;
}
bool PublishLeftArmEquipmentFrame(const ArmEquipment::Frame& arm,const ArmEquipment::Placement& defaults){
    EquipmentSnapshot snapshot;
    if(!ArmKnifeAttachmentEnabled()||!arm.reference||!arm.generation||!ArmEquipment::Valid(defaults)||!GetEquipmentSnapshot(snapshot)
        ||!snapshot.leftValid||arm.frame!=snapshot.frame||arm.recenter!=snapshot.recenter||arm.epoch!=snapshot.body.epoch)return false;
    for(const auto& segment:arm.segments)if(!ArmEquipment::Valid(segment))return false;
    AcquireSRWLockExclusive(&sArmKnifeLock);
    if(sArmKnife.valid&&sArmKnife.arm.frame==arm.frame&&sArmKnife.arm.reference==arm.reference
        &&sArmKnife.arm.generation==arm.generation){ReleaseSRWLockExclusive(&sArmKnifeLock);return true;}
    sArmKnife.arm=arm;sArmKnife.valid=true;sArmKnife.defaults=defaults;sArmKnife.defaultReady=true;
    if(!sArmKnife.savedReady){sArmKnife.saved=sArmKnife.preview=defaults;sArmKnife.savedReady=true;}
    memcpy(sArmKnife.head,snapshot.head,sizeof(sArmKnife.head));memcpy(sArmKnife.correction,G->vrViewCorrection3x4,sizeof(sArmKnife.correction));
    memcpy(sArmKnife.eye,G->vrEyeOffsetView[0],sizeof(sArmKnife.eye));sArmKnife.units=TrackingWorldScale();
    float controllers[2][12]={},head[12];const float identity[12]={1,0,0,0,0,1,0,0,0,0,1,0};
    bool usable=sArmKnife.usable&&sArmKnife.requestFrame==arm.frame;
    const float* const tracking[2]={snapshot.left,snapshot.right};const float* const pointers[2]={controllers[0],controllers[1]};
    for(unsigned h=0;h<2;++h)if(sArmKnife.tracked[h]&&usable){
        if(!NativeVisualReplay::TrackingItemToHead(snapshot.head,tracking[h],sArmKnife.units,head)
            ||!NativeVisualReplay::ComposeHeadCenteredMount(head,sArmKnife.correction,sArmKnife.eye,identity,controllers[h]))usable=false;
    }
    const int oldOwner=sArmKnife.drag.Owner();
    const auto event=sArmKnife.drag.Update(sArmKnife.grips,sArmKnife.tracked,sArmKnife.hits,usable,arm,pointers,sArmKnife.saved,sArmKnife.preview);
    if(event==ArmEquipment::DragEvent::Acquired){sArmKnife.event=1;sArmKnife.eventOwner=sArmKnife.drag.Owner();}
    else if(event==ArmEquipment::DragEvent::Placed){sArmKnife.event=2;sArmKnife.eventOwner=oldOwner;sArmKnife.pending=sArmKnife.preview;sArmKnife.savePending=true;}
    else if(event==ArmEquipment::DragEvent::Cancelled){sArmKnife.event=4;sArmKnife.eventOwner=oldOwner;sArmKnife.savePending=false;}
    RebuildArmKnifeMount();const bool ready=sArmKnife.mountValid;
    ReleaseSRWLockExclusive(&sArmKnifeLock);return ready;
}
static bool ArmKnifeMount(const EquipmentBody::Frame& body,float out[12],bool requireCurrent=false){
    EquipmentSnapshot current;if(!out||!ArmKnifeAttachmentEnabled()||!GetEquipmentSnapshot(current)||!current.leftValid)return false;
    AcquireSRWLockShared(&sArmKnifeLock);
    const auto& arm=sArmKnife.arm;
    const bool valid=sArmKnife.valid&&sArmKnife.mountValid&&G->frame_no-arm.frame<=1
        &&(!requireCurrent||G->frame_no==arm.frame)
        &&arm.epoch==body.epoch&&arm.recenter==current.recenter
        &&arm.generation==unsigned(InterlockedCompareExchange(&StereoTwin::gViewGeneration,0,0));
    if(valid)memcpy(out,sArmKnife.trackingMount,sizeof(sArmKnife.trackingMount));
    ReleaseSRWLockShared(&sArmKnifeLock);return valid;
}
