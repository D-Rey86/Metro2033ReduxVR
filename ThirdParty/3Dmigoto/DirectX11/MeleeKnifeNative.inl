// Supported native melee producer/consumer chain, measured with the ordinary
// stick attack and an animation-free, bounded floor strike. The engine retains
// collision masks, native knife damage, hit materials, ownership and effects.
#include "MeleeKnifeMotion.h"
static BYTE* const sMeleeBase=(BYTE*)GetModuleHandleA(NULL);
static BYTE* NativeMeleeActor(void* player){
    if(!player||!sMeleeBase)return nullptr;
    __try {
        BYTE* e=*(BYTE**)((BYTE*)player+0xB70);
        if(!e||*(DWORD*)(e+0xE8)!=1||(*(void***)e)[0xC8/8]!=sMeleeBase+0x4F70D0)return nullptr;
        BYTE* item=*(BYTE**)(e+0x38+11*8);
        if(!item||item[0xAA]!=11||*(BYTE**)item!=sMeleeBase+0xA929C0)return nullptr;
        BYTE* actor=item-0x430;void** owner=*(void***)(actor+0x118);
        if(!owner||*owner!=(BYTE*)player+0xA0||*(BYTE**)actor!=sMeleeBase+0xA91720
            ||(*(void***)(actor+0x4F0))[0x58/8]!=sMeleeBase+0x2B0660)return nullptr;
        return actor;
    }__except(EXCEPTION_EXECUTE_HANDLER){return nullptr;}
}
static bool NativeMeleeAvailable(void* player){return NativeMeleeActor(player)!=nullptr;}
struct MeleeNativeKey {
    void* owner=nullptr;void* knife=nullptr;float origin[3]={},direction[3]={},range=0;
    unsigned frame=~0u;unsigned long long stroke=0;
    bool world=false;
};
static SRWLOCK sMeleeNativeLock=SRWLOCK_INIT;
static MeleeNativeKey sMeleeNativeKeys[256];
static unsigned sMeleeNativeNext=0;
static unsigned long long sMeleeNativeStroke=0,sMeleeNativeHit=0;
static volatile LONG sMeleeImpactPending=0;
static MeleeKnife::Motion sMeleeMotion;
static MeleeKnife::Identity sMeleeMotionIdentity;
struct MeleeSubmissionScope {unsigned long long stroke;void* owner;void* knife;};
static __declspec(thread) const MeleeSubmissionScope* sMeleeSubmitScope=nullptr;
typedef void*(*tMeleeConstruct)(void*,const float*,const float*,void*,void*,void*,void*,unsigned,unsigned);
static tMeleeConstruct sMeleeConstruct=nullptr;
typedef void(*tMeleeWorld)(void*);
static tMeleeWorld sMeleeWorld=nullptr;
static tShotProducer sMeleeImpact=nullptr;
static bool ReadMeleeKey(void* bullet,MeleeNativeKey& key){
    if(!bullet)return false;
    __try {const BYTE* p=(const BYTE*)bullet;key.range=*(const float*)(p+0x20);
        if(!std::isfinite(key.range)||key.range<=0||key.range>1.5f)return false;
        key.owner=*(void*const*)(p+0x100);key.knife=*(void*const*)(p+0x108);
        memcpy(key.origin,p+0xE0,sizeof(key.origin));memcpy(key.direction,p+0xF0,sizeof(key.direction));
        return key.owner&&key.knife;
    }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
static void* MeleeConstruct(void* bullet,const float* origin,const float* direction,void* modifiers,
    void* ammo,void* owner,void* weapon,unsigned flag,unsigned foreign){
    void* result=sMeleeConstruct(bullet,origin,direction,modifiers,ammo,owner,weapon,flag,foreign);
    if(sMeleeSubmitScope){MeleeNativeKey key;
        // Capture the actual CONSTRUCTED ray: Metro applies a small native
        // dispersion even here. Never identify it using the input direction.
        if(ReadMeleeKey(result,key)&&key.owner==sMeleeSubmitScope->owner&&key.knife==sMeleeSubmitScope->knife){
            key.frame=G->frame_no;key.stroke=sMeleeSubmitScope->stroke;
            AcquireSRWLockExclusive(&sMeleeNativeLock);sMeleeNativeKeys[sMeleeNativeNext++%256]=key;
            ReleaseSRWLockExclusive(&sMeleeNativeLock);
        }
    }
    return result;
}
static bool SameMeleeKey(const MeleeNativeKey& a,const MeleeNativeKey& b){
    return a.owner==b.owner&&a.knife==b.knife&&a.range==b.range
        &&!memcmp(a.origin,b.origin,sizeof(a.origin))&&!memcmp(a.direction,b.direction,sizeof(a.direction));
}
// Caller holds the registry lock. No engine pointer is retained or dereferenced.
static int FindMeleeKeyLocked(const MeleeNativeKey& query){
    const unsigned count=sMeleeNativeNext<256?sMeleeNativeNext:256;
    for(unsigned i=0;i<count;++i){const unsigned slot=(sMeleeNativeNext-1-i)%256;
        if(SameMeleeKey(sMeleeNativeKeys[slot],query))return int(slot);}
    return -1;
}
static void MeleeWorld(void* bullet){
    MeleeNativeKey before,after;int slot=-1;
    if(ReadMeleeKey(bullet,before)){
        AcquireSRWLockShared(&sMeleeNativeLock);slot=FindMeleeKeyLocked(before);
        if(slot>=0)before=sMeleeNativeKeys[slot];ReleaseSRWLockShared(&sMeleeNativeLock);
    }
    // +3D6970 intentionally stores local-player bullets in weapon-local space.
    // +3D7890 converts them to WORLD before the collision query. Track that
    // exact native conversion, retaining all engine flags/poses/normalization.
    sMeleeWorld(bullet);
    if(slot>=0&&ReadMeleeKey(bullet,after)){
        after.frame=before.frame;after.stroke=before.stroke;after.world=true;
        AcquireSRWLockExclusive(&sMeleeNativeLock);
        if(sMeleeNativeKeys[slot].stroke==before.stroke&&SameMeleeKey(sMeleeNativeKeys[slot],before))sMeleeNativeKeys[slot]=after;
        ReleaseSRWLockExclusive(&sMeleeNativeLock);
    }
}
static void MeleeImpact(void* owner,unsigned kind,unsigned char active,void* bullet,void* hit,unsigned short material,float distance,void* context){
    MeleeNativeKey query;
    if(ReadMeleeKey(bullet,query)){
        const bool allowed=!VRMenu::IsOpen()&&!IsPauseMenuExpected()&&IsGameplayModeActive()&&!IsJournalPresented();
        AcquireSRWLockExclusive(&sMeleeNativeLock);
        const int slot=FindMeleeKeyLocked(query);
        if(slot<0||!sMeleeNativeKeys[slot].world){ReleaseSRWLockExclusive(&sMeleeNativeLock);
            sMeleeImpact(owner,kind,active,bullet,hit,material,distance,context);return;}
        const auto& key=sMeleeNativeKeys[slot];
        const bool claim=allowed&&G->frame_no-key.frame<=3&&key.stroke&&key.stroke==sMeleeNativeStroke&&sMeleeNativeHit!=key.stroke;
        if(claim)sMeleeNativeHit=key.stroke;
        ReleaseSRWLockExclusive(&sMeleeNativeLock);
        if(!claim)return;
        InterlockedExchange(&sMeleeImpactPending,1);
    }
    sMeleeImpact(owner,kind,active,bullet,hit,material,distance,context);
}
static bool InstallMeleeNative(){
    static int installed=0;if(installed)return installed>0;installed=-1;
    if(!sMeleeBase||!trampoline_ProjectileCreate||kBallisticCollisionRedirect||kShotProducerRedirect)return false;
    static const BYTE construct[]={0x48,0x8B,0xC4,0x48,0x89,0x58,0x10,0x48,0x89,0x70,0x18};
    static const BYTE world[]={0x40,0x53,0x48,0x83,0xEC,0x60,0x80,0xB9,0xA7,0,0,0,0};
    static const BYTE impact[]={0x48,0x8B,0xC4,0x48,0x89,0x58,0x08,0x48,0x89,0x70,0x10};
    static const BYTE modifiers[]={0x48,0x89,0x5C,0x24,0x08,0x57,0x48,0x83,0xEC,0x20};
    __try {if(memcmp(sMeleeBase+0x3D6970,construct,sizeof(construct))||memcmp(sMeleeBase+0x3D7890,world,sizeof(world))
        ||memcmp(sMeleeBase+0x3D9360,impact,sizeof(impact))||memcmp(sMeleeBase+0x2B0660,modifiers,sizeof(modifiers)))return false;
    }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
    SIZE_T ids[3]={};
    DWORD error=cHookMgr.Hook(ids,(LPVOID*)&sMeleeConstruct,sMeleeBase+0x3D6970,MeleeConstruct);
    if(!error)error=cHookMgr.Hook(ids+1,(LPVOID*)&sMeleeWorld,sMeleeBase+0x3D7890,MeleeWorld);
    if(!error)error=cHookMgr.Hook(ids+2,(LPVOID*)&sMeleeImpact,sMeleeBase+0x3D9360,MeleeImpact);
    if(error){for(unsigned i=0;i<3;++i)if(ids[i])cHookMgr.Unhook(ids[i]);return false;}
    installed=1;return true;
}
static void CancelPhysicalMelee(){
    sMeleeMotion.Reset();AcquireSRWLockExclusive(&sMeleeNativeLock);sMeleeNativeStroke=0;
    ReleaseSRWLockExclusive(&sMeleeNativeLock);InterlockedExchange(&sMeleeImpactPending,0);
}
static bool MeleeNativeRay(void* player,const float origin[4],const float direction[4],float range,unsigned long long stroke){
    BYTE* actor=NativeMeleeActor(player);if(!actor||!std::isfinite(range)||range<.0001f||range>1.5f)return false;
    __try {
        BYTE* descriptor=*(BYTE**)(actor+0x1B8);void* owner=*(void**)(actor+0x118);void* weapon=*(void**)(actor+0xA0);
        if(!descriptor||!owner||!weapon||*(void**)owner!=(BYTE*)player+0xA0||*(void**)weapon!=actor+0xA0)return false;
        BYTE modifiers[0x40]={};((void(*)(void*,void*))(sMeleeBase+0x2B0660))(actor+0x4F0,modifiers);
        modifiers[0x38]=3; // Exact ordinary-knife callback override at +2FAC64.
        *(float*)(modifiers+0x20)=range; // Native consumer rejects hits beyond this travel.
        const float* ammo=(const float*)(descriptor-0xA8+0x1620);
        if(!std::isfinite(ammo[8])||ammo[8]!=1.f)return false;
        BYTE* root=*(BYTE**)(sMeleeBase+0xD01EA8);if(!root)return false;
        const MeleeSubmissionScope scope={stroke,owner,weapon};
        const auto* previous=sMeleeSubmitScope;sMeleeSubmitScope=&scope;
        __try {
            // Original trampoline deliberately bypasses the accepted GUN aim
            // redirect. Native reference acquisition and queue locks stay intact.
            trampoline_ProjectileCreate(root+0x2A5B8,origin,direction,modifiers,(ULONG_PTR)ammo,
                (ULONG_PTR)&owner,(ULONG_PTR)&weapon,0,0,0);
        }__finally {sMeleeSubmitScope=previous;}
        return true;
    }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
static bool SubmitPhysicalMelee(void* player,const PhysicalThrowables::HandFrame& hand,const EquipmentSnapshot& snapshot){
    const auto holding=ReadMeleeHolding();WeaponNativeSnapshot native={};
    if(holding.hand<0||!ReadWeaponNative(player,&native)||!native.quiet||!InstallMeleeNative()){
        CancelPhysicalMelee();return false;}
    if(!(sMeleeMotionIdentity==holding.identity)){CancelPhysicalMelee();sMeleeMotionIdentity=holding.identity;}
    MeleeKnife::Sample sample;sample.time=GetTickCount64();sample.frame=hand.frame;
    for(unsigned r=0;r<3;++r)sample.head.v[r]=snapshot.head[r*4+3];
    float grip[12],model[12],tracking[12],world[12],a[3],z[3];
    MeleeKnifeGeometry::ReferenceFromItem(unsigned(holding.hand),grip);
    NativeVisualReplay::MountMultiply(hand.modelFromReference,grip,model);
    NativeVisualReplay::MountMultiply(hand.trackingFromModel,model,tracking);
    NativeVisualReplay::MountMultiply(hand.worldFromModel,model,world);
    MeleeKnifeGeometry::BladePoints(a,z);float worldPoints[MeleeKnife::Samples][3];
    for(unsigned i=0;i<MeleeKnife::Samples;++i){const float t=float(i)/float(MeleeKnife::Samples-1);
        float point[3];for(unsigned r=0;r<3;++r)point[r]=a[r]+t*(z[r]-a[r]);
        for(unsigned r=0;r<3;++r){sample.blade[i].v[r]=tracking[r*4+3];worldPoints[i][r]=world[r*4+3];
            for(unsigned c=0;c<3;++c){sample.blade[i].v[r]+=tracking[r*4+c]*point[c];worldPoints[i][r]+=world[r*4+c]*point[c];}}
    }
    MeleeKnife::Sweep sweep;const bool moved=sMeleeMotion.Update(sample,sweep);
    AcquireSRWLockExclusive(&sMeleeNativeLock);sMeleeNativeStroke=sMeleeMotion.Stroke();
    const bool struck=sMeleeNativeHit==sMeleeNativeStroke;ReleaseSRWLockExclusive(&sMeleeNativeLock);
    if(InterlockedExchange(&sMeleeImpactPending,0)&&sVRSystem&&hand.device<vr::k_unMaxTrackedDeviceCount)
        sVRSystem->TriggerHapticPulse(hand.device,0,1500);
    if(!moved||struck)return false;
    // Rotate the PHYSICAL displacement through this completed hand's camera
    // chart. Never differentiate world poses: stick movement/turning/recenter
    // would otherwise sweep the blade through enemies without a hand movement.
    const float scale=TrackingWorldScale();bool submitted=false;
    for(unsigned i=0;i<MeleeKnife::Samples;++i){float local[3]={},delta[3]={};
        for(unsigned r=0;r<3;++r){for(unsigned c=0;c<3;++c)local[r]+=snapshot.head[c*4+r]*sweep.delta[i].v[c];
            local[r]*=(r==2?-1.f:1.f)*scale;}
        for(unsigned r=0;r<3;++r)for(unsigned c=0;c<3;++c)delta[r]+=hand.worldFromHeadRotation[r*3+c]*local[c];
        const float length=sqrtf(delta[0]*delta[0]+delta[1]*delta[1]+delta[2]*delta[2]);
        if(!std::isfinite(length)||length<.0001f||length>1.5f)continue;
        float origin[4]={},direction[4]={};origin[3]=1;
        for(unsigned r=0;r<3;++r){origin[r]=worldPoints[i][r]-delta[r];direction[r]=delta[r]/length;}
        submitted=MeleeNativeRay(player,origin,direction,length,sweep.stroke)||submitted;
    }
    return submitted;
}
