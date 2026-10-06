// Bounded read-only legacy controller input capture. No game launch, input,
// action manifest, binding changes, event consumption or frame submission.
#define WIN32_LEAN_AND_MEAN
#include <Windows.h>
#include <TlHelp32.h>
#include "../ThirdParty/openvr/headers/openvr.h"
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <cmath>
#include <vector>
#include <io.h>
struct Device {
    vr::TrackedDeviceIndex_t index=vr::k_unTrackedDeviceIndexInvalid;
    int role=0;char model[256]{},type[256]{},profile[512]{};
    int axes[5]{},errors[5]{};
};
struct Sample { unsigned long long ms=0;unsigned index=0;bool read=false,connected=false;vr::VRControllerState_t state{}; };
static void Quote(FILE* file,const char* text){
    std::fputc('"',file);
    for(;*text;++text){const unsigned char ch=static_cast<unsigned char>(*text);
        if(ch=='"'||ch=='\\')std::fputc('\\',file);
        if(ch<32)std::fprintf(file,"\\u%04x",ch);else std::fputc(ch,file);
    }
    std::fputc('"',file);
}
static void Number(FILE*file,float value){
    if(std::isfinite(value))std::fprintf(file,"%.9g",value);
    else std::fputs("null",file);
}
int main(int argc,char**argv){
    if(argc!=3){std::puts("Usage: probe_openvr_hand_input seconds[5..30] fresh-output.json; start normal SteamVR and keep Metro closed");return 2;}
    char* end=nullptr;const unsigned long seconds=std::strtoul(argv[1],&end,10);
    if(!end||*end||seconds<5||seconds>30||GetFileAttributesA(argv[2])!=INVALID_FILE_ATTRIBUTES)return 2;
    if(GetEnvironmentVariableA("VR_PATHREG_OVERRIDE",nullptr,0)){std::puts("REFUSED: normal runtime capture only");return 2;}
    const HANDLE snapshot=CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS,0);
    if(snapshot==INVALID_HANDLE_VALUE)return 2;
    PROCESSENTRY32W process{};process.dwSize=sizeof(process);unsigned servers=0;bool metro=false;
    for(BOOL ok=Process32FirstW(snapshot,&process);ok;ok=Process32NextW(snapshot,&process)){
        if(!_wcsicmp(process.szExeFile,L"vrserver.exe"))++servers;
        if(!_wcsicmp(process.szExeFile,L"metro.exe"))metro=true;
    }
    CloseHandle(snapshot);
    if(servers!=1||metro){std::puts("REFUSED: start SteamVR first and close Metro; no runtime launched");return 2;}
    vr::EVRInitError error=vr::VRInitError_None;
    auto* system=vr::VR_Init(&error,vr::VRApplication_Background);
    if(!system||error){std::printf("OpenVR init failed: %s\n",vr::VR_GetVRInitErrorAsEnglishDescription(error));return 2;}
    std::vector<Device> devices;
    for(unsigned index=1;index<vr::k_unMaxTrackedDeviceCount;++index){
        if(!system->IsTrackedDeviceConnected(index)||system->GetTrackedDeviceClass(index)!=vr::TrackedDeviceClass_Controller)continue;
        Device d;d.index=index;d.role=system->GetControllerRoleForTrackedDeviceIndex(index);
        system->GetStringTrackedDeviceProperty(index,vr::Prop_ModelNumber_String,d.model,sizeof(d.model));
        system->GetStringTrackedDeviceProperty(index,vr::Prop_ControllerType_String,d.type,sizeof(d.type));
        system->GetStringTrackedDeviceProperty(index,vr::Prop_InputProfilePath_String,d.profile,sizeof(d.profile));
        if(!std::strcmp(d.type,"metro_sim")){vr::VR_Shutdown();std::puts("REFUSED: synthetic controller");return 2;}
        for(unsigned axis=0;axis<5;++axis){
            vr::ETrackedPropertyError propertyError=vr::TrackedProp_Success;
            d.axes[axis]=system->GetInt32TrackedDeviceProperty(index,static_cast<vr::ETrackedDeviceProperty>(vr::Prop_Axis0Type_Int32+axis),&propertyError);
            d.errors[axis]=propertyError;
        }
        devices.push_back(d);
    }
    if(devices.empty()||devices.size()>4){vr::VR_Shutdown();std::puts("REFUSED: expected 1..4 connected controllers");return 2;}
    std::vector<Sample> samples;samples.reserve(seconds*20*devices.size()+devices.size());
    std::puts("Read-only capture started: slowly squeeze and release each grip, then each trigger.");
    std::fflush(stdout);const auto start=GetTickCount64();
    while(GetTickCount64()-start<seconds*1000){
        for(const auto& device:devices){Sample s;s.ms=GetTickCount64()-start;s.index=device.index;
            s.connected=system->IsTrackedDeviceConnected(device.index);
            s.read=system->GetControllerState(device.index,&s.state,sizeof(s.state));samples.push_back(s);
        }
        Sleep(50);
    }
    vr::VR_Shutdown();
    const HANDLE handle=CreateFileA(argv[2],GENERIC_WRITE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);
    if(handle==INVALID_HANDLE_VALUE)return 2;
    const int descriptor=_open_osfhandle(reinterpret_cast<intptr_t>(handle),0);
    if(descriptor<0){CloseHandle(handle);return 2;}
    FILE*file=_fdopen(descriptor,"w");if(!file){_close(descriptor);return 2;}
    std::fprintf(file,"{\"schema\":1,\"readOnly\":true,\"seconds\":%lu,\"scope\":\"Legacy input in this background application; compare the game binding before attributing an axis to grip\",\"devices\":[",seconds);
    for(size_t i=0;i<devices.size();++i){const auto&d=devices[i];
        std::fprintf(file,"%s{\"index\":%u,\"role\":%d,\"model\":",i?",":"",d.index,d.role);Quote(file,d.model);
        std::fputs(",\"type\":",file);Quote(file,d.type);std::fputs(",\"profile\":",file);Quote(file,d.profile);
        std::fputs(",\"axisTypes\":[",file);for(unsigned a=0;a<5;++a)std::fprintf(file,"%s%d",a?",":"",d.axes[a]);
        std::fputs("],\"axisErrors\":[",file);for(unsigned a=0;a<5;++a)std::fprintf(file,"%s%d",a?",":"",d.errors[a]);std::fputs("]}",file);
    }
    std::fputs("],\"samples\":[",file);
    for(size_t i=0;i<samples.size();++i){const auto&s=samples[i];
        std::fprintf(file,"%s{\"ms\":%llu,\"index\":%u,\"read\":%s,\"connected\":%s,\"pressed\":%llu,\"touched\":%llu,\"axes\":[",i?",":"",s.ms,s.index,s.read?"true":"false",s.connected?"true":"false",s.state.ulButtonPressed,s.state.ulButtonTouched);
        for(unsigned a=0;a<5;++a){
            std::fputs(a?",[":"[",file);Number(file,s.state.rAxis[a].x);
            std::fputc(',',file);Number(file,s.state.rAxis[a].y);std::fputc(']',file);
        }
        std::fputs("]}",file);
    }
    std::fputs("]}\n",file);const bool clean=!std::ferror(file);const bool closed=std::fclose(file)==0;
    std::printf("Captured %zu read-only samples; no input or binding changes\n",samples.size());return clean&&closed?0:2;
}
