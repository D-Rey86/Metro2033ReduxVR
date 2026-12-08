static SRWLOCK sSharedWeaponCalibrationLock=SRWLOCK_INIT;
static SRWLOCK sSharedWeaponCalibrationSaveLock=SRWLOCK_INIT;
static SharedWeaponCalibration::State sSharedWeaponCalibration;
static volatile LONG sSharedWeaponCalibrationLoaded=0;
static unsigned sSharedWeaponCalibrationRevision=0;
static const std::wstring& SharedWeaponCalibrationPath() {
    static const std::wstring path = [] {
        std::wstring exe(32768, L'\0');
        const auto length = GetModuleFileNameW(nullptr, &exe[0], static_cast<DWORD>(exe.size()));
        if (!length || length >= exe.size()) return std::wstring{};
        const auto separator = exe.find_last_of(L"\\/", length - 1);
        if (separator == std::wstring::npos) return std::wstring{};
        exe.resize(separator + 1);
        return exe + L"vr_weapon_aim_v1.txt";
    }();
    return path;
}
static void LoadSharedWeaponCalibration() {
    if(InterlockedCompareExchange(&sSharedWeaponCalibrationLoaded,0,0))return;
    AcquireSRWLockExclusive(&sSharedWeaponCalibrationLock);
    if(!sSharedWeaponCalibrationLoaded){
        FILE* file=nullptr;
        const auto& path = SharedWeaponCalibrationPath();
        // Read older saves from the launch directory if the game has no local override yet.
        if (!path.empty() && _wfopen_s(&file, path.c_str(), L"r") == ENOENT)
            _wfopen_s(&file, L"vr_weapon_aim_v1.txt", L"r");
        if (file) { sSharedWeaponCalibration.Load(file); fclose(file); }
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
    const auto& path = SharedWeaponCalibrationPath();
    if (path.empty()) return false;
    const auto temporary = path + L"." + std::to_wstring(GetCurrentProcessId()) + L".tmp";
    LoadSharedWeaponCalibration();AcquireSRWLockExclusive(&sSharedWeaponCalibrationSaveLock);
    AcquireSRWLockShared(&sSharedWeaponCalibrationLock);auto next=sSharedWeaponCalibration;
    ReleaseSRWLockShared(&sSharedWeaponCalibrationLock);
    FILE* file=nullptr;bool result=!_wfopen_s(&file, temporary.c_str(), L"w")&&file;
    if(result){
        result=next.Save(file);if(fclose(file)!=0)result=false;
        if(result)result=MoveFileExW(temporary.c_str(), path.c_str(),
            MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)!=FALSE;
        if (!result) DeleteFileW(temporary.c_str());
    }
    if(result){AcquireSRWLockExclusive(&sSharedWeaponCalibrationLock);
        sSharedWeaponCalibration.committed=next.committed;ReleaseSRWLockExclusive(&sSharedWeaponCalibrationLock);}
    ReleaseSRWLockExclusive(&sSharedWeaponCalibrationSaveLock);return result;
}
