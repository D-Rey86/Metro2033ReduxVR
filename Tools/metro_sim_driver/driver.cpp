// Development-only synthetic controllers. Never install in a normal SteamVR registry.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <Windows.h>
#pragma warning(push)
#pragma warning(disable:4100) // Valve's default virtual implementations intentionally ignore parameters.
#include <openvr_driver.h>
#pragma warning(pop)
#include <mutex>
#include "Control.h"
#if defined(METRO_SIM_HEADSET_FIXTURE)
#include "HeadsetFixture.h"
#endif

namespace {
class Controller final : public vr::ITrackedDeviceServerDriver {
    vr::TrackedDeviceIndex_t index_ = vr::k_unTrackedDeviceIndexInvalid;
    vr::ETrackedControllerRole role_;
    vr::VRInputComponentHandle_t buttons_[4]{}, trigger_{}, tx_{}, ty_{}, haptic_{};
#if defined(METRO_SIM_ANALOG_GRIP)
    vr::VRInputComponentHandle_t grip_{};
#endif
    std::mutex mutex_;
    metro_sim::Control control_;
    uint64_t nextFrame_ = 0;
public:
    explicit Controller(vr::ETrackedControllerRole role) : role_(role),
        control_((GetTickCount64() << 16) ^ GetCurrentProcessId() ^ static_cast<unsigned>(role)) {}
    const char* Serial() const { return role_ == vr::TrackedControllerRole_LeftHand ? "MetroSim-Left-v1" : "MetroSim-Right-v1"; }
    vr::EVRInitError Activate(uint32_t index) override {
        index_ = index;
        auto* props = vr::VRProperties();
        const auto container = props->TrackedDeviceToPropertyContainer(index);
        props->SetStringProperty(container, vr::Prop_ModelNumber_String, "Metro test controller v1");
        props->SetStringProperty(container, vr::Prop_SerialNumber_String, Serial());
        props->SetStringProperty(container, vr::Prop_TrackingSystemName_String, "metro_sim");
        props->SetInt32Property(container, vr::Prop_ControllerRoleHint_Int32, role_);
        props->SetStringProperty(container, vr::Prop_ControllerType_String, "metro_sim");
#if defined(METRO_SIM_RENDERMODEL_TOUCH)
        props->SetStringProperty(container, vr::Prop_RenderModelName_String,
            role_ == vr::TrackedControllerRole_LeftHand ? "oculus_cv1_controller_left" : "oculus_cv1_controller_right");
#elif defined(METRO_SIM_RENDERMODEL_INDEX)
        props->SetStringProperty(container, vr::Prop_RenderModelName_String,
            role_ == vr::TrackedControllerRole_LeftHand ? "valve_controller_knu_1_0_left" : "valve_controller_knu_1_0_right");
#elif defined(METRO_SIM_RENDERMODEL_VIVE)
        props->SetStringProperty(container, vr::Prop_RenderModelName_String, "vr_controller_vive_1_5");
#endif
#if defined(METRO_SIM_ANALOG_GRIP)
        props->SetStringProperty(container, vr::Prop_InputProfilePath_String, "{metro_sim}/input/analog_profile.json");
        props->SetInt32Property(container,vr::Prop_Axis2Type_Int32,vr::k_eControllerAxis_Trigger);
#else
        props->SetStringProperty(container, vr::Prop_InputProfilePath_String, "{metro_sim}/input/profile.json");
#endif
        props->SetInt32Property(container, vr::Prop_Axis0Type_Int32, vr::k_eControllerAxis_TrackPad);
        props->SetInt32Property(container, vr::Prop_Axis1Type_Int32, vr::k_eControllerAxis_Trigger);
        props->SetUint64Property(container, vr::Prop_SupportedButtons_Uint64,
            vr::ButtonMaskFromId(vr::k_EButton_A) | vr::ButtonMaskFromId(vr::k_EButton_ApplicationMenu) |
            vr::ButtonMaskFromId(vr::k_EButton_Grip) | vr::ButtonMaskFromId(vr::k_EButton_SteamVR_Touchpad) |
            vr::ButtonMaskFromId(vr::k_EButton_SteamVR_Trigger));
        auto* input = vr::VRDriverInput();
        const char* paths[] = {"/input/a/click", "/input/application_menu/click", "/input/grip/click", "/input/trackpad/click"};
        bool ok = true;
        for (unsigned i = 0; i < 4; ++i)
            ok &= input->CreateBooleanComponent(container, paths[i], &buttons_[i]) == vr::VRInputError_None;
        ok &= input->CreateScalarComponent(container, "/input/trigger/value", &trigger_, vr::VRScalarType_Absolute, vr::VRScalarUnits_NormalizedOneSided) == vr::VRInputError_None;
#if defined(METRO_SIM_ANALOG_GRIP)
        ok &= input->CreateScalarComponent(container,"/input/grip/value",&grip_,vr::VRScalarType_Absolute,vr::VRScalarUnits_NormalizedOneSided)==vr::VRInputError_None;
#endif
        ok &= input->CreateScalarComponent(container, "/input/trackpad/x", &tx_, vr::VRScalarType_Absolute, vr::VRScalarUnits_NormalizedTwoSided) == vr::VRInputError_None;
        ok &= input->CreateScalarComponent(container, "/input/trackpad/y", &ty_, vr::VRScalarType_Absolute, vr::VRScalarUnits_NormalizedTwoSided) == vr::VRInputError_None;
        ok &= input->CreateHapticComponent(container, "/output/haptic", &haptic_) == vr::VRInputError_None;
        if (!ok) { index_ = vr::k_unTrackedDeviceIndexInvalid; return vr::VRInitError_Driver_Failed; }
        return vr::VRInitError_None;
    }
    void Deactivate() override { index_ = vr::k_unTrackedDeviceIndexInvalid; }
    void EnterStandby() override {}
    void* GetComponent(const char*) override { return nullptr; }
    void DebugRequest(const char* request, char* response, uint32_t size) override {
        if (!size) return;
        std::lock_guard<std::mutex> lock(mutex_);
        if (request && !strcmp(request, "status")) {
            snprintf(response, size, "metro_sim_v1 %llu %llu", control_.Session(), control_.Sequence());
        } else if(request&&!strcmp(request,"capabilities")) {
#if defined(METRO_SIM_ANALOG_GRIP)
            snprintf(response,size,"metro_sim_caps_1 analog_grip=1");
#else
            snprintf(response,size,"metro_sim_caps_1 analog_grip=0");
#endif
        } else {
            snprintf(response, size, "%s", control_.Apply(request, GetTickCount64()) ? "ok" : "rejected");
        }
    }
    vr::DriverPose_t PoseFrom(const metro_sim::Pose& position,bool tracking) const {
        vr::DriverPose_t pose{};
        pose.qWorldFromDriverRotation.w = pose.qDriverFromHeadRotation.w = pose.qRotation.w = 1;
        // Deterministic tracking-space test fixture, not a user calibration/gesture transform.
        pose.vecPosition[0] = role_ == vr::TrackedControllerRole_LeftHand ? -0.2 : 0.2;
        // Measured null HMD raw origin is (0,0,0), not floor-space y=1.7.
        // Intentional fixture: hands 35cm below and 40cm forward of that head.
        // This does not modify any Metro hand/watch/capsule calibration.
        pose.vecPosition[1] = -0.35;
        pose.vecPosition[2] = -0.4;
        if(position.valid){
            pose.vecPosition[0]=position.x;pose.vecPosition[1]=position.y;pose.vecPosition[2]=position.z;
            const double cy=std::cos(position.yaw*.5),sy=std::sin(position.yaw*.5);
            const double cp=std::cos(position.pitch*.5),sp=std::sin(position.pitch*.5);
            const double cr=std::cos(position.roll*.5),sr=std::sin(position.roll*.5);
            // OpenVR axes; compose yaw(Y), pitch(X), roll(Z).
            pose.qRotation.w=cy*cp*cr+sy*sp*sr;
            pose.qRotation.x=cy*sp*cr+sy*cp*sr;
            pose.qRotation.y=sy*cp*cr-cy*sp*sr;
            pose.qRotation.z=cy*cp*sr-sy*sp*cr;
        }
        pose.deviceIsConnected = true;
        pose.poseIsValid = tracking;
        pose.result = tracking ? vr::TrackingResult_Running_OK : vr::TrackingResult_Running_OutOfRange;
        return pose;
    }
    vr::DriverPose_t GetPose() override {
        std::lock_guard<std::mutex> lock(mutex_);
        const auto now=GetTickCount64();
        return PoseFrom(control_.ReadPose(now),control_.ReadTracking(now));
    }
    void Frame() {
        if (index_ == vr::k_unTrackedDeviceIndexInvalid) return;
        const auto now = GetTickCount64();
        if (now < nextFrame_) return;
        std::unique_lock<std::mutex> lock(mutex_, std::try_to_lock);
        if (!lock.owns_lock()) return; // Never block vrserver's main loop.
        const auto state = control_.Read(now);
        const auto position = control_.ReadPose(now);
        const bool tracking=control_.ReadTracking(now);
        lock.unlock();
        nextFrame_ = now + 10;
        auto* input = vr::VRDriverInput();
        for (unsigned i = 0; i < 4; ++i) input->UpdateBooleanComponent(buttons_[i], (state.buttons & (1u << i)) != 0, 0);
        input->UpdateScalarComponent(trigger_, state.trigger, 0);
#if defined(METRO_SIM_ANALOG_GRIP)
        input->UpdateScalarComponent(grip_,state.grip,0);
#endif
        input->UpdateScalarComponent(tx_, state.x, 0);
        input->UpdateScalarComponent(ty_, state.y, 0);
        const auto pose = PoseFrom(position,tracking);
        vr::VRServerDriverHost()->TrackedDevicePoseUpdated(index_, pose, sizeof(pose));
    }
};
class Provider final : public vr::IServerTrackedDeviceProvider {
    Controller left_{vr::TrackedControllerRole_LeftHand}, right_{vr::TrackedControllerRole_RightHand};
#if defined(METRO_SIM_HEADSET_FIXTURE)
    HeadsetFixture headset_;
#endif
public:
    vr::EVRInitError Init(vr::IVRDriverContext* context) override {
        VR_INIT_SERVER_DRIVER_CONTEXT(context);
        char forced[64]{};
        vr::VRSettings()->GetString("steamvr", "forcedDriver", forced, sizeof(forced));
        if (!vr::VRSettings()->GetBool("driver_metro_sim", "enable"))
            return vr::VRInitError_Driver_Failed;
#if defined(METRO_SIM_HEADSET_FIXTURE)
        if(strcmp(forced,"metro_sim") || !vr::VRSettings()->GetBool("driver_metro_sim","enableHeadsetFixture"))
            return vr::VRInitError_Driver_Failed;
        if(!vr::VRServerDriverHost()->TrackedDeviceAdded(HeadsetFixture::Serial(),vr::TrackedDeviceClass_HMD,&headset_))
            return vr::VRInitError_Driver_Failed;
#else
        if (strcmp(forced, "null")) return vr::VRInitError_Driver_Failed;
#endif
        if (!vr::VRServerDriverHost()->TrackedDeviceAdded(left_.Serial(), vr::TrackedDeviceClass_Controller, &left_) ||
            !vr::VRServerDriverHost()->TrackedDeviceAdded(right_.Serial(), vr::TrackedDeviceClass_Controller, &right_))
            return vr::VRInitError_Driver_Failed;
        return vr::VRInitError_None;
    }
    void Cleanup() override {
        left_.Deactivate(); right_.Deactivate();
#if defined(METRO_SIM_HEADSET_FIXTURE)
        headset_.Deactivate();
#endif
        VR_CLEANUP_SERVER_DRIVER_CONTEXT();
    }
    const char* const* GetInterfaceVersions() override { return vr::k_InterfaceVersions; }
    void RunFrame() override {
#if defined(METRO_SIM_HEADSET_FIXTURE)
        headset_.Frame();
#endif
        left_.Frame(); right_.Frame();
        vr::VREvent_t event{};
        for (unsigned i = 0; i < 64 && vr::VRServerDriverHost()->PollNextEvent(&event, sizeof(event)); ++i) {}
    }
    bool ShouldBlockStandbyMode() override { return false; }
    void EnterStandby() override {}
    void LeaveStandby() override {}
} provider;
}
extern "C" __declspec(dllexport) void* HmdDriverFactory(const char* version, int* error) {
    if (version && !strcmp(version, vr::IServerTrackedDeviceProvider_Version)) return &provider;
    if (error) *error = vr::VRInitError_Init_InterfaceNotFound;
    return nullptr;
}
