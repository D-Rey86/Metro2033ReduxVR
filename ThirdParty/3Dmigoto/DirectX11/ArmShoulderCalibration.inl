// The existing equipment input owner also owns this temporary fitting mode.
// Load/save on the input path only. Rendering copies two cached floats once.
static SRWLOCK sArmShoulderFitLock=SRWLOCK_INIT;
static HandArmFit::Offset sArmShoulderSaved=HandArmFit::Default(),sArmShoulderPreview=HandArmFit::Default();
static bool sArmShoulderLoaded=false;
static HandArmFit::Drag sArmShoulderDrag;
static void LoadArmShoulderFit() {
    if(sArmShoulderLoaded)return;
    auto fit=HandArmFit::Default();FILE* f=nullptr;
    if(!fopen_s(&f,"vr_ik_shoulder_fit.txt","r")&&f) {
        if(!HandArmFit::Load(f,fit))InterlockedExchange(&sEquipmentCalibrationStatus,14);
        fclose(f);
    }
    AcquireSRWLockExclusive(&sArmShoulderFitLock);
    sArmShoulderSaved=sArmShoulderPreview=fit;
    ReleaseSRWLockExclusive(&sArmShoulderFitLock);sArmShoulderLoaded=true;
}
bool GetArmShoulderFitOffset(float out[2]) {
    if(!out)return false;
    AcquireSRWLockShared(&sArmShoulderFitLock);
    const auto fit=sArmShoulderPreview;
    ReleaseSRWLockShared(&sArmShoulderFitLock);
    out[0]=fit.height;out[1]=fit.depth;return true;
}
bool IsArmShoulderCalibrationActive() {
    return IsEquipmentCalibrationActive()&&InterlockedCompareExchange(&sEquipmentCalibrationKind,0,0)==2;
}
void ToggleArmShoulderCalibration() { InterlockedExchange(&sEquipmentCalibrationCommand,5); }
void ResetArmShoulderFit() { InterlockedExchange(&sEquipmentCalibrationCommand,6); }
static void CancelArmShoulderDrag() {
    sArmShoulderDrag.Cancel();
    AcquireSRWLockExclusive(&sArmShoulderFitLock);sArmShoulderPreview=sArmShoulderSaved;
    ReleaseSRWLockExclusive(&sArmShoulderFitLock);
}
static bool SaveArmShoulderFit(HandArmFit::Offset fit) {
    FILE* f=nullptr;
    if(fopen_s(&f,"vr_ik_shoulder_fit.txt.tmp","w")||!f)return false;
    bool ok=HandArmFit::Save(f,fit);ok=(fclose(f)==0)&&ok;
    return ok&&MoveFileExA("vr_ik_shoulder_fit.txt.tmp","vr_ik_shoulder_fit.txt",
        MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)!=FALSE;
}
static void ResetArmShoulderCalibration() {
    CancelArmShoulderDrag();
    if(SaveArmShoulderFit(HandArmFit::Default())) {
        sArmShoulderSaved=HandArmFit::Default();CancelArmShoulderDrag();InterlockedExchange(&sEquipmentCalibrationStatus,15);
    }else InterlockedExchange(&sEquipmentCalibrationStatus,12);
}
static void UpdateArmShoulderCalibration(const bool grips[2],const EquipmentSnapshot& snapshot,bool usable) {
    const bool tracked[2]={snapshot.leftValid,snapshot.rightValid};
    const EquipmentBody::Point hands[2]={{snapshot.left[3],snapshot.left[7],snapshot.left[11]},
        {snapshot.right[3],snapshot.right[7],snapshot.right[11]}};
    HandArmFit::Offset preview=sArmShoulderSaved;
    const int owner=sArmShoulderDrag.Owner();
    const auto event=sArmShoulderDrag.Update(grips,tracked,snapshot.body,hands,
        usable&&VRMenu::GetSettings().ikArms&&!NativeScriptedHandAssemblyActive()
        &&!NativeScriptedViewmodelActive()&&!IsChargerVisualActive()&&!IsJournalPresented(),sArmShoulderSaved,preview);
    if(event==HandArmFit::Event::Placed) {
        if(SaveArmShoulderFit(preview)) { sArmShoulderSaved=preview;InterlockedExchange(&sEquipmentCalibrationStatus,11); }
        else { preview=sArmShoulderSaved;InterlockedExchange(&sEquipmentCalibrationStatus,12); }
        const unsigned deviceIndex=owner==0?sChargerInputLeftIndex:sHealingInputRightIndex;
        if(sVRSystem&&deviceIndex<vr::k_unMaxTrackedDeviceCount)sVRSystem->TriggerHapticPulse(deviceIndex,0,1500);
    }else if(event==HandArmFit::Event::Cancelled)InterlockedExchange(&sEquipmentCalibrationStatus,13);
    AcquireSRWLockExclusive(&sArmShoulderFitLock);sArmShoulderPreview=preview;
    ReleaseSRWLockExclusive(&sArmShoulderFitLock);
}
