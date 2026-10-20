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
        "CLOSE MENU / HOLD EITHER GRIP TO MOVE SHOULDERS", "SHOULDER FIT SAVED", "SAVE FAILED - SHOULDER FIT RESTORED", "SHOULDER DRAG CANCELLED - FIT RESTORED", "INVALID SHOULDER FIT - USING DEFAULT", "DEFAULT SHOULDER FIT RESTORED",
        "INVALID ARM KNIFE FIT - USING DEFAULT", "KNIFE: MOVE / ROTATE; GRIP TO ATTACH", "ARM KNIFE PLACEMENT SAVED", "ARM KNIFE SAVE FAILED - RESTORED", "PLACEMENT CANCELLED - RESTORED", "ARM UNAVAILABLE / ENABLE IK OR MOVE CLOSER"};
    const LONG i=InterlockedCompareExchange(&sEquipmentCalibrationStatus,0,0);
    return messages[i>=0&&i<22?i:0];
}
static bool EquipmentMount(unsigned id,const EquipmentBody::Frame& body,EquipmentBody::Point original,float out[12],bool requireCurrent=false){
    if(id>=EquipmentLayout::Count||!out)return false;
#if defined(METRO_SHARED_BODY_GRAB)
    EquipmentSnapshot snapshot;if(!GetEquipmentSnapshot(snapshot)||snapshot.body.epoch!=body.epoch)return false;
#endif
    AcquireSRWLockShared(&sEquipmentLayoutLock);
#if defined(METRO_SHARED_BODY_GRAB)
    const bool ok=MountedEquipmentPoseLocked(id,snapshot,original,out,requireCurrent);
#else
    (void)requireCurrent;const bool ok=EquipmentLayout::Pose(sEquipmentLayout,id,body,original,out);
#endif
    ReleaseSRWLockShared(&sEquipmentLayoutLock);return ok;
}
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
static EquipmentLayout::Layout LoadEquipmentLayout(){
    EquipmentLayout::Layout result,candidate;FILE* file=nullptr;unsigned version=0;
    if(fopen_s(&file,"vr_equipment_layout.txt","r")||!file){LoadLegacyThrowableLayout(result);LoadLegacyArmKnife(result);return result;}
    const bool valid=EquipmentLayout::Read(file,candidate,&version);fclose(file);
    if(valid){result=candidate;if(version==1)LoadLegacyThrowableLayout(result);if(version<3)LoadLegacyArmKnife(result);}
    else InterlockedExchange(&sEquipmentCalibrationStatus,5);
    return result;
}
static bool SaveEquipmentLayout(const EquipmentLayout::Layout& layout){
    if(!EquipmentLayout::Valid(layout))return false;
    FILE* file=nullptr;if(fopen_s(&file,"vr_equipment_layout.tmp","w")||!file)return false;
    bool ok=EquipmentLayout::Write(file,layout);ok=fclose(file)==0&&ok;
    if(ok&&GetFileAttributesA("vr_equipment_layout.txt")!=INVALID_FILE_ATTRIBUTES)
        ok=CopyFileA("vr_equipment_layout.txt","vr_equipment_layout.bak",FALSE)!=0;
    return ok&&MoveFileExA("vr_equipment_layout.tmp","vr_equipment_layout.txt",MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)!=0;
}

#include "EquipmentGrabStorage.inl"
