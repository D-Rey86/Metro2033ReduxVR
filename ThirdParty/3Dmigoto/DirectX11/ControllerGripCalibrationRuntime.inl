// Loaded on the existing input path. Rendering only copies cached matrices.
static SRWLOCK sGripCalibrationLock=SRWLOCK_INIT;
static SRWLOCK sGripCalibrationSaveLock=SRWLOCK_INIT;
// Existing grip fits are also used for equipment, gun mounts and contact.
static ControllerGripCalibration::State sGripCalibration;
static std::atomic<unsigned> sEmptyHandRoles{0};
static std::atomic<bool> sEmptyFitEnabled[2]{};
static volatile LONG sGripCalibrationLoaded=0;
static volatile LONG sGripHandAppliedFrame[2]={-1,-1};
static const wchar_t* const kHandFile=L"vr_hand_fit_v1.txt";

struct PhysicalHandFit {
    HandCalibration::Fit preview,committed;
    ControllerGripCalibration::Offset legacyEmpty;
    float empty[12]={1,0,0,0,0,1,0,0,0,0,1,0};
};
static PhysicalHandFit sHandFits[2];
// Imported profiles predate the shared palm origin. Preserve their exact positions.
static bool sImportedHandProfile=false;
static SharedWeaponCalibration::Offset sLegacyGun=SharedWeaponCalibration::Defaults();
static const auto sDefaultGun=SharedWeaponCalibration::Defaults();
static std::atomic<unsigned> sHandRevision{0};

// Called only at load or edit, under the exclusive grip lock.
static void RefreshHandFit(unsigned physical) {
    auto& hand=sHandFits[physical];
    const auto& edit=hand.preview.edit;
    const bool useLegacy=!hand.preview.defaults && HandCalibration::Changed(hand.legacyEmpty);
    const auto palmEdit=hand.preview.frame==HandCalibration::Frame::Palm
        ?edit:ControllerGripCalibration::Offset{};
    if(useLegacy)NativeVisualReplay::MountMultiply(palmEdit.local,hand.legacyEmpty.local,hand.empty);
    else std::memcpy(hand.empty,palmEdit.local,sizeof(hand.empty));
    sEmptyFitEnabled[physical].store(useLegacy||HandCalibration::Changed(edit),std::memory_order_release);
    ++sHandRevision;
}

static void LoadGripCalibration() {
    if(InterlockedCompareExchange(&sGripCalibrationLoaded,0,0))return;
    AcquireSRWLockExclusive(&sGripCalibrationLock);
    if(!sGripCalibrationLoaded) {
        if(FILE* file=OpenHandFit(L"vr_controller_hand_palm_v2.txt",true)){
            sImportedHandProfile=sGripCalibration.Load(file);std::fclose(file);
        }
        if(FILE* file=OpenHandFit(L"vr_weapon_aim_v1.txt",true)){
            sImportedHandProfile=SharedWeaponCalibration::Read(file,sLegacyGun)||sImportedHandProfile;std::fclose(file);
        }
        if(FILE* file=OpenHandFit(L"vr_empty_hand_fit_v1.txt",true)){
            ControllerGripCalibration::Offset old[2];
            if(ControllerGripCalibration::Read(file,old)){
                sImportedHandProfile=true;
                for(unsigned i=0;i<2;++i)sHandFits[i].legacyEmpty=old[i];
            }
            std::fclose(file);
        }
        if(FILE* file=OpenHandFit(kHandFile,false)){
            HandCalibration::Fit fits[2];
            if(HandCalibration::Read(file,fits))
                for(unsigned i=0;i<2;++i)sHandFits[i].preview=sHandFits[i].committed=fits[i];
            std::fclose(file);
        }
        RefreshHandFit(0);RefreshHandFit(1);
        InterlockedExchange(&sGripCalibrationLoaded,1);
    }
    ReleaseSRWLockExclusive(&sGripCalibrationLock);
}

// Commit a frozen pose only after the replace succeeds. Failed previews stay
// editable, and the other hand's uncommitted changes never leak into a save.
static bool PersistHandFit(unsigned physical,const HandCalibration::Fit* solved=nullptr) {
    LoadGripCalibration();
    const auto& directory=HandFitDirectory();
    if(directory.empty()||physical>=2)return false;
    const auto path=directory+kHandFile;
    const auto temp=path+L".tmp";
    AcquireSRWLockExclusive(&sGripCalibrationSaveLock);
    AcquireSRWLockShared(&sGripCalibrationLock);
    HandCalibration::Fit next[2]={sHandFits[0].committed,sHandFits[1].committed};
    next[physical]=solved?*solved:sHandFits[physical].preview;
    ReleaseSRWLockShared(&sGripCalibrationLock);
    FILE* file=nullptr;
    bool result=!_wfopen_s(&file,temp.c_str(),L"w")&&file;
    if(result){
        result=HandCalibration::Write(file,next);
        if(std::fclose(file)!=0)result=false;
        if(result)result=MoveFileExW(temp.c_str(),path.c_str(),
            MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)!=FALSE;
        if(!result)DeleteFileW(temp.c_str());
    }
    if(result){
        AcquireSRWLockExclusive(&sGripCalibrationLock);
        auto& hand=sHandFits[physical];
        hand.committed=next[physical];
        if(solved){hand.preview=*solved;RefreshHandFit(physical);}
        ReleaseSRWLockExclusive(&sGripCalibrationLock);
    }
    ReleaseSRWLockExclusive(&sGripCalibrationSaveLock);
    return result;
}
static bool GripHandApplied(bool left) {
    if(!left && !VRPose::IsNativePrimaryEmptyForFreeHand())return false;
    if(VRPose::IsChargerVisualActive() || VRPose::IsJournalPresented()
        || VRMenu::GetSettings().gamepadMode)return false;
    const unsigned frame=unsigned(InterlockedCompareExchange(&sGripHandAppliedFrame[left?0:1],0,0));
    return frame!=~0u && frame<=G->frame_no && G->frame_no-frame<=2;
}
static bool ApplyGripCalibration(bool left,const float pose[12],float out[12]) {
    AcquireSRWLockShared(&sGripCalibrationLock);
    const auto offset=sGripCalibration.preview[PhysicalHandIsLeft(left)?0:1];
    ReleaseSRWLockShared(&sGripCalibrationLock);
    return offset.Apply(pose,out);
}
