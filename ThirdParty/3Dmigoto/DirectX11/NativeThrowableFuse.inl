#include "ThrowableFuseGeometry.h"
// Metro 2033 Redux Steam x64: measured native visual-only particle ABI.
// No grenade actor, damage timer, inventory mutation, new camera or render target.
// Evidence and excluded probes: docs/NATIVE_HELD_FUSE_2026-10-10.md.
namespace NativeThrowableFuse {
typedef void** (*Create)(void*,void**,void*);
typedef void (*Move)(void*,const float*,const float*,const float*);
typedef void (*Update)(void*,unsigned);
typedef void (*Start)(void*,const float*,const float*,unsigned,unsigned);
typedef void (*Stop)(void*,unsigned);
typedef bool (*Active)(void*);
typedef int (*Drop)(void*,void*);
typedef void (*Gather)(void*);
typedef void (*Submit)(void*,void*,const float*,void**,unsigned,unsigned,void*);
struct Effect {void* wrapper=nullptr;void* core=nullptr;};
static Effect effects[2];
// Borrowed PE child of our owned spark group. Never edit the shared template.
static BYTE* sparkEntries=nullptr;
static BYTE* sparkEntry=nullptr;
static void* spark=nullptr;
alignas(16) static float sparkChart[12]={};
static BYTE* base=nullptr;
static Gather gather=nullptr;
static SRWLOCK lock=SRWLOCK_INIT;
static volatile LONG visible=0;
static bool installed=false,failed=false,blocked=false;
static void* owner=nullptr;
static int heldHand=-1,heldItem=-1;
static unsigned updatedFrame=~0u,recenter=0;
static unsigned long long epoch=0;
static const float zero[3]={},one[3]={1,1,1};

static void ClearLocked(){
    InterlockedExchange(&visible,0);
    spark=nullptr;sparkEntry=sparkEntries=nullptr;
    for(auto& e:effects){
        if(e.wrapper){
            __try {
                if(e.core){((Stop)(base+0x834460))(e.core,0);((Update)(base+0x834F40))(e.core,0);}
                // Same owned reference protocol as native grenade teardown.
                if(!_InterlockedDecrement((volatile LONG*)((BYTE*)e.wrapper+0x14)))
                    ((Drop)(base+0x9540))(nullptr,e.wrapper);
            }__except(EXCEPTION_EXECUTE_HANDLER){}
        }
        e=Effect{};
    }
    owner=nullptr;heldHand=heldItem=-1;epoch=0;
}
static bool UpdateSparkChart(const float* wick){
    BYTE* group=(BYTE*)effects[1].wrapper;
    const unsigned count=*(unsigned short*)(group+0x112);
    BYTE* entries=*(BYTE**)(group+0x108);
    // Native visual-cycle restarts temporarily clear the child vector.
    // Its parent remains owned; resolve again after native Update rebuilds it.
    if(!count){spark=nullptr;sparkEntry=sparkEntries=nullptr;return true;}
    if(count!=2||!entries)return false;
    if(entries!=sparkEntries){
        BYTE* selected=nullptr;bool flat=false;
        for(unsigned i=0;i<count;++i){
            BYTE* entry=entries+i*0x68;
            BYTE* definition=*(BYTE**)(entry+8);
            BYTE* name=definition?*(BYTE**)(definition+8):nullptr;
            if(!name||*(void**)entry!=group)return false;
            if(!strcmp((char*)name+0x14,"weapons\\group_items\\fitil_iskry_02")){
                if(selected)return false;selected=entry;
            }else if(!strcmp((char*)name+0x14,"weapons\\group_items\\fitil_iskry_02_sm"))flat=true;
            else return false;
        }
        if(!selected||!flat)return false;
        sparkEntries=entries;sparkEntry=selected;
    }
    void* child=*(void**)(sparkEntry+0x10);
    if(!child){spark=nullptr;return true;}
    if(child!=spark&&(*(void**)child!=base+0xC0CAD0||*(void**)((BYTE*)child+0x80)!=base+0xC0CB60))return false;
    spark=child;
    // PE Update derives this world-space center from its simulated bounds.
    // Move only the retained tuft's render chart to the exact wick point;
    // preserve native simulation and the entire smoke group's transform.
    const float* center=(float*)((BYTE*)spark+0x20);
    for(unsigned r=0;r<3;++r)for(unsigned c=0;c<4;++c)
        sparkChart[r*4+c]=c==3?wick[r*4+3]-center[r]:(r==c?1.f:0.f);
    return NativeVisualReplay::MountFinite(sparkChart,12);
}
static void SubmitScene(void* scene){
    if(!InterlockedCompareExchange(&visible,0,0)||!TryAcquireSRWLockShared(&lock))return;
    __try {
        // Native bit 0x40 distinguishes the primary scene. Other scene jobs
        // retain their original submissions.
        if(!visible||!scene||!(*(DWORD*)((BYTE*)scene+0x208)&0x40))__leave;
        struct Seen {void* scene;DWORD frame;};
        static __declspec(thread) Seen seen[4]={};
        static __declspec(thread) unsigned cursor=0;
        const DWORD frame=*(DWORD*)(base+0xD04520);
        for(const auto& s:seen)if(s.scene==scene&&s.frame==frame)__leave;
        seen[cursor++&3]={scene,frame};
        void* manager=*(void**)(base+0xD01E10);
        if(!manager||*(void**)((BYTE*)*(void**)manager+0x48)!=base+0x7DDC70)__leave;
        // Preserve the whole smoke group. Submit only the named spark PE,
        // excluding the flat _sm sprite from our held visual. Native Submit
        // retains queued references; the parent owns the borrowed child.
        if(effects[0].wrapper)
            ((Submit)(base+0x7DDC70))(manager,scene,(float*)(base+0xD04070),&effects[0].wrapper,1,1,nullptr);
        if(spark)((Submit)(base+0x7DDC70))(manager,scene,sparkChart,&spark,1,1,nullptr);
    }__except(EXCEPTION_EXECUTE_HANDLER){InterlockedExchange(&visible,0);}
    ReleaseSRWLockShared(&lock);
}
static void HookedGather(void* scene){
    gather(scene);
    if(_ReturnAddress()==base+0x80118F)SubmitScene(scene);
}
static bool Install(){
    if(installed||failed)return installed;
    if(!base)base=(BYTE*)GetModuleHandleA(nullptr);
    if(!base)return false;
    static const BYTE collect[]={0x48,0x8B,0xC4,0x48,0x89,0x58,0x18,0x56,0x57,0x41,0x56,0x48,0x81,0xEC,0x90,0x00};
    static const BYTE factory[]={0x48,0x89,0x5C,0x24,0x18,0x48,0x89,0x6C,0x24,0x20,0x56,0x48,0x83,0xEC,0x20};
    static const BYTE submit[]={0x4C,0x8B,0xDC,0x49,0x89,0x5B,0x08,0x49,0x89,0x73,0x10,0x57,0x48,0x81,0xEC,0x90};
    static const BYTE drop[]={0x48,0x83,0xEC,0x28,0xB9,0xFD,0xFF,0xFF,0xBF,0x33,0xC0,0xF0,0x0F,0xB1,0x4A,0x14};
    if(memcmp(base+0x802D80,collect,sizeof(collect))||memcmp(base+0x7DDE40,factory,sizeof(factory))
        ||memcmp(base+0x7DDC70,submit,sizeof(submit))||memcmp(base+0x9540,drop,sizeof(drop)))return false; // Packed pages may not yet be ready.
    SIZE_T id=0;
    const DWORD error=cHookMgr.Hook(&id,(LPVOID*)&gather,base+0x802D80,HookedGather);
    installed=!error&&gather;failed=!installed;
    LogInfo("Native held fuse: scene adapter ready=%u error=%u\n",installed?1u:0u,unsigned(error));
    return installed;
}
static bool CreateEffects(void* player){
    __try {
        void* manager=*(void**)(base+0xD01E10);
        if(!manager||*(void**)((BYTE*)*(void**)manager+0x118)!=base+0x7DDE40)return false;
        BYTE* equipment=*(BYTE**)((BYTE*)player+0xB70);
        BYTE* inventoryPort=equipment?*(BYTE**)(equipment+0x38+3*8):nullptr;
        BYTE* source=inventoryPort?inventoryPort-0x430:nullptr;
        if(!source||source[0x4DA]!=3||*(void**)*(void**)(source+0x118)!=(BYTE*)player+0xA0)return false;
        BYTE* descriptor=*(BYTE**)(source+0x1B8);
        if(!descriptor)return false;descriptor-=0xA8;
        static const char* names[2]={"weapons\\fitil_smoke","weapons\\fitil"};
        for(unsigned i=0;i<2;++i){
            BYTE* reference=descriptor+0x1248+i*8;
            BYTE* shared=*(BYTE**)reference;
            if(!shared||strcmp((char*)shared+0x14,names[i]))return false;
            ((Create)(base+0x7DDE40))(manager,&effects[i].wrapper,reference);
            auto& e=effects[i];if(!e.wrapper)return false;void* core=(BYTE*)e.wrapper+0x80;
            if(*(void**)e.wrapper!=base+0xC0CCF0||*(void**)core!=base+0xC0CC60)return false;
            void** vt=*(void***)core;
            if(vt[0]!=base+0x834400||vt[1]!=base+0x834F40||vt[2]!=base+0xECAB0||vt[4]!=base+0x834460)return false;
            e.core=core;
        }
        return true;
    }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
static void Tick(const ThrowableHoldingState& state,void* player,const PhysicalThrowables::HandFrame* hand){
    // Existing input publication supplies all ownership, menu and scene gates.
    // Reuse the hand already resolved by UpdateThrowableBodyInput this frame.
    const bool wanted=state.prepared&&state.item>0&&state.item<4&&state.hand>=0&&state.hand<2&&player&&hand
        &&hand->referenceValid&&hand->epoch==state.epoch&&hand->recenter==state.recenter&&state.frame-hand->frame<=1;
    AcquireSRWLockExclusive(&lock);
    if(!wanted){ClearLocked();blocked=false;updatedFrame=~0u;ReleaseSRWLockExclusive(&lock);return;}
    if(updatedFrame==state.frame){ReleaseSRWLockExclusive(&lock);return;}
    updatedFrame=state.frame;
    if(owner&&(owner!=player||heldHand!=state.hand||heldItem!=state.item||epoch!=state.epoch||recenter!=state.recenter))ClearLocked();
    if(blocked||!Install()){ReleaseSRWLockExclusive(&lock);return;}
    alignas(16) float rows[12];float submitted[12],native[16],physical[3];
    bool valid=hand->ItemFromReference(BodyThrowableHeldGeometry::ReferenceFromItem(unsigned(state.hand),unsigned(state.item)),submitted,native,physical);
    if(valid){
        const float* tip=ThrowableFuseGeometry::PackedTip(unsigned(state.item));
        constexpr float unit=ThrowableFuseGeometry::Unit;
        for(unsigned r=0;r<3;++r){
            for(unsigned c=0;c<4;++c)rows[r*4+c]=native[c*4+r];
            rows[r*4+3]+=(rows[r*4]*tip[0]+rows[r*4+1]*tip[1]+rows[r*4+2]*tip[2])*unit;
        }
        valid=NativeVisualReplay::MountFinite(rows,12);
    }
    if(valid){
        __try {
            if(!owner){
                valid=CreateEffects(player);
                if(valid){
                    for(auto& e:effects)((Start)(base+0xECAB0))(e.core,rows,zero,1,1);
                    owner=player;heldHand=state.hand;heldItem=state.item;epoch=state.epoch;recenter=state.recenter;
                }
            }
            if(valid){
                for(auto& e:effects){
                    // Native 0x363DE0 also starts only when Active is false.
                    // These authored visual cycles finish before an indefinitely
                    // held grenade is released. Reuse our same owned wrappers;
                    // restarting their visuals has no grenade gameplay effect.
                    if(!((Active)(base+0x834200))(e.core))((Start)(base+0xECAB0))(e.core,rows,zero,1,1);
                    ((Move)(base+0x834400))(e.core,rows,zero,one);((Update)(base+0x834F40))(e.core,0);
                }
                valid=UpdateSparkChart(rows);
                if(valid)InterlockedExchange(&visible,1);
            }
        }__except(EXCEPTION_EXECUTE_HANDLER){valid=false;}
    }
    if(!valid){ClearLocked();blocked=true;}
    ReleaseSRWLockExclusive(&lock);
}
}
