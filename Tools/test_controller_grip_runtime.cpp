// Compile the exact production provider against a deterministic OpenVR boundary.
// This exercises cache/retry/publication behavior without opening a VR runtime.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <Windows.h>
#include "../ThirdParty/3Dmigoto/DirectX11/ControllerGripPose.h"
#include <cstdio>
#include <cstring>
#include <limits>

static ULONGLONG testTime = 100;
static ULONGLONG TestClock() { return testTime; }
#define GetTickCount64 TestClock
namespace vr {
using TrackedDeviceIndex_t = unsigned;
using VRInputValueHandle_t = unsigned long long;
constexpr unsigned k_unTrackedDeviceIndexInvalid = ~0u;
constexpr unsigned k_unMaxTrackedDeviceCount = 64;
constexpr unsigned k_unTrackedDeviceIndex_Hmd = 0;
constexpr VRInputValueHandle_t k_ulInvalidInputValueHandle = 0;
enum ETrackedPropertyError { TrackedProp_Success, TrackedProp_NotYetAvailable };
enum EVRInputError { VRInputError_None, VRInputError_InvalidHandle };
constexpr unsigned Prop_RenderModelName_String = 1;
constexpr unsigned VRComponentProperty_IsStatic = 1;
constexpr unsigned TrackingResult_Running_OK = 1;
constexpr const char* k_pch_Controller_Component_HandGrip = "handgrip";
constexpr const char* k_pch_Controller_Component_OpenXR_Grip = "openxr_grip";
constexpr const char* k_pch_Controller_Component_OpenXR_HandModel = "openxr_handmodel";
constexpr const char* k_pch_Controller_Component_Tip = "tip";
struct HmdMatrix34_t { float m[3][4]{}; };
struct RenderModel_ControllerMode_State_t {};
struct RenderModel_ComponentState_t {
    HmdMatrix34_t mTrackingToComponentLocal{};
    unsigned uProperties = VRComponentProperty_IsStatic;
};
struct Pose {
    HmdMatrix34_t mDeviceToAbsoluteTracking{};
    bool bDeviceIsConnected = true, bPoseIsValid = true;
    unsigned eTrackingResult = TrackingResult_Running_OK;
};
struct System {
    unsigned properties = 0;
    bool propertyUnavailable = false;
    unsigned GetStringTrackedDeviceProperty(unsigned, unsigned, char* out,
        unsigned size, ETrackedPropertyError* error) {
        ++properties;
        *error = propertyUnavailable ? TrackedProp_NotYetAvailable : TrackedProp_Success;
        if (propertyUnavailable) return 0;
        if (size >= 11) std::memcpy(out, "test_model", 11);
        return 11;
    }
};
struct Input {
    unsigned calls = 0;
    EVRInputError GetInputSourceHandle(const char* path, VRInputValueHandle_t* out) {
        ++calls; *out = std::strstr(path, "left") ? 1 : 2;
        return VRInputError_None;
    }
};
struct Models {
    unsigned census = 0, queries = 0;
    bool hasGrip = true, hasAim = false, hasHandModel = false, queryUnavailable = false;
    bool aimUnavailable = false, malformed = false, dynamic = false;
    bool RenderModelHasComponent(const char*, const char* component) {
        ++census; return (hasGrip && !std::strcmp(component, "handgrip"))
            || (hasAim && !std::strcmp(component, "tip"))
            || (hasHandModel && !std::strcmp(component, "openxr_handmodel"));
    }
    bool GetComponentStateForDevicePath(const char*, const char* component, VRInputValueHandle_t,
        RenderModel_ControllerMode_State_t*, RenderModel_ComponentState_t* out) {
        ++queries;
        if (queryUnavailable || (aimUnavailable && !std::strcmp(component, "tip"))) return false;
        out->mTrackingToComponentLocal.m[0][0] = malformed
            ? std::numeric_limits<float>::quiet_NaN() : 1.f;
        out->mTrackingToComponentLocal.m[1][1] = 1.f;
        out->mTrackingToComponentLocal.m[2][2] = 1.f;
        out->mTrackingToComponentLocal.m[2][3] = .097f;
        out->uProperties = dynamic ? 0 : VRComponentProperty_IsStatic;
        return true;
    }
};
static System system;
static Models models;
static Input input;
static Models* VRRenderModels() { return &models; }
static Input* VRInput() { return &input; }
}
static vr::System* sVRSystem = &vr::system;
static vr::Pose sFrameRenderPoses[64];
static bool sFrameRenderPosesValid = true;
static struct TestGlobals { unsigned frame_no = 100; } globals;
static TestGlobals* G = &globals;
static unsigned testOrigin = 0;
// This fixture uses the default right-dominant controller roles.
static bool PhysicalHandIsLeft(bool support) { return support; }
namespace VRPose { unsigned GetControllerRecenterGeneration() { return testOrigin; } }
#include "../ThirdParty/3Dmigoto/DirectX11/ControllerGripPoseRuntime.inl"
#undef GetTickCount64

static unsigned checks = 0;
static bool require(bool value, const char* message) {
    ++checks;
    if (!value) std::printf("FAIL: %s\n", message);
    return value;
}
static void reset() {
    vr::system = {}; vr::models = {}; vr::input = {};
    sGripComponentSources[0] = {}; sGripComponentSources[1] = {};
    sGripControllerIndices[0] = 1; sGripControllerIndices[1] = 2;
    sFrameRenderPosesValid = true; testOrigin = 0; globals.frame_no = 100; testTime = 100;
    for (auto& pose : sFrameRenderPoses) {
        pose = {}; pose.mDeviceToAbsoluteTracking.m[0][0] = 1.f;
        pose.mDeviceToAbsoluteTracking.m[1][1] = 1.f;
        pose.mDeviceToAbsoluteTracking.m[2][2] = 1.f;
    }
    sFrameRenderPoses[1].mDeviceToAbsoluteTracking.m[0][3] = -.2f;
    sFrameRenderPoses[2].mDeviceToAbsoluteTracking.m[0][3] = .2f;
}
int main() {
    using Space = ControllerGripPose::Space;
    float pose[12]; bool good = true;
    reset(); vr::models.queryUnavailable = true; PublishControllerGripPoses();
    good &= require(!ReadControllerAttachmentPose(true, Space::HandGrip, pose), "unavailable grip must be rejected");
    vr::models.queryUnavailable = false;
    testTime = 500; PublishControllerGripPoses();
    good &= require(vr::models.queries == 2, "failed query must not be retried every frame");
    testTime = 1100; PublishControllerGripPoses();
    good &= require(ReadControllerAttachmentPose(true, Space::HandGrip, pose), "announced grip must recover after transient query failure");
    good &= require(ReadControllerAttachmentPose(false, Space::HandGrip, pose), "both roles must recover without a new device event");
    if (!good) return 1;

    const unsigned queryCount = vr::models.queries, propertyCount = vr::system.properties;
    for (unsigned i = 0; i < 10000; ++i) { ++globals.frame_no; ++testTime; PublishControllerGripPoses(); }
    good &= require(vr::models.queries == queryCount && vr::system.properties == propertyCount,
        "resolved components must stay cached through steady frames");
    good &= require(ReadControllerAttachmentPose(true, Space::HandGrip, pose, true), "coherent head-relative pose must be valid");
    good &= require(std::fabs(pose[3] + .2f) < 1e-7f && std::fabs(pose[11] - .097f) < 1e-7f, "measured translation must survive composition");
    good &= require(!ReadControllerAttachmentPose(true, Space::Aim, pose), "missing grip must not be replaced with aim");
    ++testOrigin;
    good &= require(!ReadControllerAttachmentPose(true, Space::HandGrip, pose), "old-origin sample must reject before publication");
    PublishControllerGripPoses();
    good &= require(ReadControllerAttachmentPose(true, Space::HandGrip, pose), "new-origin sample must qualify immediately");
    sFrameRenderPoses[1].bPoseIsValid = false; PublishControllerGripPoses();
    good &= require(!ReadControllerAttachmentPose(true, Space::HandGrip, pose), "tracking loss must invalidate cached component output");
    good &= require(ReadControllerAttachmentPose(false, Space::HandGrip, pose), "one lost role must not invalidate the other hand");
    sFrameRenderPoses[1].bPoseIsValid = true; PublishControllerGripPoses();
    good &= require(ReadControllerAttachmentPose(true, Space::HandGrip, pose), "tracking recovery must not need component enumeration");
    sFrameRenderPoses[0].bPoseIsValid = false; PublishControllerGripPoses();
    good &= require(!ReadControllerAttachmentPose(true, Space::HandGrip, pose, true), "invalid head must reject head-relative attachment");
    good &= require(ReadControllerAttachmentPose(true, Space::HandGrip, pose), "head failure must preserve valid tracking-space sample");

    reset(); vr::system.propertyUnavailable = true; PublishControllerGripPoses();
    vr::system.propertyUnavailable = false; testTime = 500; PublishControllerGripPoses();
    good &= require(vr::system.properties == 2, "delayed properties must use bounded retry");
    testTime = 1100; PublishControllerGripPoses();
    good &= require(ReadControllerAttachmentPose(true, Space::HandGrip, pose), "delayed model properties must recover");
    reset(); vr::models.hasGrip = false; PublishControllerGripPoses();
    const unsigned noGripCensus = vr::models.census;
    testTime = 100000; PublishControllerGripPoses();
    good &= require(!ReadControllerAttachmentPose(true, Space::HandGrip, pose) && vr::models.census == noGripCensus,
        "unsupported model must retain explicit failure without repeated scans");
    vr::models.hasGrip = true; sGripComponentSources[0].dirty = true;
    PublishControllerGripPoses();
    good &= require(ReadControllerAttachmentPose(true, Space::HandGrip, pose), "model invalidation must resolve new metadata");
    sGripControllerIndices[0] = vr::k_unTrackedDeviceIndexInvalid; PublishControllerGripPoses();
    good &= require(!ReadControllerAttachmentPose(true, Space::HandGrip, pose), "role removal must invalidate publication immediately");
    sGripControllerIndices[0] = 4; PublishControllerGripPoses();
    good &= require(ReadControllerAttachmentPose(true, Space::HandGrip, pose) && sGripPoseSamples[0][0].device == 4,
        "role replacement must resolve the new device");

    reset(); vr::models.hasAim = true; vr::models.aimUnavailable = true;
    PublishControllerGripPoses();
    good &= require(ReadControllerAttachmentPose(true, Space::HandGrip, pose), "optional component failure must preserve resolved grip");
    const unsigned partialQueries = vr::models.queries;
    testTime = 1100; PublishControllerGripPoses();
    good &= require(vr::models.queries == partialQueries + 2,
        "partial retry must query only unresolved advertised components");
    good &= require(ReadControllerAttachmentPose(true, Space::HandGrip, pose), "partial retry must not discard resolved grip");
    vr::models.aimUnavailable = false; testTime = 2100; PublishControllerGripPoses();
    good &= require(ReadControllerAttachmentPose(true, Space::Aim, pose), "optional component must recover independently");
    sGripComponentSources[0].dirty = true; sGripComponentSources[0].retryAfter = 0;
    vr::models.queryUnavailable = true; PublishControllerGripPoses();
    good &= require(!ReadControllerAttachmentPose(true, Space::HandGrip, pose), "device/model event must discard previously resolved chart");
    good &= require(ReadControllerAttachmentPose(false, Space::HandGrip, pose), "device/model event must preserve unaffected role");

    reset(); vr::models.malformed = true; PublishControllerGripPoses();
    good &= require(!ReadControllerAttachmentPose(true, Space::HandGrip, pose), "malformed advertised pose must reject");
    reset(); vr::models.dynamic = true; PublishControllerGripPoses();
    good &= require(!ReadControllerAttachmentPose(true, Space::HandGrip, pose), "animated component must not enter static grip cache");
    // The palm frame may never borrow the grip's axes when absent. Exercise
    // the exact production reader with independent advertised component data.
    reset(); PublishControllerGripPoses();
    good &= require(!ReadControllerAttachmentPose(true, Space::HandModel, pose, true),
        "handgrip-only driver cannot supply a hand-model pose");
    vr::models.hasHandModel = true;
    sGripComponentSources[0].dirty = true; sGripComponentSources[1].dirty = true;
    PublishControllerGripPoses();
    good &= require(ReadControllerAttachmentPose(true, Space::HandModel, pose, true)
        && sGripPoseSamples[0][2].space == Space::HandModel,
        "palm reader must admit its own named component");
    good &= require(ReadControllerAttachmentPose(false, Space::HandModel, pose, true),
        "both roles must publish palm independently");
    ++testOrigin;
    good &= require(!ReadControllerAttachmentPose(true, Space::HandModel, pose, true),
        "palm must reject the old tracking origin");
    PublishControllerGripPoses();
    good &= require(ReadControllerAttachmentPose(true, Space::HandModel, pose, true),
        "palm must recover on first publication after recenter");
    const unsigned palmQueries=vr::models.queries;
    for(unsigned i=0;i<10000;++i){++globals.frame_no;PublishControllerGripPoses();}
    good &= require(vr::models.queries == palmQueries,
        "using palm components must not add per-frame driver queries");
    std::printf("%s %u runtime cache/recovery/origin/tracking checks; 20000 steady frames\n", good ? "PASS" : "FAIL", checks);
    return good ? 0 : 1;
}
