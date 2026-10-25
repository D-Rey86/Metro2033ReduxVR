#pragma once
// Development-only HMD. Requires an explicit build flag AND private runtime
// settings. Display contract follows Valve's simplehmd sample. No real display.
class HeadsetFixture final : public vr::ITrackedDeviceServerDriver, public vr::IVRDisplayComponent {
    vr::TrackedDeviceIndex_t index_ = vr::k_unTrackedDeviceIndexInvalid;
    std::mutex mutex_;
    metro_sim::Control control_{(GetTickCount64()<<16)^GetCurrentProcessId()};
    uint64_t nextFrame_ = 0;
public:
    static const char* Serial() { return "MetroSim-HMD-v1"; }
    vr::EVRInitError Activate(uint32_t index) override {
        index_=index;
        const auto container=vr::VRProperties()->TrackedDeviceToPropertyContainer(index);
        auto* props=vr::VRProperties();
        props->SetStringProperty(container,vr::Prop_ModelNumber_String,"Metro leased test HMD v1");
        props->SetStringProperty(container,vr::Prop_SerialNumber_String,Serial());
        props->SetStringProperty(container,vr::Prop_TrackingSystemName_String,"metro_sim");
        props->SetFloatProperty(container,vr::Prop_UserIpdMeters_Float,.063f);
        props->SetFloatProperty(container,vr::Prop_DisplayFrequency_Float,90.f);
        props->SetFloatProperty(container,vr::Prop_SecondsFromVsyncToPhotons_Float,1.f/90.f);
        props->SetFloatProperty(container,vr::Prop_UserHeadToEyeDepthMeters_Float,0.f);
        props->SetBoolProperty(container,vr::Prop_IsOnDesktop_Bool,false);
        props->SetBoolProperty(container,vr::Prop_DisplayDebugMode_Bool,true);
        return vr::VRInitError_None;
    }
    void Deactivate() override { index_=vr::k_unTrackedDeviceIndexInvalid; }
    void EnterStandby() override {}
    void* GetComponent(const char* version) override {
        return version&&!strcmp(version,vr::IVRDisplayComponent_Version)
            ?static_cast<vr::IVRDisplayComponent*>(this):nullptr;
    }
    void DebugRequest(const char* request,char* response,uint32_t size) override {
        if(!size)return;
        std::lock_guard<std::mutex> lock(mutex_);
        if(request&&!strcmp(request,"status"))
            snprintf(response,size,"metro_sim_hmd_v1 %llu %llu",control_.Session(),control_.Sequence());
        else snprintf(response,size,"%s",control_.Apply(request,GetTickCount64())?"ok":"rejected");
    }
    vr::DriverPose_t GetPose() override {
        std::lock_guard<std::mutex> lock(mutex_);
        const auto now=GetTickCount64();const auto position=control_.ReadPose(now);
        vr::DriverPose_t pose{};
        pose.qWorldFromDriverRotation.w=pose.qDriverFromHeadRotation.w=pose.qRotation.w=1;
        if(position.valid) {
            pose.vecPosition[0]=position.x;pose.vecPosition[1]=position.y;pose.vecPosition[2]=position.z;
            const double cy=std::cos(position.yaw*.5),sy=std::sin(position.yaw*.5);
            const double cp=std::cos(position.pitch*.5),sp=std::sin(position.pitch*.5);
            const double cr=std::cos(position.roll*.5),sr=std::sin(position.roll*.5);
            pose.qRotation.w=cy*cp*cr+sy*sp*sr;
            pose.qRotation.x=cy*sp*cr+sy*cp*sr;
            pose.qRotation.y=sy*cp*cr-cy*sp*sr;
            pose.qRotation.z=cy*cp*sr-sy*sp*cr;
        }
        // Supply complete measured poses; no additional prediction/head model.
        pose.deviceIsConnected=true;pose.poseIsValid=control_.ReadTracking(now);
        pose.result=pose.poseIsValid?vr::TrackingResult_Running_OK:vr::TrackingResult_Running_OutOfRange;
        return pose;
    }
    void Frame() {
        const auto now=GetTickCount64();
        if(index_==vr::k_unTrackedDeviceIndexInvalid||now<nextFrame_)return;
        nextFrame_=now+5;const auto pose=GetPose();
        vr::VRServerDriverHost()->TrackedDevicePoseUpdated(index_,pose,sizeof(pose));
    }
    bool IsDisplayOnDesktop() override {return true;}
    bool IsDisplayRealDisplay() override {return false;}
    void GetWindowBounds(int32_t* x,int32_t* y,uint32_t* w,uint32_t* h) override {
        *x=*y=0;*w=2160;*h=1200;
    }
    void GetRecommendedRenderTargetSize(uint32_t* w,uint32_t* h) override {*w=1512;*h=1680;}
    void GetEyeOutputViewport(vr::EVREye eye,uint32_t* x,uint32_t* y,uint32_t* w,uint32_t* h) override {
        *x=eye==vr::Eye_Left?0:1080;*y=0;*w=1080;*h=1200;
    }
    void GetProjectionRaw(vr::EVREye,float* left,float* right,float* top,float* bottom) override {
        *left=*top=-1;*right=*bottom=1;
    }
    vr::DistortionCoordinates_t ComputeDistortion(vr::EVREye,float u,float v) override {
        vr::DistortionCoordinates_t result{};
        result.rfRed[0]=result.rfGreen[0]=result.rfBlue[0]=u;
        result.rfRed[1]=result.rfGreen[1]=result.rfBlue[1]=v;return result;
    }
    bool ComputeInverseDistortion(vr::HmdVector2_t*,vr::EVREye,uint32_t,float,float) override {return false;}
};
