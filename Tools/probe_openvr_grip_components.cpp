// Read-only pose/component census. Never launches a runtime, submits frames,
// sends input, consumes events, or changes an action manifest/binding.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <Windows.h>
#include <TlHelp32.h>
#include "../ThirdParty/openvr/headers/openvr.h"
#include <cstdio>
#include <cstring>

static void quote(FILE* f, const char* text) {
    std::fputc('"', f);
    for (; *text; ++text) {
        const unsigned char c = static_cast<unsigned char>(*text);
        if (c == '"' || c == '\\') std::fputc('\\', f);
        if (c < 32) std::fprintf(f, "\\u%04x", c);
        else std::fputc(c, f);
    }
    std::fputc('"', f);
}
static void matrix(FILE* f, const vr::HmdMatrix34_t& m) {
    std::fputc('[', f);
    for (unsigned r = 0; r < 3; ++r) for (unsigned c = 0; c < 4; ++c)
        std::fprintf(f, "%s%.9g", r || c ? "," : "", m.m[r][c]);
    std::fputc(']', f);
}
int main(int argc, char** argv) {
    if (argc != 3 || (std::strcmp(argv[1], "private") && std::strcmp(argv[1], "normal"))
        || GetFileAttributesA(argv[2]) != INVALID_FILE_ATTRIBUTES) return 2;
    const bool isolated = !std::strcmp(argv[1], "private");
    if (bool(GetEnvironmentVariableA("VR_PATHREG_OVERRIDE", nullptr, 0)) != isolated) return 2;
    HANDLE census = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (census == INVALID_HANDLE_VALUE) return 2;
    PROCESSENTRY32W entry{}; entry.dwSize = sizeof(entry); unsigned servers = 0;
    for (BOOL have = Process32FirstW(census, &entry); have; have = Process32NextW(census, &entry))
        if (!_wcsicmp(entry.szExeFile, L"vrserver.exe")) ++servers;
    CloseHandle(census);
    if (servers != 1) { std::puts("REFUSED: runtime must already be running"); return 2; }
    vr::EVRInitError error{};
    auto* system = vr::VR_Init(&error, vr::VRApplication_Background);
    if (!system || error) return 3;
    char serial[256]{}; vr::ETrackedPropertyError propertyError{};
    system->GetStringTrackedDeviceProperty(0, vr::Prop_SerialNumber_String, serial, sizeof(serial), &propertyError);
    if ((propertyError != vr::TrackedProp_Success) ||
        (!std::strcmp(serial, "Null Serial Number") != isolated)) { vr::VR_Shutdown(); return 2; }
    auto* models = vr::VRRenderModels(); auto* input = vr::VRInput();
    if (!models || !input) { vr::VR_Shutdown(); return 3; }
    vr::VRInputValueHandle_t paths[2]{};
    const vr::EVRInputError pathErrors[2] = {
        input->GetInputSourceHandle("/user/hand/left", &paths[0]),
        input->GetInputSourceHandle("/user/hand/right", &paths[1]) };
    FILE* f = nullptr;
    if (fopen_s(&f, argv[2], "wx")) { vr::VR_Shutdown(); return 3; }
    std::fprintf(f, "{\"private\":%s,\"hmdSerial\":", isolated ? "true" : "false"); quote(f, serial);
    std::fprintf(f, ",\"pathErrors\":[%d,%d],\"devices\":[", pathErrors[0], pathErrors[1]);
    bool comma = false;
    for (unsigned i = 1; i < vr::k_unMaxTrackedDeviceCount; ++i) {
        if (!system->IsTrackedDeviceConnected(i) || system->GetTrackedDeviceClass(i) != vr::TrackedDeviceClass_Controller) continue;
        char name[1024]{}, type[256]{};
        system->GetStringTrackedDeviceProperty(i, vr::Prop_RenderModelName_String, name, sizeof(name), &propertyError);
        const int modelError = propertyError;
        system->GetStringTrackedDeviceProperty(i, vr::Prop_ControllerType_String, type, sizeof(type));
        std::fprintf(f, "%s{\"index\":%u,\"role\":%d,\"modelError\":%d,\"model\":", comma ? "," : "", i, system->GetControllerRoleForTrackedDeviceIndex(i), modelError);
        quote(f, name); std::fputs(",\"type\":", f); quote(f, type); std::fputc('}', f); comma = true;
    }
    std::fputs("],\"models\":[", f); comma = false;
    // One bounded discovery pass only; this is a developer probe, not a render callback.
    const unsigned count = models->GetRenderModelCount();
    if (count > 1024) { std::fclose(f); vr::VR_Shutdown(); return 4; }
    for (unsigned i = 0; i < count; ++i) {
        char name[1024]{};
        const unsigned needed = models->GetRenderModelName(i, name, sizeof(name));
        if (!needed || needed > sizeof(name)) continue;
        const char* components[] = { vr::k_pch_Controller_Component_OpenXR_Grip,
            vr::k_pch_Controller_Component_HandGrip, vr::k_pch_Controller_Component_OpenXR_HandModel,
            vr::k_pch_Controller_Component_OpenXR_Aim, vr::k_pch_Controller_Component_Tip };
        bool interesting = false;
        for (auto* component : components) interesting |= models->RenderModelHasComponent(name, component);
        if (!interesting) continue;
        std::fprintf(f, "%s{\"name\":", comma ? "," : ""); quote(f, name); std::fputs(",\"components\":[", f);
        bool componentComma = false;
        for (auto* component : components) {
            if (!models->RenderModelHasComponent(name, component)) continue;
            for (unsigned hand = 0; hand < 2; ++hand) {
                vr::RenderModel_ControllerMode_State_t mode{}; vr::RenderModel_ComponentState_t state{};
                const bool ok = pathErrors[hand] == vr::VRInputError_None &&
                    models->GetComponentStateForDevicePath(name, component, paths[hand], &mode, &state);
                std::fprintf(f, "%s{\"name\":", componentComma ? "," : ""); quote(f, component);
                std::fprintf(f, ",\"hand\":%u,\"valid\":%s,\"properties\":%u,\"local\":", hand, ok ? "true" : "false", state.uProperties);
                matrix(f, state.mTrackingToComponentLocal);
                std::fputs(",\"renderModel\":", f); matrix(f, state.mTrackingToComponentRenderModel); std::fputc('}', f); componentComma = true;
            }
        }
        std::fputs("]}", f); comma = true;
    }
    std::fputs("]}\n", f); std::fclose(f); vr::VR_Shutdown();
    std::puts("Completed read-only component census; no inputs/bindings/frames changed"); return 0;
}
