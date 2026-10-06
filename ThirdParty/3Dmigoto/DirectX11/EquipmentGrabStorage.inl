static EquipmentGrab::Settings LoadEquipmentGrabSettings(){
    EquipmentGrab::Settings result,candidate;FILE* f=nullptr;
    if(fopen_s(&f,"vr_equipment_grab_sizes.txt","r")||!f)return result;
    unsigned version=0;bool valid=fscanf_s(f,"METRO_GRAB_SIZES %u",&version)==1&&version==1;
    for(unsigned i=0;i<EquipmentLayout::Count&&valid;++i){unsigned id=~0u;
        valid=fscanf_s(f," %u",&id)==1&&id==i;
        for(unsigned a=0;a<3&&valid;++a)valid=fscanf_s(f," %f",&candidate.scale[i][a])==1;
    }
    if(valid){int c;do{c=fgetc(f);}while(c!=EOF&&isspace(c));valid=c==EOF&&EquipmentGrab::Valid(candidate);}
    fclose(f);if(valid)result=candidate;else InterlockedExchange(&sEquipmentCalibrationStatus,6);
    return result;
}
static bool SaveEquipmentGrabSettings(const EquipmentGrab::Settings& settings){
    if(!EquipmentGrab::Valid(settings))return false;
    FILE* f=nullptr;if(fopen_s(&f,"vr_equipment_grab_sizes.tmp","w")||!f)return false;
    bool ok=fprintf(f,"METRO_GRAB_SIZES 1\n")>0;
    for(unsigned i=0;i<EquipmentLayout::Count;++i)
        ok=(fprintf(f,"%u %.9g %.9g %.9g\n",i,settings.scale[i][0],settings.scale[i][1],settings.scale[i][2])>0)&&ok;
    ok=fclose(f)==0&&ok;
    if(ok&&GetFileAttributesA("vr_equipment_grab_sizes.txt")!=INVALID_FILE_ATTRIBUTES)
        ok=CopyFileA("vr_equipment_grab_sizes.txt","vr_equipment_grab_sizes.bak",FALSE)!=0;
    return ok&&MoveFileExA("vr_equipment_grab_sizes.tmp","vr_equipment_grab_sizes.txt",MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)!=0;
}
