// Supported native melee producer/consumer chain, measured with the ordinary
// stick attack and an animation-free, bounded floor strike. The engine retains
// collision masks, native knife damage, hit materials, ownership and effects.
#include "MeleeKnifeContact.h"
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
    unsigned frame=~0u;unsigned long long stroke=0,epoch=0;
    unsigned ray=0;bool world=false,completed=false;
};
static SRWLOCK sMeleeNativeLock=SRWLOCK_INIT;
static MeleeNativeKey sMeleeNativeKeys[256];
static unsigned sMeleeNativeNext=0;
static unsigned long long sMeleeNativeStroke=0,sMeleeNativeHit=0;
static volatile LONG sMeleeImpactPending=0;
static MeleeKnife::Contact sMeleeContact;
static MeleeKnife::Gesture sMeleeGesture;
static MeleeKnife::Contacts sMeleeContacts;
static unsigned long long sMeleeContactEpoch=1,sMeleeContactSerial=0;
static bool sMeleeContactActive=false;
static MeleeKnife::Identity sMeleeContactIdentity;
struct MeleeSubmissionScope {unsigned long long stroke,epoch;void* owner;void* knife;unsigned ray;};
static __declspec(thread) const MeleeSubmissionScope* sMeleeSubmitScope=nullptr;
typedef void*(*tMeleeConstruct)(void*,const float*,const float*,void*,void*,void*,void*,unsigned,unsigned);
static tMeleeConstruct sMeleeConstruct=nullptr;
typedef void(*tMeleeWorld)(void*);
static tMeleeWorld sMeleeWorld=nullptr;
static tShotProducer sMeleeImpact=nullptr;
typedef bool(*tMeleeQuery)(void*,void*,void*,float*,void*,void*,void*);
typedef void*(*tMeleeSound)(void**,void*,const float*,const float*,unsigned,void*,unsigned);
static tMeleeQuery sMeleeQuery=nullptr;
static tMeleeSound sMeleeSound=nullptr;
static __declspec(thread) bool sMeleePhysicalQuery=false;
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
            key.frame=G->frame_no;key.stroke=sMeleeSubmitScope->stroke;key.epoch=sMeleeSubmitScope->epoch;key.ray=sMeleeSubmitScope->ray;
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
static bool MeleeQuery(void* manager,void* bullet,void* array,float* elapsed,void* scratch,void* flags,void* context){
    bool physical=false;MeleeNativeKey query,registered;
    if(ReadMeleeKey(bullet,query)){
        AcquireSRWLockShared(&sMeleeNativeLock);const int slot=FindMeleeKeyLocked(query);
        physical=slot>=0&&sMeleeNativeKeys[slot].world&&sMeleeNativeKeys[slot].stroke;
        if(physical)registered=sMeleeNativeKeys[slot];
        ReleaseSRWLockShared(&sMeleeNativeLock);
    }
    const bool previous=sMeleePhysicalQuery;sMeleePhysicalQuery=physical;
    __try {
        const bool result=sMeleeQuery(manager,bullet,array,elapsed,scratch,flags,context);
        if(physical){
            AcquireSRWLockExclusive(&sMeleeNativeLock);
            const int slot=FindMeleeKeyLocked(query);
            if(slot>=0&&sMeleeNativeKeys[slot].stroke==registered.stroke&&!sMeleeNativeKeys[slot].completed
                &&registered.epoch==sMeleeContactEpoch&&sMeleeContactActive){
                sMeleeNativeKeys[slot].completed=true;sMeleeContacts.Complete(registered.stroke,registered.ray);
            }
            ReleaseSRWLockExclusive(&sMeleeNativeLock);
        }
        return result;
    }
    __finally {sMeleePhysicalQuery=previous;}
}
static void* MeleeSound(void** out,void* owner,const float* point,const float* from,unsigned type,void* category,unsigned timeout){
    // +3DA7D7 emits "bullet flyby sound" for every local-player projectile
    // query, including a stationary blade with no impact. Sampling contact is
    // not a shot. Return the factory's native empty-reference result only for
    // that call inside a registered physical probe. Native knife-button attacks,
    // gunshots, footsteps and actual impact/damage events keep their own paths.
    if(sMeleePhysicalQuery&&type==0x26&&_ReturnAddress()==sMeleeBase+0x3DA7DC){
        *out=nullptr;return out;
    }
    return sMeleeSound(out,owner,point,from,type,category,timeout);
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
        after.frame=before.frame;after.stroke=before.stroke;after.epoch=before.epoch;after.ray=before.ray;after.world=true;
        AcquireSRWLockExclusive(&sMeleeNativeLock);
        if(sMeleeNativeKeys[slot].stroke==before.stroke&&SameMeleeKey(sMeleeNativeKeys[slot],before))sMeleeNativeKeys[slot]=after;
        ReleaseSRWLockExclusive(&sMeleeNativeLock);
    }
}
static std::uintptr_t MeleeContactTarget(void* hit){
    __try {
        // Same ownership resolution as native +3D943A..+3D9495. Body-part
        // references share their owning actor reference, so arm/torso contacts
        // cannot repeatedly damage one actor during sustained blade contact.
        const auto reference=*(const BYTE*const*)hit;if(!reference)return 1;
        const auto object=*(const BYTE*const*)reference;if(!object)return 1;
        const auto parent=*(const void*const*)(object+0x10);
        return reinterpret_cast<std::uintptr_t>(parent?parent:reference);
    }__except(EXCEPTION_EXECUTE_HANDLER){return 0;}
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
        const bool claim=allowed&&sMeleeContactActive&&G->frame_no-key.frame<=3
            &&key.epoch==sMeleeContactEpoch&&key.stroke&&sMeleeContacts.Touch(MeleeContactTarget(hit),key.stroke);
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
    static const BYTE query[]={0x48,0x8B,0xC4,0x4C,0x89,0x48,0x20,0x4C,0x89,0x40,0x18};
    static const BYTE sound[]={0x48,0x89,0x5C,0x24,0x08,0x48,0x89,0x6C,0x24,0x10,0x48,0x89,0x74,0x24,0x18};
    __try {if(memcmp(sMeleeBase+0x3D6970,construct,sizeof(construct))||memcmp(sMeleeBase+0x3D7890,world,sizeof(world))
        ||memcmp(sMeleeBase+0x3D9360,impact,sizeof(impact))||memcmp(sMeleeBase+0x2B0660,modifiers,sizeof(modifiers))
        ||memcmp(sMeleeBase+0x3D9A20,query,sizeof(query))||memcmp(sMeleeBase+0x6A4040,sound,sizeof(sound)))return false;
    }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
    SIZE_T ids[5]={};
    DWORD error=cHookMgr.Hook(ids,(LPVOID*)&sMeleeConstruct,sMeleeBase+0x3D6970,MeleeConstruct);
    if(!error)error=cHookMgr.Hook(ids+1,(LPVOID*)&sMeleeWorld,sMeleeBase+0x3D7890,MeleeWorld);
    if(!error)error=cHookMgr.Hook(ids+2,(LPVOID*)&sMeleeImpact,sMeleeBase+0x3D9360,MeleeImpact);
    if(!error)error=cHookMgr.Hook(ids+3,(LPVOID*)&sMeleeQuery,sMeleeBase+0x3D9A20,MeleeQuery);
    if(!error)error=cHookMgr.Hook(ids+4,(LPVOID*)&sMeleeSound,sMeleeBase+0x6A4040,MeleeSound);
    if(error){for(unsigned i=0;i<5;++i)if(ids[i])cHookMgr.Unhook(ids[i]);return false;}
    installed=1;return true;
}
static void CancelPhysicalMelee(){
    sMeleeContact.Reset();sMeleeGesture.Reset();AcquireSRWLockExclusive(&sMeleeNativeLock);sMeleeNativeStroke=0;
    if(sMeleeContactActive){++sMeleeContactEpoch;sMeleeContactActive=false;sMeleeContacts.Reset();}
    ReleaseSRWLockExclusive(&sMeleeNativeLock);InterlockedExchange(&sMeleeImpactPending,0);
}
static bool MeleeNativeRay(void* player,const float origin[4],const float direction[4],float range,unsigned long long stroke,unsigned ray){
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
        const MeleeSubmissionScope scope={stroke,sMeleeContactEpoch,owner,weapon,ray};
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
    if(!(sMeleeContactIdentity==holding.identity)){CancelPhysicalMelee();sMeleeContactIdentity=holding.identity;}
    MeleeKnife::Sample sample;sample.time=GetTickCount64();sample.frame=hand.frame;
    float grip[12],model[12],world[12],a[3],z[3];
    MeleeKnifeGeometry::ReferenceFromItem(unsigned(holding.hand),grip,holding.reverse);
    NativeVisualReplay::MountMultiply(hand.modelFromReference,grip,model);
    NativeVisualReplay::MountMultiply(hand.worldFromModel,model,world);
    MeleeKnifeGeometry::BladePoints(a,z);
    for(unsigned i=0;i<MeleeKnife::Samples;++i){const float t=float(i)/float(MeleeKnife::Samples-1);
        float point[3];for(unsigned r=0;r<3;++r)point[r]=a[r]+t*(z[r]-a[r]);
        for(unsigned r=0;r<3;++r){sample.blade[i].v[r]=world[r*4+3];
            for(unsigned c=0;c<3;++c)sample.blade[i].v[r]+=world[r*4+c]*point[c];}
    }
    MeleeKnife::ContactRays rays;const bool valid=sMeleeContact.Update(sample,rays);
    const float* tracking=holding.hand?snapshot.right:snapshot.left;
    MeleeKnife::Point physical,relative;
    for(unsigned r=0;r<3;++r){physical.v[r]=tracking[r*4+3];relative.v[r]=physical.v[r]-snapshot.head[r*4+3];}
    const auto attack=sMeleeGesture.Update(physical,relative,sample.time,sample.frame);
    AcquireSRWLockExclusive(&sMeleeNativeLock);sMeleeContactActive=true;
    if(valid){sMeleeNativeStroke=++sMeleeContactSerial;sMeleeContacts.Begin(sMeleeNativeStroke,rays.count,attack);}
    const auto serial=sMeleeNativeStroke;ReleaseSRWLockExclusive(&sMeleeNativeLock);
    if(InterlockedExchange(&sMeleeImpactPending,0)&&sVRSystem&&hand.device<vr::k_unMaxTrackedDeviceCount)
        sVRSystem->TriggerHapticPulse(hand.device,0,1500);
    if(!valid)return false;
    // Visible world poses own collision; unblocked physical controller movement
    // owns the small arm-motion requirement. Walking/collision correction alone
    // cannot qualify a swing. Identity changes cancel both histories.
    bool submitted=false;
    for(unsigned i=0;i<rays.count;++i){const auto& ray=rays.rays[i];
        float origin[4]={},direction[4]={};origin[3]=1;
        for(unsigned r=0;r<3;++r){origin[r]=ray.origin.v[r];direction[r]=ray.direction.v[r];}
        const bool accepted=MeleeNativeRay(player,origin,direction,ray.length,serial,i);
        if(!accepted){AcquireSRWLockExclusive(&sMeleeNativeLock);sMeleeContacts.Cancel(serial);ReleaseSRWLockExclusive(&sMeleeNativeLock);}
        submitted=accepted||submitted;
    }
    return submitted;
}
