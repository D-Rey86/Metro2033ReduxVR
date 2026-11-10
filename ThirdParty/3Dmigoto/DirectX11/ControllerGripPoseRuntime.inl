// Pose producer only. Existing input, rendering and gesture consumers retain
// their paths until their measured model-to-grip mounts are qualified.
static vr::TrackedDeviceIndex_t sGripControllerIndices[2] = {
    vr::k_unTrackedDeviceIndexInvalid, vr::k_unTrackedDeviceIndexInvalid };
struct GripComponentSource {
    vr::TrackedDeviceIndex_t device = vr::k_unTrackedDeviceIndexInvalid;
    vr::VRInputValueHandle_t path = vr::k_ulInvalidInputValueHandle;
    bool dirty = true;
    ULONGLONG retryAfter = 0;
    char model[1024] = {};
    ControllerGripPose::Component components[4];
};
static GripComponentSource sGripComponentSources[2];
static SRWLOCK sGripPoseLock = SRWLOCK_INIT;
static ControllerGripPose::Sample sGripPoseSamples[2][4];
static vr::HmdMatrix34_t sGripPoseHead{};
static bool sGripPoseHeadValid = false;
static const ControllerGripPose::Space kGripSpaces[4] = {
    ControllerGripPose::Space::HandGrip, ControllerGripPose::Space::OpenXRGrip,
    ControllerGripPose::Space::HandModel, ControllerGripPose::Space::Aim };
static const char* const kGripComponentNames[4] = {
    vr::k_pch_Controller_Component_HandGrip, vr::k_pch_Controller_Component_OpenXR_Grip,
    vr::k_pch_Controller_Component_OpenXR_HandModel, vr::k_pch_Controller_Component_Tip };

static void ResolveGripComponents(unsigned hand) {
    auto& source = sGripComponentSources[hand];
    const auto device = sGripControllerIndices[hand];
    if (source.device != device) {
        source.device = device; source.dirty = true; source.retryAfter = 0;
#if defined(METRO_VR_GAMEPLAY_PROMPTS)
        sPromptControllerStyles[hand].store(VRGameplayPrompt::Controller::Generic, std::memory_order_relaxed);
#endif
    }
    if (!source.dirty) return;
    const ULONGLONG now = GetTickCount64();
    if (source.retryAfter && now < source.retryAfter) return;
    // A device/model invalidation discards every old chart. A retry of an
    // advertised but temporarily unavailable component keeps the other static
    // charts already measured for this same device/model.
    const bool retrying = source.retryAfter != 0;
    if (!retrying)
        for (auto& component : source.components) component = ControllerGripPose::Component{};
    source.retryAfter = 0; source.dirty = false;
    if (!sVRSystem || device >= vr::k_unMaxTrackedDeviceCount) return;
    vr::ETrackedPropertyError error = vr::TrackedProp_Success;
    const unsigned required = sVRSystem->GetStringTrackedDeviceProperty(device,
        vr::Prop_RenderModelName_String, source.model, sizeof(source.model), &error);
    if (error != vr::TrackedProp_Success || !required || required > sizeof(source.model) || !source.model[0]) {
        // Properties can arrive after activation. Resolve again at most once
        // per second until available, then only after explicit invalidation.
        source.dirty = true; source.retryAfter = now + 1000; return;
    }
#if defined(METRO_VR_GAMEPLAY_PROMPTS)
    sPromptControllerStyles[hand].store(VRGameplayPrompt::FromRenderModel(source.model), std::memory_order_relaxed);
#endif
    auto* models = vr::VRRenderModels(); auto* input = vr::VRInput();
    if (!models || !input) { source.dirty = true; source.retryAfter = now + 1000; return; }
    if (source.path == vr::k_ulInvalidInputValueHandle && input->GetInputSourceHandle(
        PhysicalHandIsLeft(hand == 0) ? "/user/hand/left" : "/user/hand/right",
        &source.path) != vr::VRInputError_None) {
        source.path = vr::k_ulInvalidInputValueHandle;
        source.dirty = true; source.retryAfter = now + 1000; return;
    }
    vr::RenderModel_ControllerMode_State_t mode{};
    for (unsigned i = 0; i < 4; ++i) {
        if (source.components[i].ready) continue;
        if (!models->RenderModelHasComponent(source.model, kGripComponentNames[i])) continue;
        vr::RenderModel_ComponentState_t component{};
        if (models->GetComponentStateForDevicePath(source.model, kGripComponentNames[i],
            source.path, &mode, &component)) source.components[i].Store(kGripSpaces[i],
                &component.mTrackingToComponentLocal.m[0][0],
                (component.uProperties & vr::VRComponentProperty_IsStatic) != 0);
        else {
            // Metadata can precede a driver's component state. Without this
            // bounded retry, one failed startup query lasts until an unrelated
            // device event, even after the driver can supply the measured pose.
            source.dirty = true; source.retryAfter = now + 1000;
        }
    }
}
static void PublishControllerGripPoses() {
    ControllerGripPose::Sample next[2][4];
    const unsigned origin = VRPose::GetControllerRecenterGeneration();
    for (unsigned hand = 0; hand < 2; ++hand) {
        ResolveGripComponents(hand);
        const auto device = sGripControllerIndices[hand];
        if (device >= vr::k_unMaxTrackedDeviceCount || !sFrameRenderPosesValid) continue;
        const auto& raw = sFrameRenderPoses[device];
        for (unsigned i = 0; i < 4; ++i) next[hand][i].Store(sGripComponentSources[hand].components[i],
            &raw.mDeviceToAbsoluteTracking.m[0][0], raw.bDeviceIsConnected,
            raw.bPoseIsValid && raw.eTrackingResult == vr::TrackingResult_Running_OK,
            device, G->frame_no, origin);
    }
    AcquireSRWLockExclusive(&sGripPoseLock);
    std::memcpy(sGripPoseSamples, next, sizeof(next));
    sGripPoseHead = sFrameRenderPoses[vr::k_unTrackedDeviceIndex_Hmd].mDeviceToAbsoluteTracking;
    sGripPoseHeadValid = sFrameRenderPosesValid
        && sFrameRenderPoses[vr::k_unTrackedDeviceIndex_Hmd].bPoseIsValid
        && sFrameRenderPoses[vr::k_unTrackedDeviceIndex_Hmd].bDeviceIsConnected;
    ReleaseSRWLockExclusive(&sGripPoseLock);
}
static bool ReadControllerAttachmentPose(bool left, ControllerGripPose::Space space, float out[12], bool headRelative = false) {
    if (!out) return false;
    unsigned index = 4;
    for (unsigned i = 0; i < 4; ++i) if (kGripSpaces[i] == space) { index = i; break; }
    if (index == 4) return false;
    AcquireSRWLockShared(&sGripPoseLock);
    const auto sample = sGripPoseSamples[left ? 0 : 1][index];
    const auto head = sGripPoseHead;
    const bool headValid = sGripPoseHeadValid;
    ReleaseSRWLockShared(&sGripPoseLock);
    if (!sample.Get(G->frame_no, VRPose::GetControllerRecenterGeneration(), space, out)) return false;
    if (!headRelative) return true;
    float inverse[12];
    if (!headValid || !ControllerGripPose::Rigid(&head.m[0][0])
        || !NativeVisualReplay::MountInverse(&head.m[0][0], inverse)) return false;
    NativeVisualReplay::MountMultiply(inverse, out, out);
    return ControllerGripPose::Rigid(out);
}
