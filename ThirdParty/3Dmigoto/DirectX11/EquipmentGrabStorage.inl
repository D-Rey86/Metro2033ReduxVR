#include "EquipmentGrabSettingsFile.h"
static EquipmentGrab::Settings LoadEquipmentGrabSettings(){
    EquipmentGrab::Settings result,candidate;FILE* f=nullptr;
    if(fopen_s(&f,"vr_equipment_grab_sizes.txt","r")||!f)return result;
    const bool valid=EquipmentGrab::ReadSettings(f,candidate);
    fclose(f);if(valid)result=candidate;else InterlockedExchange(&sEquipmentCalibrationStatus,6);
    return result;
}
static bool SaveEquipmentGrabSettings(const EquipmentGrab::Settings& settings){
    if(!EquipmentGrab::Valid(settings))return false;
    FILE* f=nullptr;if(fopen_s(&f,"vr_equipment_grab_sizes.tmp","w")||!f)return false;
    bool ok=EquipmentGrab::WriteSettings(f,settings);
    ok=fclose(f)==0&&ok;
    if(ok&&GetFileAttributesA("vr_equipment_grab_sizes.txt")!=INVALID_FILE_ATTRIBUTES)
        ok=CopyFileA("vr_equipment_grab_sizes.txt","vr_equipment_grab_sizes.bak",FALSE)!=0;
    return ok&&MoveFileExA("vr_equipment_grab_sizes.tmp","vr_equipment_grab_sizes.txt",MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)!=0;
}
