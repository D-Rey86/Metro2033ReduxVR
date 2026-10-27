namespace ManualReloadRenderRuntime {
using namespace NativeVisualReplay;
using namespace ManualReload;
struct Profile {
    Owner owner;std::uintptr_t identity=0;
    const BYTE* hud=nullptr;const BYTE* resource=nullptr;
    const BYTE* magazineHud=nullptr;const BYTE* magazineResource=nullptr;
    bool valid=false;
};
struct Frame {
    Owner owner;unsigned frame=~0u,paletteEyes=0,rigidEyes=0,parts=0;
    float nativeGun[12]={},submittedGun[12]={},gunFromMagazine[12]={};
    float seatedMagazine[12]={},targetMagazine[12]={},delta[12]={};
    bool valid=false,modify=false,hide=false;
};
static SRWLOCK lock=SRWLOCK_INIT;
static Profile profile;
static Frame frame;
#if defined(METRO_TEST_HARNESS)
static bool trialHeld=false;
static Owner trialOwner;
static float referenceFromMagazine[12]={};
#endif

// Join the existing collision catalogue/bindings. Their native attachment walk
// has already happened; examine cached entries only after an identity change.
static Profile CurrentProfile(const Owner& owner,const void* hud){
    Profile result;
    AcquireSRWLockShared(&WorldCollisionRuntime::lock);
    const auto& gun=WorldCollisionRuntime::gun;
    AcquireSRWLockShared(&lock);result=profile;ReleaseSRWLockShared(&lock);
    if(result.owner!=owner||result.identity!=gun.identity||result.hud!=hud){
        result=Profile{};result.owner=owner;result.identity=gun.identity;
        const auto& root=gun.models[0];
        if(gun.identity&&root.hud==hud&&root.asset
            &&!strcmp(root.asset->name,"dynamic/hud/weapon/ak/ak")){
            __try {
                const auto weapon=reinterpret_cast<const BYTE*>(owner.weapon);
                const unsigned count=*reinterpret_cast<const WORD*>(weapon+0xb82);
                const unsigned capacity=*reinterpret_cast<const WORD*>(weapon+0xb80);
                if(count<=16&&count<=capacity){
                    unsigned matches=0;
                    for(unsigned i=1;i<=count;++i){const auto& child=gun.models[i];
                        if(child.asset&&!strcmp(child.asset->name,"dynamic/hud/weapon/att/att_magazin_1")){
                            result.magazineHud=static_cast<const BYTE*>(child.hud);
                            result.magazineResource=static_cast<const BYTE*>(child.resource);++matches;
                        }
                    }
                    result.hud=static_cast<const BYTE*>(root.hud);result.resource=static_cast<const BYTE*>(root.resource);
                    result.valid=matches==1&&result.resource&&result.magazineResource
                        &&result.resource[0x89]==52&&result.magazineResource[0x89]==1;
                }
            }__except(EXCEPTION_EXECUTE_HANDLER){result.valid=false;}
        }
        AcquireSRWLockExclusive(&lock);profile=result;frame=Frame{};
#if defined(METRO_TEST_HARNESS)
        trialHeld=false;
#endif
        ReleaseSRWLockExclusive(&lock);
    }
    ReleaseSRWLockShared(&WorldCollisionRuntime::lock);return result;
}
static bool World(const BYTE* hud,float out[12]){
    __try {
        if(!hud)return false;const auto* m=reinterpret_cast<const float*>(hud+0x80);
        for(unsigned r=0;r<3;++r)for(unsigned c=0;c<4;++c)out[r*4+c]=m[c*4+r];
        return MountFinite(out,12);
    }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
static bool MatchPalette(const Profile& p,unsigned indices,const float* palette,unsigned count){
    const unsigned bones=ManualReloadVisual::Bones(indices);
    if(!bones||count<4+bones*12||count>1024)return false;
    __try {
        if(p.resource[0x89]!=52||p.magazineResource[0x89]!=1)return false;
        const auto* skin=*reinterpret_cast<const float* const*>(p.resource+0x50);if(!skin)return false;
        unsigned visible=0;
        for(unsigned i=0;i<bones;++i){const auto* m=palette+4+i*12;if(ManualReloadVisual::Zero(m))continue;
            if(!ManualReloadVisual::Near(m,skin+ManualReloadVisual::Global(indices,i)*36+12))return false;++visible;
        }
        // An empty cartridge draw has no identity-bearing matrix. Its same-frame
        // native instance must instead match the already qualified body parent.
        if(!visible){Frame prior;AcquireSRWLockShared(&lock);prior=frame;ReleaseSRWLockShared(&lock);
            return prior.valid&&prior.owner==p.owner&&prior.frame==G->frame_no;}
        return true;
    }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
static bool BeginFrame(const Profile& p,
    Phase phase,bool busy,bool handHeld,const float nativeParent[12],const float submittedParent[12],Frame& result){
    AcquireSRWLockShared(&lock);result=frame;ReleaseSRWLockShared(&lock);
    if(result.valid&&result.owner==p.owner&&result.frame==G->frame_no)
        return ManualReloadVisual::Near(result.nativeGun,nativeParent);
    result=Frame{};result.owner=p.owner;result.frame=G->frame_no;
    float gunWorld[12],magWorld[12],inverse[12];
    if(!World(p.hud,gunWorld)||!World(p.magazineHud,magWorld)||!MountInverse(gunWorld,inverse))return false;
    MountMultiply(inverse,magWorld,result.gunFromMagazine);
    if(!MountFinite(nativeParent,12)||!MountFinite(submittedParent,12))return false;
    memcpy(result.nativeGun,nativeParent,48);memcpy(result.submittedGun,submittedParent,48);
    MountMultiply(submittedParent,result.gunFromMagazine,result.seatedMagazine);
    memcpy(result.targetMagazine,result.seatedMagazine,48);
    result.modify=busy;result.hide=phase==Phase::Empty;
    if(busy&&handHeld){
        bool held=false;float attachment[12]={};
#if defined(METRO_TEST_HARNESS)
        AcquireSRWLockShared(&lock);held=trialHeld&&trialOwner==p.owner;
        if(held)memcpy(attachment,referenceFromMagazine,48);ReleaseSRWLockShared(&lock);
#endif
        if(held){PhysicalThrowables::HandFrame hand;
            float world[16],origin[3];
            if(!GetPhysicalThrowableHand(false,&hand)||!hand.referenceValid
                ||!hand.Matches(G->frame_no,p.owner.recenter,sChargerInputLeftIndex,p.owner.epoch,p.owner.viewGeneration)
                ||!hand.ItemFromReference(attachment,result.targetMagazine,world,origin))return false;
        }else result.hide=phase==Phase::Held||phase==Phase::AwaitUnload||phase==Phase::Inserting;
    }
    if(!ManualReloadVisual::MagazineDelta(submittedParent,result.gunFromMagazine,result.targetMagazine,result.delta))return false;
    result.valid=true;return true;
}
}

bool PrepareManualReloadPalette(unsigned indices,unsigned eye,unsigned long long vertexShader,unsigned long long pixelShader,
    float* palette,unsigned count,const float nativeParent[12],const float submittedParent[12]){
    using namespace ManualReloadRenderRuntime;
    if(!VRMenu::ManualReloadActive()||eye>1||!ManualReloadVisual::Part(indices,vertexShader,pixelShader))return false;
    ManualReloadRuntime::NativeState native;Phase phase;bool busy=false,handHeld=false,valid=false;
    AcquireSRWLockShared(&ManualReloadRuntime::lock);
    native=ManualReloadRuntime::shared.native;valid=ManualReloadRuntime::shared.nativeValid;
    phase=ManualReloadRuntime::shared.session.State();busy=ManualReloadRuntime::shared.session.Busy();
    handHeld=ManualReloadRuntime::shared.session.HandHeld();ReleaseSRWLockShared(&ManualReloadRuntime::lock);
    if(!valid||!ManualReloadRuntime::FastOwner(reinterpret_cast<void*>(native.owner.weapon)))return false;
    const auto p=CurrentProfile(native.owner,native.hud);
    if(!p.valid||!MatchPalette(p,indices,palette,count))return false;
    Frame next;if(!BeginFrame(p,phase,busy,handHeld,nativeParent,submittedParent,next))return false;
    next.paletteEyes|=1u<<eye;next.parts|=indices==19221?1u:indices==7560?2u:4u;
    AcquireSRWLockExclusive(&lock);frame=next;ReleaseSRWLockExclusive(&lock);
    // Returning false in Ready leaves the original native CB bound, byte-for-byte.
    return next.modify&&ManualReloadVisual::Patch(indices,palette,count,next.delta,next.hide);
}
bool PrepareManualReloadRigid(unsigned indices,unsigned long long vertexShader,unsigned long long pixelShader,
    const float nativeParent[12],float submittedParent[12]){
    using namespace ManualReloadRenderRuntime;
    if(!VRMenu::ManualReloadActive()||indices!=2184||vertexShader!=0x65C62A5148831C58ull
        ||pixelShader!=0x6597099FD3B895DBull)return false;
    Frame next;AcquireSRWLockShared(&lock);next=frame;ReleaseSRWLockShared(&lock);
    if(!next.valid||next.frame!=G->frame_no||!ManualReloadRuntime::FastOwner(reinterpret_cast<void*>(next.owner.weapon)))return false;
    float expected[12];NativeVisualReplay::MountMultiply(next.nativeGun,next.gunFromMagazine,expected);
    // Join the actual rigid draw to the native attachment's current parent.
    if(!ManualReloadVisual::Near(expected,nativeParent,0.00003f))return false;
    if(!next.modify)return false;
    if(next.hide)memset(submittedParent,0,48);else memcpy(submittedParent,next.targetMagazine,48);
    return true;
}
void ObserveManualReloadRigid(unsigned indices,unsigned eye,unsigned long long vertexShader,unsigned long long pixelShader,
    const float nativeParent[12]){
    using namespace ManualReloadRenderRuntime;
    if(!VRMenu::ManualReloadActive()||eye>1||indices!=2184||vertexShader!=0x65C62A5148831C58ull
        ||pixelShader!=0x6597099FD3B895DBull)return;
    Frame next;AcquireSRWLockShared(&lock);next=frame;ReleaseSRWLockShared(&lock);
    if(!next.valid||next.frame!=G->frame_no)return;
    float expected[12];NativeVisualReplay::MountMultiply(next.nativeGun,next.gunFromMagazine,expected);
    if(!ManualReloadVisual::Near(expected,nativeParent,0.00003f))return;
    next.rigidEyes|=1u<<eye;
    AcquireSRWLockExclusive(&lock);frame=next;ReleaseSRWLockExclusive(&lock);
    const bool ready=next.paletteEyes==3&&next.rigidEyes==3&&next.parts==7;
    AcquireSRWLockExclusive(&ManualReloadRuntime::lock);
    if(ManualReloadRuntime::shared.native.owner==next.owner)ManualReloadRuntime::shared.renderReady=ready;
    ReleaseSRWLockExclusive(&ManualReloadRuntime::lock);
}

#if defined(METRO_TEST_HARNESS)
extern "C" bool MetroManualReloadVisualTrial(unsigned action){
    using namespace ManualReloadRenderRuntime;
    if(action==1){AcquireSRWLockExclusive(&lock);trialHeld=false;ReleaseSRWLockExclusive(&lock);return true;}
    if(action)return false;
    ManualReloadRuntime::NativeState native;bool allowed=false;
    AcquireSRWLockShared(&ManualReloadRuntime::lock);native=ManualReloadRuntime::shared.native;
    allowed=ManualReloadRuntime::shared.nativeValid&&ManualReloadRuntime::shared.session.State()==Phase::Extracting;
    ReleaseSRWLockShared(&ManualReloadRuntime::lock);if(!allowed)return false;
    Frame current;AcquireSRWLockShared(&lock);current=frame;ReleaseSRWLockShared(&lock);
    PhysicalThrowables::HandFrame hand;float reference[12],inverse[12],attachment[12];
    if(!current.valid||current.owner!=native.owner||G->frame_no-current.frame>1
        ||!GetPhysicalThrowableHand(false,&hand)||!hand.referenceValid
        ||!hand.Matches(G->frame_no,native.owner.recenter,sChargerInputLeftIndex,native.owner.epoch,native.owner.viewGeneration))return false;
    NativeVisualReplay::MountMultiply(hand.submittedFromModel,hand.modelFromReference,reference);
    if(!NativeVisualReplay::MountInverse(reference,inverse))return false;
    NativeVisualReplay::MountMultiply(inverse,current.seatedMagazine,attachment);
    AcquireSRWLockExclusive(&lock);trialOwner=native.owner;memcpy(referenceFromMagazine,attachment,48);trialHeld=true;ReleaseSRWLockExclusive(&lock);return true;
}
extern "C" bool MetroManualReloadVisualState(std::uint64_t* out,unsigned words){
    using namespace ManualReloadRenderRuntime;if(!out||words<40)return false;
    AcquireSRWLockShared(&lock);const auto p=profile;const auto f=frame;ReleaseSRWLockShared(&lock);
    const std::uint64_t values[40]={p.valid?1u:0u,p.identity,p.owner.weapon,reinterpret_cast<std::uintptr_t>(p.hud),
        reinterpret_cast<std::uintptr_t>(p.resource),reinterpret_cast<std::uintptr_t>(p.magazineHud),reinterpret_cast<std::uintptr_t>(p.magazineResource),
        f.valid?1u:0u,f.frame,f.paletteEyes,f.rigidEyes,f.parts,f.modify?1u:0u,f.hide?1u:0u};
    memcpy(out,values,sizeof(values));
    // Float bit patterns occupy separate uint64 words; exact render values,
    // no lossy decimal formatting or logging inside the rendering callbacks.
    for(unsigned i=0;i<12;++i){std::uint32_t bits=0;memcpy(&bits,f.targetMagazine+i,4);out[14+i]=bits;memcpy(&bits,f.seatedMagazine+i,4);out[26+i]=bits;}
    return true;
}
#endif
