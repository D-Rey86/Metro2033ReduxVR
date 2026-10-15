static SRWLOCK sSharedWeaponCalibrationLock=SRWLOCK_INIT;
static SRWLOCK sSharedWeaponCalibrationSaveLock=SRWLOCK_INIT;
static SharedWeaponCalibration::State sSharedWeaponCalibration;
static volatile LONG sSharedWeaponCalibrationLoaded=0;
static unsigned sSharedWeaponCalibrationRevision=0;
static const char* const kSharedWeaponCalibrationFile="vr_weapon_palm_v1.txt";
static void LoadSharedWeaponCalibration() {
    if(InterlockedCompareExchange(&sSharedWeaponCalibrationLoaded,0,0))return;
    AcquireSRWLockExclusive(&sSharedWeaponCalibrationLock);
    if(!sSharedWeaponCalibrationLoaded){
        FILE* file=nullptr;
        if(!fopen_s(&file,kSharedWeaponCalibrationFile,"r")&&file){sSharedWeaponCalibration.Load(file);fclose(file);}
        InterlockedExchange(&sSharedWeaponCalibrationLoaded,1);
    }
    ReleaseSRWLockExclusive(&sSharedWeaponCalibrationLock);
}
static SharedWeaponCalibration::Offset SharedWeaponOffset(unsigned* revision=nullptr) {
    AcquireSRWLockShared(&sSharedWeaponCalibrationLock);
    const auto value=sSharedWeaponCalibration.preview;
    if(revision)*revision=sSharedWeaponCalibrationRevision;
    ReleaseSRWLockShared(&sSharedWeaponCalibrationLock);return value;
}
static bool ReadSharedWeaponCalibration(float position[3],float degrees[3]) {
    LoadSharedWeaponCalibration();const auto value=SharedWeaponOffset();
    if(position)memcpy(position,value.position,sizeof(value.position));
    if(degrees)for(unsigned i=0;i<3;++i)degrees[i]=value.rotation[i]*57.2957795131f;
    return true;
}
static bool AdjustSharedWeaponCalibration(bool angular,int axis,float delta) {
    LoadSharedWeaponCalibration();
    AcquireSRWLockExclusive(&sSharedWeaponCalibrationLock);
    const bool result=sSharedWeaponCalibration.preview.Adjust(angular,axis,angular?delta*.01745329251994329577f:delta);
    if(result)++sSharedWeaponCalibrationRevision;
    ReleaseSRWLockExclusive(&sSharedWeaponCalibrationLock);return result;
}
static bool SaveSharedWeaponCalibration() {
    LoadSharedWeaponCalibration();AcquireSRWLockExclusive(&sSharedWeaponCalibrationSaveLock);
    AcquireSRWLockShared(&sSharedWeaponCalibrationLock);auto next=sSharedWeaponCalibration;
    ReleaseSRWLockShared(&sSharedWeaponCalibrationLock);
    FILE* file=nullptr;bool result=!fopen_s(&file,"vr_weapon_palm_v1.txt.tmp","w")&&file;
    if(result){
        result=next.Save(file);if(fclose(file)!=0)result=false;
        if(result)result=MoveFileExA("vr_weapon_palm_v1.txt.tmp",kSharedWeaponCalibrationFile,
            MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)!=FALSE;
    }
    if(result){AcquireSRWLockExclusive(&sSharedWeaponCalibrationLock);
        sSharedWeaponCalibration.committed=next.committed;ReleaseSRWLockExclusive(&sSharedWeaponCalibrationLock);}
    ReleaseSRWLockExclusive(&sSharedWeaponCalibrationSaveLock);return result;
}
