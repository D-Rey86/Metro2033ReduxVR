namespace ManualReloadRenderRuntime {
using namespace NativeVisualReplay;
using namespace ManualReload;
struct Profile {
    Owner owner;std::uintptr_t identity=0;
    const BYTE* hud=nullptr;const BYTE* resource=nullptr;
    const BYTE* magazineHud=nullptr;const BYTE* magazineResource=nullptr;
    const WeaponCollisionGeometry::Asset* rootAsset=nullptr;
    float collisionBounds[12]={};unsigned collisionCount=~0u;
    bool collisionValid=false;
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
// The gun's affine is supplied by the existing C25 calculation before the
// left-hand draw. No extra controller calculation or native query is issued.
struct Early {
    Owner owner;unsigned affineFrame=~0u,handFrame=~0u,lateFrame=~0u;
    float affine[12]={},usedAffine[12]={},nativeGun[12]={},portEye[12]={},rawHandEye[12]={},latePortEye[12]={},lateNativeGun[12]={};
    bool affineValid=false,valid=false;
};
static Early early;
#if defined(METRO_TEST_HARNESS)
static bool trialHeld=false;
static Owner trialOwner;
static float referenceFromMagazine[12]={};
static bool trialRock=false;
static ManualReloadGuide::RockGrab rockGrab;
static ManualReloadGuide::Projection rockProjection;
static unsigned rockFrame=~0u;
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
                    result.rootAsset=root.asset;
                    result.valid=matches==1&&result.resource&&result.magazineResource
                        &&result.resource[0x89]==52&&result.magazineResource[0x89]==1;
                }
            }__except(EXCEPTION_EXECUTE_HANDLER){result.valid=false;}
        }
        AcquireSRWLockExclusive(&lock);profile=result;frame=Frame{};
#if defined(METRO_TEST_HARNESS)
        trialHeld=false;
        trialRock=false;rockGrab.Reset();rockProjection={};rockFrame=~0u;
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
static bool CollisionEnvelope(const Profile& p,const float gunFromMagazine[12],unsigned count){
    if(p.collisionValid&&p.collisionCount==count)return true;
    float inverse[12],bounds[12];if(!p.valid||!p.rootAsset||!MountInverse(gunFromMagazine,inverse))return false;
    __try {
        const auto* skin=*reinterpret_cast<const float* const*>(p.resource+0x50);if(!skin)return false;
        const auto* visible=reinterpret_cast<const std::uint32_t*>(p.resource+0x10);
        const std::uint32_t selected[]={visible[0]&0xfffffffcu,visible[1]&0x0003ffffu,0u,0u};
        bool movingVisible=false;for(unsigned i=0;i<p.rootAsset->count;++i){const unsigned bone=p.rootAsset->influences[i].bone;
            if(selected[bone/32]&(1u<<(bone%32))){movingVisible=true;break;}}
        WorldContact::Affine parent;memcpy(parent.m,inverse,48);WorldContact::Vec low,high;
        if(movingVisible){
            if(!WeaponCollisionGeometry::Bounds(*p.rootAsset,skin+12,52,36,selected,parent,low,high))return false;
            const float moving[]={low.x,low.y,low.z,high.x,high.y,high.z};
            if(!ManualReloadGuide::CollisionBoxes(moving,bounds))return false;
        }else if(!ManualReloadGuide::CollisionBoxes(nullptr,bounds))return false;
    }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
    bool accepted=false;AcquireSRWLockExclusive(&lock);
    if(profile.valid&&profile.owner==p.owner&&profile.identity==p.identity){
        memcpy(profile.collisionBounds,bounds,sizeof(bounds));profile.collisionCount=count;profile.collisionValid=true;accepted=true;
    }ReleaseSRWLockExclusive(&lock);return accepted;
}
static void NoteLate(const Frame& next){
    float port[12];MountMultiply(G->vrViewCorrection3x4,next.seatedMagazine,port);
    AcquireSRWLockExclusive(&lock);
    if(early.valid&&early.owner==next.owner&&early.handFrame==next.frame){
        early.lateFrame=next.frame;memcpy(early.latePortEye,port,48);memcpy(early.lateNativeGun,next.nativeGun,48);
    }
    ReleaseSRWLockExclusive(&lock);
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
    if(!CollisionEnvelope(p,result.gunFromMagazine,unsigned(InterlockedCompareExchange(&ManualReloadRuntime::fastVisualCount,0,0))))return false;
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
    result.valid=true;NoteLate(result);return true;
}
}

void NoteManualReloadGunAffine(const float firstEyeAffine[12]){
    using namespace ManualReloadRenderRuntime;
    if(!VRMenu::ManualReloadActive()||!MountFinite(firstEyeAffine,12))return;
    ManualReloadRuntime::NativeState native;bool valid=false;
    AcquireSRWLockShared(&ManualReloadRuntime::lock);native=ManualReloadRuntime::shared.native;
    valid=ManualReloadRuntime::shared.nativeValid;ReleaseSRWLockShared(&ManualReloadRuntime::lock);
    if(!valid||!native.allowed||!ManualReloadRuntime::FastOwner(reinterpret_cast<void*>(native.owner.weapon)))return;
    AcquireSRWLockExclusive(&lock);
    if(early.owner!=native.owner)early=Early{};
    early.owner=native.owner;early.affineFrame=G->frame_no;early.affineValid=true;memcpy(early.affine,firstEyeAffine,48);
    ReleaseSRWLockExclusive(&lock);
}
void NoteManualReloadHand(const float eyeFromHand[12]){
    using namespace ManualReloadRenderRuntime;
    if(!VRMenu::ManualReloadActive()||!G->vrCachedViewValid||!MountFinite(eyeFromHand,12))return;
    Early current;AcquireSRWLockShared(&lock);current=early;ReleaseSRWLockShared(&lock);
    if(!current.affineValid||current.affineFrame!=G->frame_no||current.handFrame==G->frame_no)return;
    ManualReloadRuntime::NativeState native;bool valid=false;
    AcquireSRWLockShared(&ManualReloadRuntime::lock);native=ManualReloadRuntime::shared.native;
    valid=ManualReloadRuntime::shared.nativeValid;ReleaseSRWLockShared(&ManualReloadRuntime::lock);
    if(!valid||native.owner!=current.owner||!native.allowed
        ||!ManualReloadRuntime::FastOwner(reinterpret_cast<void*>(native.owner.weapon)))return;
    const auto p=CurrentProfile(native.owner,native.hud);if(!p.valid)return;
    float inverse[12],view[12],gunWorld[12],magWorld[12],nativeMag[12];
    if(!MountInverse(G->vrViewCorrection3x4,inverse)||!World(p.hud,gunWorld)||!World(p.magazineHud,magWorld))return;
    // C25's native chart is C0^-1 * cached view. The published affine already
    // includes the accepted mesh scale and first-eye offset. The hand and port
    // can therefore share eye-chart coordinates without an approximate mount.
    MountMultiply(inverse,G->vrCachedView3x4,view);
    MountMultiply(view,gunWorld,current.nativeGun);MountMultiply(view,magWorld,nativeMag);
    MountMultiply(current.affine,nativeMag,current.portEye);
    if(!MountFinite(current.portEye,12)||!MountFinite(current.nativeGun,12))return;
    memcpy(current.usedAffine,current.affine,48);memcpy(current.rawHandEye,eyeFromHand,48);
    current.handFrame=G->frame_no;current.lateFrame=~0u;current.valid=true;
    AcquireSRWLockExclusive(&lock);early=current;ReleaseSRWLockExclusive(&lock);
}

bool ConstrainManualReloadHand(float eyeFromHand[12],float eyeFromWatch[12]){
#if defined(METRO_TEST_HARNESS)
    using namespace ManualReloadRenderRuntime;
    if(!VRMenu::ManualReloadActive()||!MountFinite(eyeFromHand,12)||!MountFinite(eyeFromWatch,12))return false;
    ManualReloadRuntime::NativeState native;bool allowed=false;
    AcquireSRWLockShared(&ManualReloadRuntime::lock);native=ManualReloadRuntime::shared.native;
    allowed=ManualReloadRuntime::shared.nativeValid&&ManualReloadRuntime::shared.session.State()==Phase::Extracting;
    ReleaseSRWLockShared(&ManualReloadRuntime::lock);
    Early e;ManualReloadGuide::RockGrab grab;bool active=false;
    AcquireSRWLockShared(&lock);e=early;grab=rockGrab;active=trialRock&&trialHeld&&trialOwner==native.owner;ReleaseSRWLockShared(&lock);
    if(!allowed||!active||!e.valid||e.owner!=native.owner||e.handFrame!=G->frame_no
        ||!ManualReloadRuntime::FastOwner(reinterpret_cast<void*>(native.owner.weapon)))return false;
    float reference[12],inverseGrip[12],desired[12],inverseHand[12],delta[12],watch[12];
    MountMultiply(eyeFromHand,HealingVisual::ModelFromGrip(),reference);
    const auto projected=grab.Project(e.portEye,reference);
    if(!projected.valid||projected.positionError>.08f||projected.rotationError>.8f
        ||!MountInverse(HealingVisual::ModelFromGrip(),inverseGrip)||!MountInverse(eyeFromHand,inverseHand))return false;
    MountMultiply(projected.reference,inverseGrip,desired);MountMultiply(desired,inverseHand,delta);
    MountMultiply(delta,eyeFromWatch,watch);if(!MountFinite(desired,12)||!MountFinite(watch,12))return false;
    memcpy(eyeFromHand,desired,48);memcpy(eyeFromWatch,watch,48);
    AcquireSRWLockExclusive(&lock);rockProjection=projected;rockFrame=G->frame_no;ReleaseSRWLockExclusive(&lock);return true;
#else
    (void)eyeFromHand;(void)eyeFromWatch;return false;
#endif
}

bool GetManualReloadGunCollision(const void* hud,const void** excludedAttachment,std::uint32_t excludedBones[4]){
    using namespace ManualReloadRenderRuntime;
    if(!excludedAttachment||!excludedBones||!VRMenu::ManualReloadActive()
        ||!InterlockedCompareExchange(&ManualReloadRuntime::fastDetached,0,0))return false;
    Profile p;AcquireSRWLockShared(&lock);p=profile;ReleaseSRWLockShared(&lock);
    if(!p.valid||!p.collisionValid||p.hud!=hud||!ManualReloadRuntime::FastOwner(reinterpret_cast<void*>(p.owner.weapon)))return false;
    *excludedAttachment=p.magazineHud;excludedBones[0]=0xfffffffcu;excludedBones[1]=0x0003ffffu;excludedBones[2]=excludedBones[3]=0;return true;
}
bool GetManualReloadHandCollision(float attachment[12],float bounds[12],std::uintptr_t* identity){
    using namespace ManualReloadRenderRuntime;
    if(!attachment||!bounds||!identity||!VRMenu::ManualReloadActive()
        ||!InterlockedCompareExchange(&ManualReloadRuntime::fastDetached,0,0))return false;
    Profile p;bool held=false;float grab[12]={};
    AcquireSRWLockShared(&lock);p=profile;
#if defined(METRO_TEST_HARNESS)
    held=trialHeld&&trialOwner==p.owner;if(held)memcpy(grab,referenceFromMagazine,48);
#endif
    ReleaseSRWLockShared(&lock);
    if(!held||!p.valid||!p.collisionValid||p.collisionCount!=unsigned(InterlockedCompareExchange(&ManualReloadRuntime::fastVisualCount,0,0))
        ||!ManualReloadRuntime::FastOwner(reinterpret_cast<void*>(p.owner.weapon)))return false;
    memcpy(attachment,grab,48);memcpy(bounds,p.collisionBounds,48);
    *identity=p.identity^p.owner.weapon^(std::uintptr_t(p.collisionCount+1)*1099511628211ull);return true;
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
extern "C" bool MetroManualReloadEarlyState(std::uint64_t* out,unsigned words){
    using namespace ManualReloadRenderRuntime;if(!out||words<80)return false;
    AcquireSRWLockShared(&lock);const auto e=early;ReleaseSRWLockShared(&lock);
    memset(out,0,80*sizeof(*out));out[0]=e.valid?1u:0u;out[1]=e.handFrame;out[2]=e.affineFrame;out[3]=e.lateFrame;
    out[4]=e.owner.weapon;out[5]=e.owner.epoch;
    const float* arrays[]={e.usedAffine,e.portEye,e.rawHandEye,e.latePortEye,e.lateNativeGun,e.nativeGun};
    for(unsigned a=0;a<6;++a)for(unsigned i=0;i<12;++i){std::uint32_t bits=0;memcpy(&bits,arrays[a]+i,4);out[6+a*12+i]=bits;}
    return true;
}
extern "C" bool MetroManualReloadVisualTrial(unsigned action){
    using namespace ManualReloadRenderRuntime;
    if(action==1){AcquireSRWLockExclusive(&lock);trialHeld=false;trialRock=false;rockGrab.Reset();ReleaseSRWLockExclusive(&lock);return true;}
    if(action!=0&&action!=2)return false;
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
    ManualReloadGuide::RockGrab grab;
    if(action==2){Early e;AcquireSRWLockShared(&lock);e=early;ReleaseSRWLockShared(&lock);
        if(!e.valid||e.owner!=native.owner||G->frame_no-e.handFrame>1)return false;
        float rawReference[12];MountMultiply(e.rawHandEye,HealingVisual::ModelFromGrip(),rawReference);
        if(!grab.Capture(rawReference,e.portEye))return false;
        memcpy(attachment,grab.Attachment(),48);
    }
    AcquireSRWLockExclusive(&lock);trialOwner=native.owner;memcpy(referenceFromMagazine,attachment,48);trialHeld=true;
    trialRock=action==2;rockGrab=grab;rockProjection={};rockFrame=~0u;
    ReleaseSRWLockExclusive(&lock);return true;
}
extern "C" bool MetroManualReloadGuideState(std::uint64_t* out,unsigned words){
    using namespace ManualReloadRenderRuntime;if(!out||words<32)return false;
    AcquireSRWLockShared(&lock);const auto p=rockProjection;const auto f=rockFrame;const bool active=trialRock;
    ReleaseSRWLockShared(&lock);memset(out,0,32*sizeof(*out));out[0]=active?1u:0u;out[1]=p.valid?1u:0u;out[2]=f;
    const float scalars[]={p.angle,p.positionError,p.rotationError};
    for(unsigned i=0;i<3;++i){std::uint32_t bits=0;memcpy(&bits,scalars+i,4);out[3+i]=bits;}
    for(unsigned i=0;i<12;++i){std::uint32_t bits=0;memcpy(&bits,p.magazine+i,4);out[6+i]=bits;memcpy(&bits,p.reference+i,4);out[18+i]=bits;}
    return true;
}
extern "C" bool MetroManualReloadCollisionState(std::uint64_t* out,unsigned words){
    using namespace ManualReloadRenderRuntime;if(!out||words<32)return false;
    Profile p;AcquireSRWLockShared(&lock);p=profile;ReleaseSRWLockShared(&lock);
    memset(out,0,32*sizeof(*out));out[0]=p.collisionValid?1u:0u;out[1]=p.collisionCount;
    out[2]=unsigned(InterlockedCompareExchange(&ManualReloadRuntime::fastDetached,0,0));
    out[3]=unsigned(InterlockedCompareExchange(&ManualReloadRuntime::fastVisualCount,0,0));
    for(unsigned i=0;i<12;++i){std::uint32_t bits=0;memcpy(&bits,p.collisionBounds+i,4);out[4+i]=bits;}
    float grab[12],bounds[12];std::uintptr_t identity=0;
    out[16]=GetManualReloadHandCollision(grab,bounds,&identity)?1u:0u;out[17]=identity;out[18]=p.owner.weapon;out[19]=p.identity;
    return true;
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
