#include "BodyThrowableDisplay.h"
#include "BodyThrowableGeometry.h"
static volatile LONG sThrowableVisualReady=0;
#if defined(METRO_MANUAL_RELOAD)
static volatile LONG sReloadPouchVisualReady=0;
namespace ManualReloadDropsRuntime {static void Warm();}
void SetReloadPouchVisualReady(bool ready){InterlockedExchange(&sReloadPouchVisualReady,ready?1:0);if(ready)ManualReloadDropsRuntime::Warm();}
#endif
void SetThrowableVisualReady(bool ready){InterlockedExchange(&sThrowableVisualReady,ready?1:0);}

// Exact direct getters and interface-relative fields measured in the supported
// native executable. No game calls/writes, inventory enumeration or actor casts.
static const BYTE* const sThrowableNativeBase=(const BYTE*)GetModuleHandleA(NULL);
static bool ReadThrowableStock(void* player,BodyThrowableDisplay::Stock* stock){
    const BYTE* base=sThrowableNativeBase;
    // Type0 is the actual knife, qualified against the native knife wheel and
    // ordinary throw/count decrement. Type14 is the claymore, not this holder.
    static const unsigned types[4]={0,3,9,13};
    static const unsigned vtables[4]={0xA961C0,0xA86450,0xA89370,0xA86450};
    if(!player||!base||!stock)return false;
    __try {
        const BYTE* equipment=*(const BYTE**)((const BYTE*)player+0xB70);
        if(!equipment||*(const unsigned*)(equipment+0xE8)!=1)return false;
        const BYTE*const* vt=*(const BYTE*const**)equipment;
        if(!vt||vt[0xB8/8]!=base+0x4F8840||vt[0xC8/8]!=base+0x4F70D0)return false;
        for(unsigned i=0;i<4;++i){
            const BYTE* item=*(const BYTE**)(equipment+0x38+types[i]*8);
            if(!item||item[0xAA]!=types[i])continue;
            vt=*(const BYTE*const**)item;
            if((const BYTE*)vt!=base+vtables[i])continue;
            const unsigned getter=0x1EA318,field=0x6EC;
            if(vt[0x200/8]!=base+getter)continue;
            const BYTE expected[7]={0x8B,0x81,BYTE(field),BYTE(field>>8),0,0,0xC3};
            if(memcmp(base+getter,expected,7))continue;
            const unsigned count=*(const unsigned*)(item+field);
            if(item!=*(const BYTE**)(equipment+0x38+types[i]*8))continue;
            stock->counts[i]=count;stock->known|=1u<<i;
        }
        return equipment==*(const BYTE**)((const BYTE*)player+0xB70);
    }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
static BodyThrowableDisplay::Stock ThrowableStockForFrame(unsigned frame,void* player){
    static SRWLOCK lock=SRWLOCK_INIT;
    static unsigned cachedFrame=~0u;static void* cachedPlayer=nullptr;
    static BodyThrowableDisplay::Stock stock;
    AcquireSRWLockExclusive(&lock);
    if(frame!=cachedFrame||player!=cachedPlayer){stock={};if(!ReadThrowableStock(player,&stock))stock={};cachedFrame=frame;cachedPlayer=player;}
    const auto result=stock;ReleaseSRWLockExclusive(&lock);return result;
}

bool GetThrowableHolders(ThrowableHolder out[4]){
    if(!out||!InterlockedCompareExchange(&sThrowableVisualReady,0,0)||!IsGameplayModeActive()
        ||IsNativeMainMenuActive()||IsStartupIntro()||IsPauseMenuExpected()||IsInventoryMenuHeld()
        ||VRMenu::IsOpen()||VRMenu::GetSettings().gamepadMode)return false;
    EquipmentSnapshot snapshot;if(!GetEquipmentSnapshot(snapshot))return false;
    // Existing equipment update already resolved this frame's player. Reuse it.
    if(sGasMaskVisualFrame!=snapshot.frame||!sGasMaskVisualKnown)return false;
    static ThrowableHolder cached[4];static unsigned cachedFrame=~0u,cachedRecenter=~0u;
    static unsigned long long cachedEpoch=0;
    static unsigned cachedArmRevision=~0u;
    static void* cachedPlayer=nullptr;
    void* player=InterlockedCompareExchangePointer(&sGasMaskStatePlayer,nullptr,nullptr);
    const unsigned armRevision=LeftArmEquipmentRevision();
    // Opaque meshes and transparent-stage labels consume one presentation
    // snapshot. Do not repeat the native reads, hand contacts or body transforms.
    if(cachedFrame==snapshot.frame&&cachedRecenter==snapshot.recenter&&cachedEpoch==snapshot.body.epoch&&cachedPlayer==player&&cachedArmRevision==armRevision){
        memcpy(out,cached,sizeof(cached));return true;
    }
    auto stock=ThrowableStockForFrame(snapshot.frame,player);
#if defined(METRO_SHARED_BODY_GRAB)
    if (BackpackAvailable() && (stock.counts[1] || stock.counts[2] || stock.counts[3]))
        QueueTutorial(VRTutorials::Tip::Grenades);
#endif
#if defined(METRO_PHYSICAL_THROWABLES)
    const int reserved=ThrowableReservedItem();
    if(reserved>=0&&reserved<4&&stock.counts[reserved])--stock.counts[reserved];
#endif
    EquipmentBody::Point rightPalm={};bool rightValid=false;
    HandContactDescriptor contact;
    AcquireSRWLockShared(&sRenderedContactLock);contact=sRenderedContact;ReleaseSRWLockShared(&sRenderedContactLock);
    const float scale=TrackingWorldScale();if(!std::isfinite(scale)||scale<=0)return false;
    float controller[12];
    const bool leftValid=snapshot.leftValid&&contact.valid&&snapshot.frame-contact.frame<=1
        &&contact.epoch==snapshot.body.epoch&&contact.recenter==snapshot.recenter&&contact.device==sChargerInputLeftIndex
        &&NativeVisualReplay::TrackingItemToHead(snapshot.head,snapshot.left,scale,controller);
    float rightBox[12];EquipmentBody::Point half;
    if(SharedRightHandBox(snapshot,rightBox,half)){rightPalm={rightBox[3],rightBox[7],rightBox[11]};rightValid=true;}
    else rightValid=HealingRightPalm(snapshot,rightPalm);
    static unsigned nearMask=0,lastFrame=~0u;static unsigned long long epoch=0;
    if(snapshot.body.epoch!=epoch||snapshot.frame-lastFrame>1)nearMask=0;
    epoch=snapshot.body.epoch;lastFrame=snapshot.frame;
    for(unsigned i=0;i<4;++i){float item[12];
        out[i]={};
        bool onBackpack=false;
        const bool mounted=EquipmentMount(EquipmentLayout::Knife+i,snapshot.body,EquipmentLayout::Anchor(EquipmentLayout::Knife+i),item,true,nullptr,&onBackpack);
        out[i].onBackpack=onBackpack;
        out[i].valid=mounted&&NativeVisualReplay::TrackingItemToHead(snapshot.head,item,scale,out[i].mount);
        if(!out[i].valid){nearMask&=~(1u<<i);continue;}
        const EquipmentBody::Point p={item[3],item[7],item[11]};
        float relative[12];
        const bool leftClose=leftValid&&ChargerHandleGrab::ContactInHandle(controller,contact.controllerFromModel,
            out[i].mount,contact.eyeOffset,relative,contact.prologue)
            &&BodyThrowableGeometry::Near({relative[3]/scale,relative[7]/scale,relative[11]/scale},{},(nearMask&(1u<<i))!=0);
        const bool close=leftClose||(rightValid&&BodyThrowableGeometry::Near(rightPalm,p,(nearMask&(1u<<i))!=0));
        if(close||(i&&onBackpack))nearMask|=1u<<i;else nearMask&=~(1u<<i);
    }
    const auto view=BodyThrowableDisplay::Evaluate(stock,nearMask,true,IsEquipmentCalibrationActive()&&!IsEquipmentGrabCalibrationActive());
    for(unsigned i=0;i<4;++i){out[i].count=stock.counts[i];out[i].item=out[i].valid&&(view.items&(1u<<i))!=0;out[i].counter=out[i].valid&&(view.counters&(1u<<i))!=0;}
    memcpy(cached,out,sizeof(cached));cachedFrame=snapshot.frame;cachedRecenter=snapshot.recenter;cachedEpoch=snapshot.body.epoch;
    cachedPlayer=player;cachedArmRevision=armRevision;
    return true;
}


