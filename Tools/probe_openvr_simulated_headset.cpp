#include "../ThirdParty/openvr/headers/openvr.h"
#include <cstdio>
#include <cstring>
int main() {
    vr::EVRInitError error=vr::VRInitError_None;
    vr::IVRSystem* system=vr::VR_Init(&error,vr::VRApplication_Background);
    if (!system || error!=vr::VRInitError_None) {
        fprintf(stderr,"OpenVR init failed: %s\n",vr::VR_GetVRInitErrorAsEnglishDescription(error)); return 2;
    }
    char model[256]={},serial[256]={};
    vr::ETrackedPropertyError modelError,serialError;
    system->GetStringTrackedDeviceProperty(0,vr::Prop_ModelNumber_String,model,sizeof(model),&modelError);
    system->GetStringTrackedDeviceProperty(0,vr::Prop_SerialNumber_String,serial,sizeof(serial),&serialError);
    vr::TrackedDevicePose_t poses[vr::k_unMaxTrackedDeviceCount]={};
    system->GetDeviceToAbsoluteTrackingPose(vr::TrackingUniverseStanding,0,poses,vr::k_unMaxTrackedDeviceCount);
    vr::TrackedDevicePose_t raw{};
    system->GetDeviceToAbsoluteTrackingPose(vr::TrackingUniverseRawAndUncalibrated,0,&raw,1);
    printf("rawHmdPosition=%.6f,%.6f,%.6f\n",raw.mDeviceToAbsoluteTracking.m[0][3],raw.mDeviceToAbsoluteTracking.m[1][3],raw.mDeviceToAbsoluteTracking.m[2][3]);
    uint32_t width=0,height=0; system->GetRecommendedRenderTargetSize(&width,&height);
    const bool valid=modelError==vr::TrackedProp_Success && serialError==vr::TrackedProp_Success
        && !strcmp(model,"Null Model Number") && !strcmp(serial,"Null Serial Number")
        && poses[0].bDeviceIsConnected && poses[0].bPoseIsValid && width && height;
    printf("model=%s serial=%s connected=%d poseValid=%d size=%ux%u left=%u right=%u\n",
        model,serial,poses[0].bDeviceIsConnected,poses[0].bPoseIsValid,width,height,
        system->GetTrackedDeviceIndexForControllerRole(vr::TrackedControllerRole_LeftHand),
        system->GetTrackedDeviceIndexForControllerRole(vr::TrackedControllerRole_RightHand));
    vr::VR_Shutdown();
    puts(valid?"PASS: live simulated OpenVR HMD; no game or visual acceptance claimed":"FAIL: unexpected or invalid HMD");
    return valid?0:1;
}
