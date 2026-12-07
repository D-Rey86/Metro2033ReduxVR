#include "EquipmentLayoutFile.h"
// Included after EquipmentSnapshot. State is shared with rendering, while
// file access occurs only at first load or an explicit placement/reset.
static SRWLOCK sEquipmentLayoutLock=SRWLOCK_INIT;
static EquipmentLayout::Layout sEquipmentLayout;
static volatile LONG sEquipmentCalibrationActive=0,sEquipmentCalibrationCommand=0,sEquipmentCalibrationStatus=0;
static volatile LONG sEquipmentCalibrationKind=0,sEquipmentGrabSelected=-1;
static EquipmentGrab::Settings sEquipmentGrabSettings;
static SRWLOCK sEquipmentGrabLock=SRWLOCK_INIT;
#if defined(METRO_SHARED_BODY_GRAB)
#include "ArmEquipmentStorage.inl"
#endif
unsigned EquipmentMountRevision(){
#if defined(METRO_SHARED_BODY_GRAB)
    return LeftArmEquipmentRevision();
#else
    return 0;
#endif
}
bool IsEquipmentGrabCalibrationActive(){return IsEquipmentCalibrationActive()&&InterlockedCompareExchange(&sEquipmentCalibrationKind,0,0)==1;}
void ToggleEquipmentGrabCalibration(){InterlockedExchange(&sEquipmentCalibrationCommand,3);}
void ResetEquipmentGrabSizes(){InterlockedExchange(&sEquipmentCalibrationCommand,4);}
static bool EquipmentGrabHit(unsigned id,const float relative[12],EquipmentBody::Point half){
    AcquireSRWLockShared(&sEquipmentGrabLock);const auto settings=sEquipmentGrabSettings;ReleaseSRWLockShared(&sEquipmentGrabLock);
    return EquipmentGrab::Hit(id,relative,half,TrackingWorldScale(),settings);
}
bool IsEquipmentCalibrationActive(){return InterlockedCompareExchange(&sEquipmentCalibrationActive,0,0)!=0;}
void ToggleEquipmentCalibration(){InterlockedExchange(&sEquipmentCalibrationCommand,1);}
void ResetEquipmentLayout(){InterlockedExchange(&sEquipmentCalibrationCommand,2);}
const char* EquipmentCalibrationStatus(){
    static const char* messages[]={"EITHER GRIP: PICK UP / PLACE", "PLACEMENT SAVED", "SAVE FAILED - PLACEMENT RESTORED",
        "STOW LIGHTER / CHARGER AND CLOSE JOURNAL", "DEFAULT BODY LAYOUT RESTORED", "INVALID LAYOUT FILE - USING DEFAULTS", "INVALID GRAB FILE - USING DEFAULTS", "GRAB SIZES SAVED", "SAVE FAILED - GRAB SIZES RESTORED", "DEFAULT GRAB SIZES RESTORED",
        "", "", "", "", "", "", // Retired shoulder-fit status slots.
        "INVALID ARM KNIFE FIT - USING DEFAULT", "KNIFE: MOVE / ROTATE; GRIP TO ATTACH", "ARM KNIFE PLACEMENT SAVED", "ARM KNIFE SAVE FAILED - RESTORED", "PLACEMENT CANCELLED - RESTORED", "ARM UNAVAILABLE / ENABLE IK OR MOVE CLOSER"};
    const LONG i=InterlockedCompareExchange(&sEquipmentCalibrationStatus,0,0);
    return messages[i>=0&&i<ARRAYSIZE(messages)?i:0];
}
static bool EquipmentMount(unsigned id,const EquipmentBody::Frame& body,EquipmentBody::Point original,float out[12],bool requireCurrent=false,bool* stockStowed=nullptr,bool* onBackpack=nullptr){
    if(onBackpack)*onBackpack=false;
    if(stockStowed)*stockStowed=false;
    if(id>=EquipmentLayout::Count||!out)return false;
    if(id==EquipmentLayout::Syringes&&VRMenu::LeftHandedActive()){
        // Mirror the row as well as its root. Both the renderer and the
        // pickup test must apply the same offset from the first syringe.
        original.x=2.f*EquipmentLayout::Anchor(id).x-original.x;
    }
#if defined(METRO_SHARED_BODY_GRAB)
    EquipmentSnapshot snapshot;if(!GetEquipmentSnapshot(snapshot)||snapshot.body.epoch!=body.epoch)return false;
#endif
    AcquireSRWLockShared(&sEquipmentLayoutLock);
#if defined(METRO_SHARED_BODY_GRAB)
    const bool ok=MountedEquipmentPoseLocked(id,snapshot,original,out,requireCurrent,stockStowed);
    if(onBackpack)*onBackpack=ok&&sEquipmentLayout.targets[id]==EquipmentLayout::Backpack
        &&!(EquipmentLayout::GrenadeItem(id)&&IsEquipmentCalibrationActive())&&BackpackAvailable();
#else
    (void)requireCurrent;const bool ok=EquipmentLayout::Pose(sEquipmentLayout,id,body,original,out);
#endif
    ReleaseSRWLockShared(&sEquipmentLayoutLock);return ok;
}
#if defined(METRO_SHARED_BODY_GRAB)
static bool BodyCalibrationItem(unsigned id){
    AcquireSRWLockShared(&sEquipmentLayoutLock);
    const bool allowed=EquipmentLayout::GrenadeItem(id)||sEquipmentLayout.targets[id]!=EquipmentLayout::Backpack;
    ReleaseSRWLockShared(&sEquipmentLayoutLock);
    return allowed;
}
#endif
static void LoadLegacyArmKnife(EquipmentLayout::Layout& layout){
    FILE* file=nullptr;if(fopen_s(&file,"vr_knife_arm_mount.txt","r")||!file)return;
    unsigned version=0;ArmEquipment::Placement p;
    bool valid=fscanf_s(file,"METRO_ARM_KNIFE %u %u",&version,&p.segment)==2&&version==1;
    for(unsigned i=0;i<12&&valid;++i)valid=fscanf_s(file," %f",p.local.m+i)==1;
    if(valid){int c;do{c=fgetc(file);}while(c!=EOF&&isspace(c));valid=c==EOF&&ArmEquipment::Valid(p);}
    fclose(file);
    if(valid)layout.arms[EquipmentLayout::Knife]=p;
    else InterlockedExchange(&sEquipmentCalibrationStatus,16);
}
// Import the old translation-only override until a full version-2 layout is saved.
static void LoadLegacyThrowableLayout(EquipmentLayout::Layout& layout){
    FILE* f=nullptr;if(fopen_s(&f,"vr_throwable_layout.txt","r")||!f)return;
    unsigned version=0;bool valid=fscanf_s(f,"METRO_THROWABLE_LAYOUT %u",&version)==1&&version==1;
    EquipmentBody::Point proposed[4];
    for(unsigned i=0;i<4&&valid;++i){unsigned id=~0u;
        valid=fscanf_s(f," %u %f %f %f",&id,&proposed[i].x,&proposed[i].y,&proposed[i].z)==4&&id==i
            &&EquipmentBody::Finite(proposed[i])&&fabs(proposed[i].x)<=1&&fabs(proposed[i].y)<=1&&fabs(proposed[i].z)<=1;
    }
    if(valid){int c;do{c=fgetc(f);}while(c!=EOF&&isspace(c));valid=c==EOF;}
    fclose(f);
    if(valid)for(unsigned i=0;i<4;++i){auto& m=layout.mounts[EquipmentLayout::Knife+i];
        m[3]=proposed[i].x;m[7]=proposed[i].y;m[11]=proposed[i].z;
    }
}
static EquipmentLayout::Layout DefaultEquipmentLayout(){
    EquipmentLayout::Layout result;
    if(VRMenu::LeftHandedActive()){
        // Reflect body mounts in the torso chart while keeping each prop's
        // own transform proper. Arm entries already follow the logical arms.
        for(auto& mount:result.mounts){
            NativeVisualReplay::ReflectLocalX(mount);
            for(unsigned c=0;c<4;++c)mount[c]=-mount[c];
        }
        for(auto& arm:result.arms){
            NativeVisualReplay::ReflectLocalX(arm.local.m);
            for(unsigned c=0;c<4;++c)arm.local.m[c]=-arm.local.m[c];
        }
        // The mirrored saved chest offsets put the filter behind the head
        // and the lighter on the torso plane. Use the original front chest
        // depth for both grabs, keeping the saved height and lateral spacing.
        for(const unsigned id : {EquipmentLayout::Filter,EquipmentLayout::Lighter})
            result.mounts[id][11]=EquipmentLayout::Anchor(id).z;
    }
#if defined(METRO_SHARED_BODY_GRAB)
    EquipmentLayout::ApplyRadioBackpackDefaults(result);
#endif
    return result;
}
static EquipmentLayout::Layout LoadEquipmentLayout(){
    const bool left=VRMenu::LeftHandedActive();
    EquipmentLayout::Layout result=DefaultEquipmentLayout(),candidate;FILE* file=nullptr;unsigned version=0;
    const char* path=left?"vr_equipment_layout_left.txt":"vr_equipment_layout.txt";
    if(fopen_s(&file,path,"r")||!file){
        if(!left){LoadLegacyThrowableLayout(result);LoadLegacyArmKnife(result);}
        return result;
    }
    const bool valid=EquipmentLayout::Read(file,candidate,&version)&&(!left||version>=5);fclose(file);
    if(valid){
        if(version<7)memcpy(candidate.mounts[EquipmentLayout::Revolver],result.mounts[EquipmentLayout::Revolver],48);
        result=candidate;if(!left&&version==1)LoadLegacyThrowableLayout(result);if(!left&&version<3)LoadLegacyArmKnife(result);
#if defined(METRO_SHARED_BODY_GRAB)
        EquipmentLayout::ApplyRadioBackpackDefaults(result);
#endif
    }
    else InterlockedExchange(&sEquipmentCalibrationStatus,5);
    return result;
}
static bool SaveEquipmentLayout(const EquipmentLayout::Layout& layout){
    if(!EquipmentLayout::Valid(layout))return false;
    const bool left=VRMenu::LeftHandedActive();
    const char* path=left?"vr_equipment_layout_left.txt":"vr_equipment_layout.txt";
    const char* temporary=left?"vr_equipment_layout_left.tmp":"vr_equipment_layout.tmp";
    const char* backup=left?"vr_equipment_layout_left.bak":"vr_equipment_layout.bak";
    FILE* file=nullptr;if(fopen_s(&file,temporary,"w")||!file)return false;
    bool ok=EquipmentLayout::Write(file,layout);ok=fclose(file)==0&&ok;
    if(ok&&GetFileAttributesA(path)!=INVALID_FILE_ATTRIBUTES)
        ok=CopyFileA(path,backup,FALSE)!=0;
    return ok&&MoveFileExA(temporary,path,MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)!=0;
}

#include "EquipmentGrabStorage.inl"
