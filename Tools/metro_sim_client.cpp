#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <Windows.h>
#include <TlHelp32.h>
#include "../ThirdParty/openvr/headers/openvr.h"
#include <cstdio>
#include <cstring>
#include <cmath>
#include <cstdlib>
#include <vector>
#include <io.h>
#include <d3d11.h>
#include <dxgi.h>
#include <wrl/client.h>
#include "metro_sim_mirror.h"

// Minimal real scene submission for foreground-only input tests. Not a visual/performance test.
class ProbeScene {
    Microsoft::WRL::ComPtr<ID3D11Device> device_;
    Microsoft::WRL::ComPtr<ID3D11DeviceContext> context_;
    Microsoft::WRL::ComPtr<ID3D11Texture2D> texture_;
public:
    bool Start(vr::IVRSystem* system) {
        int32_t adapterIndex = -1;
        system->GetDXGIOutputInfo(&adapterIndex);
        Microsoft::WRL::ComPtr<IDXGIFactory1> factory;
        Microsoft::WRL::ComPtr<IDXGIAdapter> adapter;
        if (adapterIndex < 0 || FAILED(CreateDXGIFactory1(IID_PPV_ARGS(&factory))) ||
            FAILED(factory->EnumAdapters(static_cast<UINT>(adapterIndex), &adapter)) ||
            FAILED(D3D11CreateDevice(adapter.Get(), D3D_DRIVER_TYPE_UNKNOWN, nullptr, 0, nullptr, 0,
                D3D11_SDK_VERSION, &device_, nullptr, &context_))) return false;
        D3D11_TEXTURE2D_DESC desc{};
        desc.Width = desc.Height = 16; desc.MipLevels = desc.ArraySize = 1;
        desc.Format = DXGI_FORMAT_R8G8B8A8_UNORM; desc.SampleDesc.Count = 1;
        desc.BindFlags = D3D11_BIND_SHADER_RESOURCE | D3D11_BIND_RENDER_TARGET;
        Microsoft::WRL::ComPtr<ID3D11RenderTargetView> view;
        if (FAILED(device_->CreateTexture2D(&desc, nullptr, &texture_)) ||
            FAILED(device_->CreateRenderTargetView(texture_.Get(), nullptr, &view))) return false;
        const float color[4] = {0.08f, 0.08f, 0.08f, 1};
        context_->ClearRenderTargetView(view.Get(), color);
        context_->Flush();
        return true;
    }
    bool Frame() {
        if (!texture_) return true;
        auto* compositor = vr::VRCompositor();
        vr::TrackedDevicePose_t poses[vr::k_unMaxTrackedDeviceCount]{};
        const auto wait = compositor->WaitGetPoses(poses, vr::k_unMaxTrackedDeviceCount, nullptr, 0);
        vr::Texture_t texture{texture_.Get(), vr::TextureType_DirectX, vr::ColorSpace_Gamma};
        const auto left = compositor->Submit(vr::Eye_Left, &texture);
        const auto right = compositor->Submit(vr::Eye_Right, &texture);
        compositor->PostPresentHandoff();
        if (wait || left || right) { printf("Scene frame errors wait=%d left=%d right=%d\n", wait, left, right); return false; }
        return true;
    }
};

bool Identity(vr::IVRSystem* system, vr::TrackedDeviceIndex_t index, const char* expected) {
    char serial[128]{};
    vr::ETrackedPropertyError error;
    system->GetStringTrackedDeviceProperty(index, vr::Prop_SerialNumber_String, serial, sizeof(serial), &error);
    return error == vr::TrackedProp_Success && !strcmp(serial, expected);
}
bool Set(vr::TrackedDeviceIndex_t index, unsigned buttons, float trigger, float x, float y, unsigned ttl) {
    char response[256]{}, request[256]{};
    vr::VRDebug()->DriverDebugRequest(index, "status", response, sizeof(response));
    unsigned long long session = 0, seq = 0;
    if (sscanf_s(response, "metro_sim_v1 %llu %llu", &session, &seq) != 2) {
        printf("Invalid controller status: %s\n", response); return false;
    }
    snprintf(request, sizeof(request), "set %llu %llu %u %u %.6f %.6f %.6f", session, seq+1, ttl, buttons, trigger, x, y);
    vr::VRDebug()->DriverDebugRequest(index, request, response, sizeof(response));
    if (strcmp(response, "ok")) { printf("Rejected: %s\n", response); return false; }
    return true;
}
bool Read(vr::IVRSystem* system, vr::TrackedDeviceIndex_t index, vr::VRControllerState_t& state) {
    return system->GetControllerState(index, &state, sizeof(state));
}
bool SetPose(vr::TrackedDeviceIndex_t index,float x,float y,float z,float yaw,unsigned ttl) {
    char response[256]{},request[256]{};
    vr::VRDebug()->DriverDebugRequest(index,"status",response,sizeof(response));
    unsigned long long session=0,seq=0;
    if(sscanf_s(response,"metro_sim_v1 %llu %llu",&session,&seq)!=2)return false;
    snprintf(request,sizeof(request),"pose %llu %llu %u %.6f %.6f %.6f %.6f",session,seq+1,ttl,x,y,z,yaw);
    vr::VRDebug()->DriverDebugRequest(index,request,response,sizeof(response));
    return !strcmp(response,"ok");
}
bool SetGrip(vr::TrackedDeviceIndex_t index,float pressure,unsigned buttons,unsigned ttl){
    if(!std::isfinite(pressure)||pressure<0||pressure>1||buttons>15||ttl<1||ttl>1000)return false;
    char response[256]{},request[256]{};
    vr::VRDebug()->DriverDebugRequest(index,"capabilities",response,sizeof(response));
    if(std::strcmp(response,"metro_sim_caps_1 analog_grip=1"))return false;
    vr::VRDebug()->DriverDebugRequest(index,"status",response,sizeof(response));
    unsigned long long session=0,sequence=0;
    if(sscanf_s(response,"metro_sim_v1 %llu %llu",&session,&sequence)!=2)return false;
    snprintf(request,sizeof(request),"set-grip %llu %llu %u %u 0 0 0 %.9g",session,sequence+1,ttl,buttons,pressure);
    vr::VRDebug()->DriverDebugRequest(index,request,response,sizeof(response));return !std::strcmp(response,"ok");
}
void Print(vr::IVRSystem* system, vr::TrackedDeviceIndex_t index) {
    vr::VRControllerState_t state{};
    const bool read = Read(system, index, state);
    vr::TrackedDevicePose_t poses[vr::k_unMaxTrackedDeviceCount]{};
    system->GetDeviceToAbsoluteTrackingPose(vr::TrackingUniverseRawAndUncalibrated, 0, poses, vr::k_unMaxTrackedDeviceCount);
    char response[256]{};
    vr::VRDebug()->DriverDebugRequest(index, "status", response, sizeof(response));
    printf("index=%u connected=%d poseValid=%d xyz=%.3f,%.3f,%.3f state=%d buttons=%llu axis0=%.3f,%.3f trigger=%.3f protocol=%s\n",
        index, poses[index].bDeviceIsConnected, poses[index].bPoseIsValid,
        poses[index].mDeviceToAbsoluteTracking.m[0][3], poses[index].mDeviceToAbsoluteTracking.m[1][3], poses[index].mDeviceToAbsoluteTracking.m[2][3],
        read, state.ulButtonPressed, state.rAxis[0].x, state.rAxis[0].y, state.rAxis[1].x, response);
}
int Run(int argc, char** argv, vr::IVRSystem* system) {
    // SteamVR removes idle controllers from active hand-role selection while
    // retaining their connected device/serial. Address our exact private devices,
    // not the temporary active-role map. Never accept duplicate or wrong-role IDs.
    vr::TrackedDeviceIndex_t left = vr::k_unTrackedDeviceIndexInvalid, right = left;
    unsigned leftCount = 0, rightCount = 0;
    for (vr::TrackedDeviceIndex_t i = 1; i < vr::k_unMaxTrackedDeviceCount; ++i) {
        if (!system->IsTrackedDeviceConnected(i) || system->GetTrackedDeviceClass(i) != vr::TrackedDeviceClass_Controller) continue;
        vr::ETrackedPropertyError error;
        const auto hint = system->GetInt32TrackedDeviceProperty(i, vr::Prop_ControllerRoleHint_Int32, &error);
        if (error != vr::TrackedProp_Success) continue;
        if (Identity(system, i, "MetroSim-Left-v1") && hint == vr::TrackedControllerRole_LeftHand) { left = i; ++leftCount; }
        if (Identity(system, i, "MetroSim-Right-v1") && hint == vr::TrackedControllerRole_RightHand) { right = i; ++rightCount; }
    }
    if (!Identity(system, 0, "Null Serial Number") || left >= vr::k_unMaxTrackedDeviceCount || right >= vr::k_unMaxTrackedDeviceCount ||
        leftCount != 1 || rightCount != 1 || !vr::VRDebug()) {
        printf("REFUSED: not the isolated null-HMD/MetroSim controller pair; roles left=%u right=%u\n", left, right);
        for (vr::TrackedDeviceIndex_t i = 0; i < vr::k_unMaxTrackedDeviceCount; ++i) {
            if (!system->IsTrackedDeviceConnected(i)) continue;
            char serial[128]{}; vr::ETrackedPropertyError error;
            system->GetStringTrackedDeviceProperty(i, vr::Prop_SerialNumber_String, serial, sizeof(serial), &error);
            printf("device=%u class=%d serial=%s error=%d role=%d\n", i, system->GetTrackedDeviceClass(i), serial, error, system->GetControllerRoleForTrackedDeviceIndex(i));
        }
        return 2;
    }
    Print(system, left); Print(system, right);
    if(argc==5&&!strcmp(argv[1],"grip-capture")){
        const auto index=!strcmp(argv[2],"left")?left:!strcmp(argv[2],"right")?right:vr::k_unTrackedDeviceIndexInvalid;
        char* end=nullptr;const float pressure=std::strtof(argv[3],&end);
        if(index==vr::k_unTrackedDeviceIndexInvalid||!end||*end||end==argv[3]
            ||!std::isfinite(pressure)||pressure<0||pressure>1
            ||GetFileAttributesA(argv[4])!=INVALID_FILE_ATTRIBUTES
            ||!system->IsInputAvailable()||system->ShouldApplicationPause())return 2;
        // Only the exact private pair accepted above can receive this bounded
        // input/pose. No lease survives for more than one second.
        if(!SetPose(index,index==left?-.2f:.2f,-.1f,-.4f,0,1000))return 2;
        if(!SetGrip(index,pressure,0,1000))return 2;
        Sleep(250);vr::VRControllerState_t state{};
        const bool measured=Read(system,index,state)&&std::isfinite(state.rAxis[2].x)
            &&std::fabs(state.rAxis[2].x-pressure)<.00001f;
        const int result=measured?CaptureMirror(system,vr::Eye_Left,argv[4]):2;
        Set(index,0,0,0,0,1);Sleep(1100);
        printf("Grip capture requested=%.9g observed=%.9g buttons=%llu measured=%d; no headset acceptance\n",
            pressure,state.rAxis[2].x,state.ulButtonPressed,measured);
        return result;
    }
    if(argc==4&&!strcmp(argv[1],"grip-sweep")){
        const auto index=!strcmp(argv[2],"left")?left:!strcmp(argv[2],"right")?right:vr::k_unTrackedDeviceIndexInvalid;
        if(index==vr::k_unTrackedDeviceIndexInvalid||GetFileAttributesA(argv[3])!=INVALID_FILE_ATTRIBUTES)return 2;
        vr::ETrackedPropertyError propertyError=vr::TrackedProp_Success;
        if(system->GetInt32TrackedDeviceProperty(index,vr::Prop_Axis2Type_Int32,&propertyError)!=vr::k_eControllerAxis_Trigger||propertyError)return 2;
        struct Row{float requested=0,observed=0;unsigned long long buttons=0;bool read=false;};
        std::vector<Row> rows;rows.reserve(42);bool accepted=true;
        for(unsigned step=0;step<42&&accepted;++step){
            const float fraction=(step<=20?step:41-step)/20.f;
            if(!SetGrip(index,fraction,0,250)){accepted=false;break;}
            Sleep(100);vr::VRControllerState_t state{};const bool read=Read(system,index,state);
            rows.push_back({fraction,state.rAxis[2].x,state.ulButtonPressed,read});
            accepted=read&&std::isfinite(state.rAxis[2].x)&&std::fabs(state.rAxis[2].x-fraction)<.00001f;
        }
        Set(index,0,0,0,0,1);Sleep(350);
        vr::VRControllerState_t neutral{};const bool expired=Read(system,index,neutral)&&neutral.rAxis[2].x==0;
        const HANDLE handle=CreateFileA(argv[3],GENERIC_WRITE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);
        if(handle==INVALID_HANDLE_VALUE)return 2;
        const int descriptor=_open_osfhandle(reinterpret_cast<intptr_t>(handle),0);
        if(descriptor<0){CloseHandle(handle);return 2;}
        FILE*file=_fdopen(descriptor,"w");if(!file){_close(descriptor);return 2;}
        fprintf(file,"{\"accepted\":%s,\"neutral\":%s,\"device\":%u,\"scope\":\"Private analog-grip SDK bridge only; no physical-controller or Metro visual acceptance\",\"samples\":[",accepted?"true":"false",expired?"true":"false",index);
        for(size_t i=0;i<rows.size();++i)fprintf(file,"%s{\"requested\":%.9g,\"observed\":%.9g,\"buttons\":%llu,\"read\":%s}",i?",":"",rows[i].requested,rows[i].observed,rows[i].buttons,rows[i].read?"true":"false");
        fputs("]}\n",file);const bool clean=!ferror(file);const bool closed=fclose(file)==0;
        printf("Analog sweep accepted=%d neutral=%d samples=%zu; no headset acceptance\n",accepted,expired,rows.size());return accepted&&expired&&clean&&closed?0:2;
    }
    if(argc==3&&!strcmp(argv[1],"equipment-capture")){
        // Bounded private-controller modifier only, no inventory mutation.
        if(!system->IsInputAvailable()||system->ShouldApplicationPause())return 2;
        if(!Set(left,0,1,0,0,1000))return 2;
        for(unsigned n=0;n<4;++n){Sleep(750);if(!Set(left,0,1,0,0,1000))return 2;}
        const int result=CaptureMirror(system,vr::Eye_Left,argv[2]);
        Set(left,0,0,0,0,1);return result;
    }
    if(argc==4&&!strcmp(argv[1],"capture")){
        if(strcmp(argv[2],"left")&&strcmp(argv[2],"right"))return 2;
        return CaptureMirror(system,!strcmp(argv[2],"left")?vr::Eye_Left:vr::Eye_Right,argv[3]);
    }
    if (argc == 1 || (argc == 2 && !strcmp(argv[1], "status"))) return 0;
    if(argc==2&&!strcmp(argv[1],"pose-selftest")){
        if(!SetPose(left,.05f,-.66f,-.18f,.4f,500))return 2;
        Sleep(100);
        vr::TrackedDevicePose_t poses[vr::k_unMaxTrackedDeviceCount]{};
        system->GetDeviceToAbsoluteTrackingPose(vr::TrackingUniverseRawAndUncalibrated,0,poses,vr::k_unMaxTrackedDeviceCount);
        const auto&m=poses[left].mDeviceToAbsoluteTracking;
        const bool moved=poses[left].bPoseIsValid&&fabs(m.m[0][3]-.05f)<.002f
            &&fabs(m.m[1][3]+.66f)<.002f&&fabs(m.m[2][3]+.18f)<.002f
            &&fabs(m.m[0][0]-cos(.4f))<.002f&&fabs(m.m[0][2]-sin(.4f))<.002f;
        Sleep(550);
        system->GetDeviceToAbsoluteTrackingPose(vr::TrackingUniverseRawAndUncalibrated,0,poses,vr::k_unMaxTrackedDeviceCount);
        const auto&r=poses[left].mDeviceToAbsoluteTracking;
        const bool expired=poses[left].bPoseIsValid&&fabs(r.m[0][3]+.2f)<.002f
            &&fabs(r.m[1][3]+.35f)<.002f&&fabs(r.m[2][3]+.4f)<.002f&&fabs(r.m[0][0]-1.f)<.002f;
        printf("Pose moved=%d expired_to_fixture=%d (not a game test)\n",moved,expired);
        return moved&&expired?0:2;
    }
    if(argc==2&&!strcmp(argv[1],"charger-grab")){
        // Caller must first verify actual Metro gameplay/holstered state. This
        // bounded fixture exercises the existing 18cm waist-pull interaction.
        if(!system->IsInputAvailable()||system->ShouldApplicationPause())return 2;
        vr::VRControllerState_t ls{};
        if(!Read(system,left,ls)||ls.ulButtonPressed||ls.rAxis[1].x!=0)return 2;
        vr::TrackedDevicePose_t poses[vr::k_unMaxTrackedDeviceCount]{};
        system->GetDeviceToAbsoluteTrackingPose(vr::TrackingUniverseRawAndUncalibrated,0,poses,vr::k_unMaxTrackedDeviceCount);
        const auto&h=poses[0].mDeviceToAbsoluteTracking;
        const float length=sqrtf(h.m[0][0]*h.m[0][0]+h.m[2][0]*h.m[2][0]);
        if(!poses[0].bPoseIsValid||length<.001f)return 2;
        const float rx=h.m[0][0]/length,rz=h.m[2][0]/length;
        const float x=h.m[0][3]+rx*.05f+rz*.18f,y=h.m[1][3]-.66f,z=h.m[2][3]+rz*.05f-rx*.18f;
        bool ok=SetPose(left,x,y,z,0,1000);
        if(ok){Sleep(150);ok=Set(left,4,0,0,0,1000);}
        if(ok){Sleep(150);ok=SetPose(left,x,y+.25f,z,0,1000);}
        if(ok){Sleep(400);ok=Set(left,0,0,0,0,1);}
        // Hold the lifted pose long enough to observe native draw/held readiness.
        for(unsigned n=0;ok&&n<3;++n){ok=SetPose(left,x,y+.25f,z,0,750);if(ok)Sleep(400);}
        Set(left,0,0,0,0,1);
        Sleep(800); // Every pose/input lease has expired even after partial failure.
        const bool neutral=Read(system,left,ls)&&!ls.ulButtonPressed&&ls.rAxis[1].x==0;
        Print(system,left);
        printf("Bounded waist grab sent=%d neutral=%d; native outcome requires harness/image evidence\n",ok,neutral);
        return ok&&neutral?0:2;
    }
    if(argc==2&&!strcmp(argv[1],"pause-menu")){
        // Existing Metro mapping: left trigger modifier + right stick click.
        // Both leases expire without this process; never send to real devices.
        if(!system->IsInputAvailable()||system->ShouldApplicationPause())return 2;
        vr::VRControllerState_t ls{},rs{};
        if(!Read(system,left,ls)||!Read(system,right,rs)||ls.ulButtonPressed||rs.ulButtonPressed
            ||ls.rAxis[1].x!=0||rs.rAxis[1].x!=0)return 2;
        // Legacy bindings initialize asynchronously for background clients.
        // Observe both halves of the chord, renewing only bounded leases.
        bool modifier=false,sent=false;
        for(unsigned n=0;n<10&&!modifier;++n){
            if(!Set(left,0,1,0,0,1000))break;
            Sleep(150);
            const bool l=Read(system,left,ls),r=Read(system,right,rs);
            modifier=l&&r&&ls.rAxis[1].x==1;
        }
        for(unsigned n=0;modifier&&n<8&&!sent;++n){
            if(!Set(left,0,1,0,0,1000)||!Set(right,8,0,0,0,1000))break;
            Sleep(150);
            const bool l=Read(system,left,ls),r=Read(system,right,rs);
            sent=l&&r&&ls.rAxis[1].x==1
                &&(rs.ulButtonPressed&vr::ButtonMaskFromId(vr::k_EButton_SteamVR_Touchpad))!=0;
        }
        Sleep(250);Set(left,0,0,0,0,1);Set(right,0,0,0,0,1);Sleep(350);
        const bool neutral=Read(system,left,ls)&&Read(system,right,rs)
            &&!ls.ulButtonPressed&&!rs.ulButtonPressed&&ls.rAxis[1].x==0&&rs.rAxis[1].x==0;
        Print(system,left);Print(system,right);
        printf("Pause chord sent=%d neutral=%d; inspect game menu before further action\n",sent,neutral);
        return sent&&neutral?0:2;
    }
    if (argc == 3 && !strcmp(argv[1], "standby-rendering")) {
        char registry[4096]{};
        if (!GetEnvironmentVariableA("VR_PATHREG_OVERRIDE", registry, sizeof(registry))) {
            puts("REFUSED: explicit private registry required"); return 2;
        }
        if (strcmp(argv[2], "on") && strcmp(argv[2], "off")) return 2;
        vr::EVRSettingsError error = vr::VRSettingsError_None;
        const bool pause = vr::VRSettings()->GetBool("power", "pauseCompositorOnStandby", &error);
        if (error) return 2;
        printf("Private pauseCompositorOnStandby before=%d\n", pause);
        vr::VRSettings()->SetBool("power", "pauseCompositorOnStandby", !strcmp(argv[2], "off"), &error);
        printf("Settings result=%d\n", error);
        return error ? 1 : 0;
    }
    if (argc == 4 && !strcmp(argv[1], "pulse")) {
        const auto index = !strcmp(argv[2], "left") ? left : !strcmp(argv[2], "right") ? right : vr::k_unTrackedDeviceIndexInvalid;
        unsigned buttons = 0; float trigger = 0, x = 0, y = 0;
        if (!strcmp(argv[3], "a")) buttons = 1;
        else if (!strcmp(argv[3], "menu")) buttons = 2;
        else if (!strcmp(argv[3], "grip")) buttons = 4;
        else if (!strcmp(argv[3], "stick")) buttons = 8;
        else if (!strcmp(argv[3], "trigger")) trigger = 1;
        else if (!strcmp(argv[3], "up")) y = 1;
        else if (!strcmp(argv[3], "down")) y = -1;
        else if (!strcmp(argv[3], "left")) x = -1;
        else if (!strcmp(argv[3], "right")) x = 1;
        else { puts("Unknown pulse control"); return 2; }
        if (index == vr::k_unTrackedDeviceIndexInvalid || !Set(index, buttons, trigger, x, y, 300)) return 2;
        Sleep(450);
        puts("Bounded pulse sent; inspect the target game to verify the action.");
        Print(system, index);
        return 0;
    }
    if (argc != 2 || (strcmp(argv[1], "selftest") && strcmp(argv[1], "selftest-scene"))) { puts("Usage: metro_sim_client [status|selftest|selftest-scene]"); return 2; }
    ProbeScene scene;
    if (!strcmp(argv[1], "selftest-scene") && !scene.Start(system)) { puts("FAIL: scene graphics initialization"); return 1; }
    // Discriminate asynchronous binding readiness from the client's event-pump dependency.
    const auto readinessStart = GetTickCount64();
    while (GetTickCount64() - readinessStart < 1000) Sleep(10);
    puts("Before event pump (after 1 second binding grace):");
    Print(system, left); Print(system, right);
    bool ready = false;
    while (GetTickCount64() - readinessStart < 5000) {
        if (!scene.Frame()) return 1;
        vr::VREvent_t event{};
        for (unsigned i = 0; i < 64 && system->PollNextEvent(&event, sizeof(event)); ++i) {}
        vr::VRControllerState_t ls{}, rs{};
        if (Read(system, left, ls) && Read(system, right, rs)) { ready = true; break; }
        Sleep(10);
    }
    printf("After event pump: inputAvailable=%d dashboard=%d pause=%d activity=%d calibration=%d\n",
        system->IsInputAvailable(), vr::VROverlay()->IsDashboardVisible(), system->ShouldApplicationPause(),
        system->GetTrackedDeviceActivityLevel(0), vr::VRChaperone()->GetCalibrationState()); Print(system, left); Print(system, right);
    if (!ready && !strcmp(argv[1], "selftest-scene")) {
        auto* compositor = vr::VRCompositor();
        if (compositor) {
            printf("Before compositor frame: focusPid=%u thisPid=%lu\n", compositor->GetCurrentSceneFocusProcess(), GetCurrentProcessId());
            vr::TrackedDevicePose_t poses[vr::k_unMaxTrackedDeviceCount]{};
            const auto frameError = compositor->WaitGetPoses(poses, vr::k_unMaxTrackedDeviceCount, nullptr, 0);
            printf("After WaitGetPoses: error=%d focusPid=%u inputAvailable=%d\n", frameError, compositor->GetCurrentSceneFocusProcess(), system->IsInputAvailable());
            vr::VRControllerState_t ls{}, rs{};
            ready = Read(system, left, ls) && Read(system, right, rs);
            Print(system, left); Print(system, right);
        }
    }
    if (!ready) { puts("FAIL: no legacy input readiness; no buttons sent"); return 1; }
    const uint64_t mask = vr::ButtonMaskFromId(vr::k_EButton_A) | vr::ButtonMaskFromId(vr::k_EButton_ApplicationMenu) |
        vr::ButtonMaskFromId(vr::k_EButton_Grip) | vr::ButtonMaskFromId(vr::k_EButton_SteamVR_Touchpad) | vr::ButtonMaskFromId(vr::k_EButton_SteamVR_Trigger);
    for (auto index : {left, right}) {
        if (!Set(index, 15, 1, -0.5f, 0.75f, 1000)) return 1;
        bool observed = false;
        const auto start = GetTickCount64();
        while (GetTickCount64() - start < 850) {
            if (!scene.Frame()) return 1;
            vr::VREvent_t event{};
            for (unsigned i = 0; i < 64 && system->PollNextEvent(&event, sizeof(event)); ++i) {}
            vr::VRControllerState_t state{};
            if (Read(system, index, state) && (state.ulButtonPressed & mask) == mask &&
                fabsf(state.rAxis[0].x + 0.5f) < 0.01f && fabsf(state.rAxis[0].y - 0.75f) < 0.01f && state.rAxis[1].x > 0.99f) { observed = true; break; }
            Sleep(10);
        }
        Print(system, index);
        // Deliberately send no release: prove the driver expires unattended input.
        while (GetTickCount64() - start < 1250) { if (!scene.Frame()) return 1; Sleep(10); }
        vr::VREvent_t event{};
        for (unsigned i = 0; i < 64 && system->PollNextEvent(&event, sizeof(event)); ++i) {}
        vr::VRControllerState_t released{};
        const bool neutral = Read(system, index, released) && released.ulButtonPressed == 0 && released.rAxis[0].x == 0 && released.rAxis[0].y == 0 && released.rAxis[1].x == 0;
        Print(system, index);
        if (!observed || !neutral) { puts("FAIL: legacy mapping or automatic release not observed"); return 1; }
    }
    puts("PASS: both controllers' legacy buttons/axes and automatic neutral timeout observed; no Metro acceptance claimed");
    return 0;
}
int main(int argc, char** argv) {
    if (argc == 2 && (!strcmp(argv[1], "selftest") || !strcmp(argv[1], "selftest-scene"))) {
        HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
        if (snapshot == INVALID_HANDLE_VALUE) return 2;
        PROCESSENTRY32W entry{}; entry.dwSize = sizeof(entry);
        bool game = false;
        for (BOOL ok = Process32FirstW(snapshot, &entry); ok; ok = Process32NextW(snapshot, &entry))
            if (!_wcsicmp(entry.szExeFile, L"metro.exe")) game = true;
        CloseHandle(snapshot);
        if (game) { puts("REFUSED: close Metro before the standalone selftest"); return 2; }
    }
    vr::EVRInitError error = vr::VRInitError_None;
    const bool scene = argc == 2 && !strcmp(argv[1], "selftest-scene");
    auto* system = vr::VR_Init(&error, scene ? vr::VRApplication_Scene : vr::VRApplication_Background);
    if (!system || error != vr::VRInitError_None) { printf("OpenVR init: %s\n", vr::VR_GetVRInitErrorAsEnglishDescription(error)); return 2; }
    const int result = Run(argc, argv, system);
    vr::VR_Shutdown();
    return result;
}
