// Loaded on the existing input path. Rendering only copies cached matrices.
static SRWLOCK sGripCalibrationLock=SRWLOCK_INIT;
static SRWLOCK sGripCalibrationSaveLock=SRWLOCK_INIT;
// Existing grip fits are also used for equipment, gun mounts and contact.
static ControllerGripCalibration::State sGripCalibration;
static ControllerGripCalibration::State sEmptyHandFit;
static std::atomic<unsigned> sEmptyHandRoles{0};
static std::atomic<bool> sEmptyFitEnabled[2]{};
static void RefreshEmptyFit(unsigned physical) {
    const auto& fit=sEmptyHandFit.preview[physical];
    bool changed=false;
    for(int i=0;i<3;++i)changed|=fit.position[i]!=0.f||fit.rotation[i]!=0.f;
    sEmptyFitEnabled[physical].store(changed,std::memory_order_relaxed);
}
static const char* const kEmptyHandFile="vr_empty_hand_fit_v1.txt";
static volatile LONG sGripCalibrationLoaded=0;
static volatile LONG sGripHandAppliedFrame[2]={-1,-1};
static const char* const kGripCalibrationFile="vr_controller_hand_palm_v2.txt";
static void LoadGripCalibration() {
    if(InterlockedCompareExchange(&sGripCalibrationLoaded,0,0))return;
    AcquireSRWLockExclusive(&sGripCalibrationLock);
    if(!sGripCalibrationLoaded) {
        FILE* file=nullptr;
        if(!fopen_s(&file,kGripCalibrationFile,"r") && file) {
            sGripCalibration.Load(file);std::fclose(file);
        }
        if(!fopen_s(&file,kEmptyHandFile,"r") && file) {
            sEmptyHandFit.Load(file);std::fclose(file);
            RefreshEmptyFit(0);RefreshEmptyFit(1);
        }
        InterlockedExchange(&sGripCalibrationLoaded,1);
    }
    ReleaseSRWLockExclusive(&sGripCalibrationLock);
}
static bool GripHandApplied(bool left) {
    if(!left && !VRPose::IsNativePrimaryEmptyForFreeHand())return false;
    if(VRPose::IsChargerVisualActive() || VRPose::IsJournalPresented()
        || VRMenu::GetSettings().gamepadMode)return false;
    const unsigned frame=unsigned(InterlockedCompareExchange(&sGripHandAppliedFrame[left?0:1],0,0));
    return frame!=~0u && frame<=G->frame_no && G->frame_no-frame<=2;
}
static bool ReadGripCalibration(bool left,float position[3],float rotationDegrees[3]) {
    LoadGripCalibration();
    AcquireSRWLockShared(&sGripCalibrationLock);
    const auto offset=sGripCalibration.preview[PhysicalHandIsLeft(left)?0:1];
    ReleaseSRWLockShared(&sGripCalibrationLock);
    if(position)std::memcpy(position,offset.position,sizeof(offset.position));
    if(rotationDegrees)for(unsigned i=0;i<3;++i)rotationDegrees[i]=offset.rotation[i]*57.2957795131f;
    return true;
}
static bool AdjustGripCalibration(bool left,bool angular,int axis,float delta) {
    LoadGripCalibration();
    AcquireSRWLockExclusive(&sGripCalibrationLock);
    const bool result=sGripCalibration.preview[PhysicalHandIsLeft(left)?0:1].Adjust(angular,axis,angular?delta*.01745329251994329577f:delta);
    ReleaseSRWLockExclusive(&sGripCalibrationLock);return result;
}
static bool SaveGripCalibration(bool left,bool empty=false) {
    LoadGripCalibration();
    const unsigned physical=(empty?left:PhysicalHandIsLeft(left))?0:1;
    auto& state=empty?sEmptyHandFit:sGripCalibration;
    const char* temp=empty?"vr_empty_hand_fit_v1.txt.tmp":"vr_controller_hand_palm_v2.txt.tmp";
    AcquireSRWLockExclusive(&sGripCalibrationSaveLock);
    AcquireSRWLockShared(&sGripCalibrationLock);
    // Snapshot the other committed hand and only this hand's preview.
    ControllerGripCalibration::Offset next[2]={state.committed[0],state.committed[1]};
    next[physical]=state.preview[physical];
    ReleaseSRWLockShared(&sGripCalibrationLock);
    FILE* file=nullptr;
    bool result=!fopen_s(&file,temp,"w") && file;
    if(result) {
        result=ControllerGripCalibration::Write(file,next);
        if(std::fclose(file)!=0)result=false;
        if(result)result=MoveFileExA(temp,empty?kEmptyHandFile:kGripCalibrationFile,
            MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)!=FALSE;
    }
    if(result) {
        AcquireSRWLockExclusive(&sGripCalibrationLock);
        state.committed[physical]=next[physical];
        ReleaseSRWLockExclusive(&sGripCalibrationLock);
    }
    ReleaseSRWLockExclusive(&sGripCalibrationSaveLock);return result;
}
static bool ApplyGripCalibration(bool left,const float pose[12],float out[12]) {
    AcquireSRWLockShared(&sGripCalibrationLock);
    const auto offset=sGripCalibration.preview[PhysicalHandIsLeft(left)?0:1];
    ReleaseSRWLockShared(&sGripCalibrationLock);
    return offset.Apply(pose,out);
}
