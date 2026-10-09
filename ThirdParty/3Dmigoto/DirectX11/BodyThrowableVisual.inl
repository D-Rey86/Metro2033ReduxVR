#include "BodyThrowableDisplay.h"
#include "BodyThrowableGeometry.h"
static volatile LONG sThrowableVisualReady=0;
void SetThrowableVisualReady(bool ready){InterlockedExchange(&sThrowableVisualReady,ready?1:0);}

// Exact direct getters and interface-relative fields measured in the supported
// native executable. No game calls/writes, inventory enumeration or actor casts.
static const BYTE* const sThrowableNativeBase=(const BYTE*)GetModuleHandleA(NULL);
static bool ReadThrowableStock(void* player,BodyThrowableDisplay::Stock* stock){
    const BYTE* base=sThrowableNativeBase;
    static const unsigned types[4]={14,3,9,13};
    static const unsigned vtables[4]={0xA8F330,0xA86450,0xA89370,0xA86450};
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
            const unsigned getter=i?0x1EA318:0x1EA308,field=i?0x6EC:0x31C;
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

bool GetThrowableHolders(ThrowableHolder out[4]){
    if(!out||!InterlockedCompareExchange(&sThrowableVisualReady,0,0)||!IsGameplayModeActive()
        ||IsNativeMainMenuActive()||IsStartupIntro()||IsPauseMenuExpected()||IsInventoryMenuHeld()
        ||VRMenu::IsOpen()||VRMenu::GetSettings().gamepadMode)return false;
    EquipmentSnapshot snapshot;if(!GetEquipmentSnapshot(snapshot))return false;
    // Existing equipment update already resolved this frame's player. Reuse it.
    if(sGasMaskVisualFrame!=snapshot.frame||!sGasMaskVisualKnown)return false;
    static ThrowableHolder cached[4];static unsigned cachedFrame=~0u,cachedRecenter=~0u;
    static unsigned long long cachedEpoch=0;
    static void* cachedPlayer=nullptr;
    void* player=InterlockedCompareExchangePointer(&sGasMaskStatePlayer,nullptr,nullptr);
    // Opaque meshes and transparent-stage labels consume one presentation
    // snapshot. Do not repeat the native reads, hand contacts or body transforms.
    if(cachedFrame==snapshot.frame&&cachedRecenter==snapshot.recenter&&cachedEpoch==snapshot.body.epoch&&cachedPlayer==player){
        memcpy(out,cached,sizeof(cached));return true;
    }
    static unsigned stockFrame=~0u;static void* stockPlayer=nullptr;
    static BodyThrowableDisplay::Stock stock;
    if(stockFrame!=snapshot.frame||stockPlayer!=player){stock={};if(!ReadThrowableStock(player,&stock))stock={};stockFrame=snapshot.frame;stockPlayer=player;}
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
    // Optional independent holder layout. Existing five-item calibration files
    // and their accepted defaults are not migrated or changed. Load once only.
    static bool layoutLoaded=false;static EquipmentBody::Point anchors[4];
    if(!layoutLoaded){
        layoutLoaded=true;for(unsigned i=0;i<4;++i)anchors[i]=BodyThrowableGeometry::Anchor(i);
        FILE* file=nullptr;
        if(!fopen_s(&file,"vr_throwable_layout.txt","r")&&file){
            unsigned version=0;bool good=fscanf_s(file,"METRO_THROWABLE_LAYOUT %u",&version)==1&&version==1;
            EquipmentBody::Point proposed[4];
            for(unsigned i=0;i<4&&good;++i){unsigned id=~0u;
                good=fscanf_s(file," %u %f %f %f",&id,&proposed[i].x,&proposed[i].y,&proposed[i].z)==4&&id==i
                    &&EquipmentBody::Finite(proposed[i])&&fabs(proposed[i].x)<=1&&fabs(proposed[i].y)<=1&&fabs(proposed[i].z)<=1;
            }
            if(good){int c;do{c=fgetc(file);}while(c!=EOF&&isspace(c));good=c==EOF;}
            fclose(file);if(good)memcpy(anchors,proposed,sizeof(anchors));
        }
    }
    for(unsigned i=0;i<4;++i){float item[12];
        if(!snapshot.body.ItemTransform(anchors[i],item)
            ||!NativeVisualReplay::TrackingItemToHead(snapshot.head,item,TrackingWorldScale(),out[i].mount))return false;
        const EquipmentBody::Point p={item[3],item[7],item[11]};
        float relative[12];
        const bool leftClose=leftValid&&ChargerHandleGrab::ContactInHandle(controller,contact.controllerFromModel,
            out[i].mount,G->vrEyeOffsetView[0],relative,contact.prologue)
            &&BodyThrowableGeometry::Near({relative[3]/scale,relative[7]/scale,relative[11]/scale},{},(nearMask&(1u<<i))!=0);
        const bool close=leftClose||(rightValid&&BodyThrowableGeometry::Near(rightPalm,p,(nearMask&(1u<<i))!=0));
        if(close)nearMask|=1u<<i;else nearMask&=~(1u<<i);
    }
    const auto view=BodyThrowableDisplay::Evaluate(stock,nearMask,true);
    for(unsigned i=0;i<4;++i){out[i].count=stock.counts[i];out[i].item=(view.items&(1u<<i))!=0;out[i].counter=(view.counters&(1u<<i))!=0;}
    memcpy(cached,out,sizeof(cached));cachedFrame=snapshot.frame;cachedRecenter=snapshot.recenter;cachedEpoch=snapshot.body.epoch;
    cachedPlayer=player;
    return true;
}


