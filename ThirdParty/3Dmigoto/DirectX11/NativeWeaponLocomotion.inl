// Metro's first-person idle graphs blend authored idle/walk/run/sprint clips
// with the named move_speed input. Only the viewmodel's visual input changes;
// the player's velocity, gameplay state and other animation channels stay live.
namespace WeaponLocomotionNative {
using ApplyHUD = void(*)(void*,const void*,float);
static ApplyHUD original=nullptr;
static BYTE* base=nullptr;
static const void* speedName=nullptr;
struct ParameterCache {
    const void *hud=nullptr,*model=nullptr,*skeleton=nullptr,*definitions=nullptr;
    unsigned count=0,index=~0u;
};
// The native HUD manager invokes these serially. Cache the two owned visual
// roles, not a registry of world objects or animation nodes.
static ParameterCache cache[2];

static void QuietVisualMovement(void* object) {
    __try {
        BYTE* hud=static_cast<BYTE*>(object);
        void** table=*reinterpret_cast<void***>(hud);
        // CWeaponHUD's shared turn callback identifies all gun variants.
        // The common hand HUD loads each chapter's own clothing asset.
        const bool weapon=table[0x68/8]==base+0x2b4070;
        const bool hands=table==reinterpret_cast<void**>(base+0xb45130);
        if(!weapon&&!hands)return;
        BYTE* model=**reinterpret_cast<BYTE***>(hud+8);
        BYTE* context=*reinterpret_cast<BYTE**>(hud+0x18);
        if(!model||!context)return;
        BYTE* resource=*reinterpret_cast<BYTE**>(model+8);
        BYTE* visual=resource?*reinterpret_cast<BYTE**>(resource+0x40):nullptr;
        BYTE* skeleton=visual?*reinterpret_cast<BYTE**>(visual+0x18):nullptr;
        if(!skeleton)return;
        BYTE* definitions=*reinterpret_cast<BYTE**>(skeleton+0x9a8);
        const unsigned count=*reinterpret_cast<WORD*>(skeleton+0x9b2);
        BYTE* values=*reinterpret_cast<BYTE**>(context+0x100);
        const unsigned valueCount=*reinterpret_cast<WORD*>(context+0x10a);
        if(!definitions||!values||!count||count>256||valueCount<count||valueCount>256)return;
        auto& entry=cache[weapon?1:0];
        if(entry.hud!=hud||entry.model!=model||entry.skeleton!=skeleton
            ||entry.definitions!=definitions||entry.count!=count){
            entry.hud=hud;entry.model=model;entry.skeleton=skeleton;
            entry.definitions=definitions;entry.count=count;entry.index=~0u;
            if(weapon)RefreshGunSizeFactor(model);
            // Resolve this asset's named input once. Parameter order is not a
            // controller profile, weapon ID, or assumed fixed slot number.
            for(unsigned i=0;i<count;++i)
                if(*reinterpret_cast<const void**>(definitions+i*24)==speedName){entry.index=i;break;}
        }
        if(entry.index>=count
            ||*reinterpret_cast<const void**>(definitions+entry.index*24)!=speedName)return;
        float* speed=reinterpret_cast<float*>(values+entry.index*32);
        if(std::isfinite(*speed))*speed=0.f;
        // Keep the visual input quiet through deferred skin evaluation. Metro
        // republishes actual speed before the next HUD update. Restoring it on
        // return would leave the later hand palette walking, moving the gun's
        // grip reference even when the gun's own graph was already stationary.
    } __except(EXCEPTION_EXECUTE_HANDLER) {}
}
static void Apply(void* hud,const void* parent,float turn) {
    if(SharedWeaponAdjustmentAllowed())QuietVisualMovement(hud);
    original(hud,parent,turn);
#if defined(METRO_MANUAL_RELOAD)
    ManualReloadNativeHudUpdate(hud);
#endif
}
}

static void InstallNativeWeaponLocomotion() {
    static bool attempted=false;
    if(attempted)return;
    BYTE* module=reinterpret_cast<BYTE*>(GetModuleHandleA(nullptr));
    if(!module)return;
    attempted=true;
    using namespace WeaponLocomotionNative;
    static const BYTE applySignature[]={0x40,0x53,0x48,0x83,0xec,0x30,0x0f,0x29,
        0x74,0x24,0x20,0x48,0x8b,0xd9,0x0f,0x28,0xf2};
    static const BYTE turnSignature[]={0x40,0x53,0x48,0x83,0xec,0x20,0xf3,0x0f,
        0x10,0x15,0x0e,0x36,0xa5,0x00,0xf3,0x0f,0x10,0x81,0xdc,0x06,0x00,0x00};
    __try {
        if(memcmp(module+0x26b010,applySignature,sizeof(applySignature))
            ||memcmp(module+0x2b4070,turnSignature,sizeof(turnSignature))
            ||*reinterpret_cast<void**>(module+0xb45130+0x18)!=module+0x26a140)return;
        const void* token=*reinterpret_cast<const void**>(module+0xd21088);
        if(!token||memcmp(static_cast<const BYTE*>(token)+0x14,"move_speed",11))return;
        base=module;speedName=token;
        SIZE_T id=0;
        const DWORD error=cHookMgr.Hook(&id,reinterpret_cast<LPVOID*>(&original),
            module+0x26b010,Apply);
        LogInfo("VRPose weapon locomotion: visual animation adapter ready=%u error=%u\n",
            !error&&original?1u:0u,unsigned(error));
    } __except(EXCEPTION_EXECUTE_HANDLER) {}
}
