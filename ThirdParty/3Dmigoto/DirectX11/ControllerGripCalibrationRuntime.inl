// Loaded on the existing input path. Rendering only copies cached matrices.
static SRWLOCK sGripCalibrationLock=SRWLOCK_INIT;
static SRWLOCK sGripCalibrationSaveLock=SRWLOCK_INIT;
static ControllerGripCalibration::State sGripCalibration;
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
static bool SaveGripCalibration(bool left) {
    LoadGripCalibration();
    const unsigned physical=PhysicalHandIsLeft(left)?0:1;
    AcquireSRWLockExclusive(&sGripCalibrationSaveLock);
    AcquireSRWLockShared(&sGripCalibrationLock);
    auto next=sGripCalibration;
    ReleaseSRWLockShared(&sGripCalibrationLock);
    FILE* file=nullptr;
    bool result=!fopen_s(&file,"vr_controller_hand_palm_v2.txt.tmp","w") && file;
    if(result) {
        result=next.Save(file,physical);
        if(std::fclose(file)!=0)result=false;
        if(result)result=MoveFileExA("vr_controller_hand_palm_v2.txt.tmp",kGripCalibrationFile,
            MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)!=FALSE;
    }
    if(result) {
        AcquireSRWLockExclusive(&sGripCalibrationLock);
        sGripCalibration.committed[physical]=next.committed[physical];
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
