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
    float jointFromMagazine[12]={};bool jointBound=false;
    bool valid=false;
};
struct Frame {
    Owner owner;unsigned frame=~0u,paletteEyes=0,rigidEyes=0,parts=0;
    float nativeGun[12]={},submittedGun[12]={},gunFromMagazine[12]={};
    float magazineJoint[12]={};
    float rigidTolerance[3]={.00003f,.00003f,.00003f};
    float seatedMagazine[12]={},targetMagazine[12]={},delta[12]={};
    float boltDelta[12]={},boltDistance=0;
    bool boltMove=false,jointBound=false,collisionReady=false;
    bool valid=false,modify=false,hide=false;
};
static SRWLOCK lock=SRWLOCK_INIT;
static Profile profile;
static Frame frame;
static ManualReloadHandling::Handling handling;
static ManualReloadHandling::Sample handlingSample;
static unsigned handlingFrame=~0u;
static ReloadMagazineAppearance::Snapshot currentAppearance,heldAppearance;
static std::unique_ptr<ReloadMagazineAppearance::FreshPoses> freshPoses;
static Owner appearanceOwner;
static unsigned appearanceFrames[3]={~0u,~0u,~0u};
static std::uint64_t contentsReadyLifetime=0;
static std::uintptr_t contentsReadyAsset=0;
static unsigned contentsReadyMask=0;
static bool ContentsReady(const Owner& owner){
    AcquireSRWLockShared(&lock);
    const bool ready=freshPoses&&appearanceOwner==owner&&currentAppearance.mask==7
        &&contentsReadyMask==7&&contentsReadyLifetime==owner.lifetime&&contentsReadyAsset==currentAppearance.asset;
    ReleaseSRWLockShared(&lock);return ready;
}
static void FreezeAppearance(){
    AcquireSRWLockExclusive(&lock);heldAppearance=currentAppearance;ReleaseSRWLockExclusive(&lock);
}
// The gun's affine is supplied by the existing C25 calculation before the
// left-hand draw. No extra controller calculation or native query is issued.
struct Early {
    Owner owner;unsigned affineFrame=~0u,handFrame=~0u,lateFrame=~0u;
    float affine[12]={},usedAffine[12]={},nativeGun[12]={},portEye[12]={},rawHandEye[12]={},latePortEye[12]={},lateNativeGun[12]={};
    float receiverEye[12]={},boltEye[12]={},supplyEye[12]={},inverseCorrection[12]={};
    ManualReloadHandling::Render handled;
    bool supplyValid=false,boltValid=false;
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
        if(handling.State()!=ManualReloadHandling::Mode::Carry){handling.Reset();handlingSample={};handlingFrame=~0u;}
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
static bool Supply(const float port[12],float out[12]){
    EquipmentSnapshot snapshot;float tracking[12],mount[12];
    if(!GetEquipmentSnapshot(snapshot)
        ||!EquipmentMount(EquipmentLayout::AmmoPouch,snapshot.body,EquipmentLayout::Anchor(EquipmentLayout::AmmoPouch),tracking)
        ||!TrackingItemToHead(snapshot.head,tracking,GetTrackingWorldScale(),mount))return false;
    const float scale=ManualReloadHandling::Scale(port);
    if(!std::isfinite(scale)||scale<.25f||scale>4)return false;
    float local[12];ReloadPouchGeometry::Magazine(scale,local);
    MountMultiply(mount,local,out);for(unsigned r=0;r<3;++r)out[r*4+3]-=G->vrEyeOffsetView[0][r];
    return MountFinite(out,12);
}
static void PublishHandlingSample(const Frame& f){
    Early e;ManualReloadHandling::Handling state;
    AcquireSRWLockShared(&lock);e=early;state=handling;ReleaseSRWLockShared(&lock);
    ManualReloadHandling::Sample next;PhysicalThrowables::HandFrame hand;
    if(!e.valid||e.owner!=f.owner||e.handFrame!=f.frame||!GetPhysicalThrowableHand(false,&hand)
        ||hand.frame!=f.frame||!hand.referenceValid)return;
    MountMultiply(e.rawHandEye,hand.modelFromReference,next.rawReference);
    float visible[12];MountMultiply(hand.submittedFromModel,hand.modelFromReference,visible);
    MountMultiply(G->vrViewCorrection3x4,visible,next.visibleReference);
    MountMultiply(G->vrViewCorrection3x4,f.seatedMagazine,next.seat);MountMultiply(G->vrViewCorrection3x4,f.targetMagazine,next.magazine);
    memcpy(next.supply,e.supplyEye,48);next.supplyValid=e.supplyValid;
    memcpy(next.boltHome,e.boltEye,48);memcpy(next.receiver,e.receiverEye,48);next.boltValid=e.boltValid;
    if(state.HasMagazine()){
        float worldReference[12];MountMultiply(hand.worldFromModel,hand.modelFromReference,worldReference);
        MountMultiply(worldReference,state.Attachment(),next.worldMagazine);
        ManualReloadDropsRuntime::SampleMotion(hand,f.owner,state.Attachment(),next);
    }
    next.guideAngle=e.handled.angle;next.guidePositionError=e.handled.positionError;next.guideRotationError=e.handled.rotationError;
    next.guideBlend=e.handled.blend;next.boltDistance=f.boltDistance;
    float desired[12];if(state.HasMagazine()){
        MountMultiply(e.handled.targetReference,state.Attachment(),desired);
        next.guideVisible=e.handled.valid&&e.handled.guide&&ManualReloadHandling::NearPose(desired,next.magazine,.002f*GetTrackingWorldScale());
    }else if(state.State()==ManualReloadHandling::Mode::Bolt){
        next.guideVisible=e.handled.valid&&e.handled.blend>=1&&ManualReloadHandling::NearPose(e.handled.targetReference,next.visibleReference,.002f*GetTrackingWorldScale());
    }
    next.valid=MountFinite(next.rawReference,12)&&MountFinite(next.visibleReference,12)&&MountFinite(next.seat,12)&&MountFinite(next.magazine,12);
    AcquireSRWLockExclusive(&lock);handlingSample=next;handlingFrame=f.frame;ReleaseSRWLockExclusive(&lock);
}
static bool CollisionEnvelope(const Profile& p,const float gunFromMagazine[12],unsigned count){
    if(p.collisionValid&&p.collisionCount==count)return true;
    float inverse[12],bounds[12];if(!p.valid||!p.rootAsset||!MountInverse(gunFromMagazine,inverse))return false;
    __try {
        const auto* skin=*reinterpret_cast<const float* const*>(p.resource+0x50);if(!skin)return false;
        const auto* visible=reinterpret_cast<const std::uint32_t*>(p.resource+0x10);
        const std::uint32_t selected[]={visible[0]&0xfffffffcu,visible[1]&0x0003ffffu,0u,0u};
        std::uint64_t cartridges=((std::uint64_t(visible[1])<<32)|visible[0])>>2;
        cartridges&=(1ull<<45)-1;unsigned visibleCount=0;while(cartridges){cartridges&=cartridges-1;++visibleCount;}
        if(visibleCount!=count)return false;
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
    Phase phase,bool busy,bool handHeld,bool detached,const float nativeParent[12],const float submittedParent[12],Frame& result){
    AcquireSRWLockShared(&lock);result=frame;ReleaseSRWLockShared(&lock);
    if(result.valid&&result.owner==p.owner&&result.frame==G->frame_no)
        return ManualReloadVisual::Near(result.nativeGun,nativeParent);
    result=Frame{};result.owner=p.owner;result.frame=G->frame_no;
    float gunWorld[12],magWorld[12],inverse[12];
    if(!World(p.hud,gunWorld)||!World(p.magazineHud,magWorld)||!MountInverse(gunWorld,inverse))return false;
    MountMultiply(inverse,magWorld,result.gunFromMagazine);
    __try {const auto* skin=*reinterpret_cast<const float* const*>(p.resource+0x50);
        if(!skin||!MountFinite(skin+49*36+12,12))return false;
        memcpy(result.magazineJoint,skin+49*36+12,48);
    }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
    result.jointBound=p.jointBound;
    if(p.jointBound)MountMultiply(result.magazineJoint,p.jointFromMagazine,result.gunFromMagazine);
    result.collisionReady=CollisionEnvelope(p,result.gunFromMagazine,
        unsigned(InterlockedCompareExchange(&ManualReloadRuntime::fastVisualCount,0,0)));
    // A supply-count update can precede the native follower/visibility update
    // by one frame. It must still suspend physical progress, but an already
    // owned detached magazine must remain hidden during that transition.
    if(!result.collisionReady&&!(p.jointBound&&(detached||(busy&&(handHeld||phase==Phase::Empty)))))return false;
    if(!MountFinite(nativeParent,12)||!MountFinite(submittedParent,12))return false;
    memcpy(result.nativeGun,nativeParent,48);memcpy(result.submittedGun,submittedParent,48);
    if(!ManualReloadVisual::RigidJoinTolerance(gunWorld,magWorld,nativeParent,result.rigidTolerance,inverse))return false;
    MountMultiply(submittedParent,result.gunFromMagazine,result.seatedMagazine);
    memcpy(result.targetMagazine,result.seatedMagazine,48);
    result.modify=detached||(busy&&phase!=Phase::NeedsCycle);result.hide=detached||phase==Phase::Empty;
    Early e;ManualReloadHandling::Handling handler;
    AcquireSRWLockShared(&lock);e=early;handler=handling;ReleaseSRWLockShared(&lock);
    if(e.valid&&e.owner==p.owner&&e.handFrame==G->frame_no){
        // Reuse the native magazine as a placement preview while the reload
        // settings page owns input. No second draw, mesh, inventory item or
        // renderer is created; normal gun presentation returns on page exit.
        if(!busy&&VRMenu::IsOpen()&&VRMenu::CurrentTab()==5&&e.supplyValid){
            MountMultiply(e.inverseCorrection,e.supplyEye,result.targetMagazine);result.hide=false;result.modify=true;
        }
        // Fresh supply has its own cached rigid draw. Keep the native gun
        // magazine hidden while empty instead of moving that draw to the pouch.
        if(handler.Identity()==p.owner&&e.handled.valid&&e.handled.magazineOverride){
            MountMultiply(e.inverseCorrection,e.handled.magazine,result.targetMagazine);result.hide=false;result.modify=true;
        }
        if(handler.Identity()==p.owner&&handler.State()==ManualReloadHandling::Mode::Bolt&&e.handled.valid){
            PhysicalThrowables::HandFrame hand;
            if(GetPhysicalThrowableHand(false,&hand)&&hand.frame==G->frame_no&&hand.referenceValid){
                float reference[12],visible[12];MountMultiply(hand.submittedFromModel,hand.modelFromReference,reference);
                MountMultiply(G->vrViewCorrection3x4,reference,visible);const float scale=ManualReloadHandling::Scale(e.receiverEye);
                float error=0;for(unsigned r=0;r<3;++r)error+=(visible[r*4+3]-e.handled.targetReference[r*4+3])*e.receiverEye[r*4+2]/(scale*scale);
                result.boltDistance=ManualReloadGuide::Clamp(e.handled.boltDistance-error,0,ManualReloadGuide::BoltTravel);
                __try {const auto* skin=*reinterpret_cast<const float* const*>(p.resource+0x50);float inverseRoot[12],moved[12];
                    const float slide[12]={1,0,0,0,0,1,0,0,0,0,1,-result.boltDistance};
                    if(skin&&MountInverse(skin+12,inverseRoot)){
                        MountMultiply(skin+12,slide,moved);MountMultiply(moved,inverseRoot,result.boltDelta);result.boltMove=result.boltDistance>.000001f;
                        if(result.boltMove)result.modify=true;
                    }
                }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
            }
        }
    }
    if(busy&&handHeld){
        bool held=false;float attachment[12]={};
        if(handler.Identity()==p.owner&&handler.HasMagazine()){
            memcpy(attachment,handler.Attachment(),48);held=true;
        }
#if defined(METRO_TEST_HARNESS)
        if(!held){AcquireSRWLockShared(&lock);held=trialHeld&&trialOwner==p.owner;
            if(held)memcpy(attachment,referenceFromMagazine,48);ReleaseSRWLockShared(&lock);}
#endif
        if(held){PhysicalThrowables::HandFrame hand;
            if(!GetPhysicalThrowableHand(false,&hand)||!hand.referenceValid
                ||!hand.Matches(G->frame_no,p.owner.recenter,sChargerInputLeftIndex,p.owner.epoch,p.owner.viewGeneration))return false;
            float reference[12];MountMultiply(hand.submittedFromModel,hand.modelFromReference,reference);
            MountMultiply(reference,attachment,result.targetMagazine);if(!MountFinite(result.targetMagazine,12))return false;
        }else result.hide=phase==Phase::Held||phase==Phase::AwaitUnload||phase==Phase::Inserting;
    }
    // The shell is rendered through the existing independent item pass while
    // held. Hide its native gun subtree so switching guns cannot own its lifetime.
    if(handler.State()==ManualReloadHandling::Mode::Carry&&busy){result.hide=true;result.modify=true;}
    // Native animations can abort the command session while its magazine is
    // still detached. The persistent, acknowledged gun state owns visibility;
    // physical progress continues to require the coherent collision envelope.
    if(detached){result.hide=true;result.modify=true;}
    if(!ManualReloadVisual::MagazineDelta(submittedParent,result.gunFromMagazine,result.targetMagazine,result.delta))return false;
    result.valid=true;NoteLate(result);PublishHandlingSample(result);return true;
}
}

static bool RefreshManualReloadHeldSample(){
    using namespace ManualReloadRenderRuntime;
    ManualReloadHandling::Handling held;ManualReloadHandling::Sample next;
    AcquireSRWLockShared(&lock);held=handling;next=handlingSample;ReleaseSRWLockShared(&lock);
    if(!held.HasMagazine()||!G->vrCachedViewValid)return false;
    PhysicalThrowables::HandFrame hand;if(!GetPhysicalThrowableHand(false,&hand)||G->frame_no-hand.frame>1||!hand.referenceValid)return false;
    // Use the completed hand's own world chart. Input can precede this frame's
    // hand draw; mixing its prior eye matrix with a new camera would move it.
    float reference[12];MountMultiply(hand.worldFromModel,hand.modelFromReference,reference);
    MountMultiply(reference,held.Attachment(),next.worldMagazine);
    MountMultiply(G->vrCachedView3x4,reference,next.visibleReference);memcpy(next.rawReference,next.visibleReference,48);
    MountMultiply(G->vrCachedView3x4,next.worldMagazine,next.magazine);
    if(hand.frame==G->frame_no)ManualReloadDropsRuntime::SampleMotion(hand,held.Identity(),held.Attachment(),next);
    next.valid=MountFinite(next.worldMagazine,12)&&MountFinite(next.visibleReference,12);
    AcquireSRWLockExclusive(&lock);
    if(handling.Identity()==held.Identity()&&handling.HasMagazine()){handlingSample=next;handlingFrame=hand.frame;}
    ReleaseSRWLockExclusive(&lock);return next.valid;
}
bool GetHeldReloadPose(float out[12]){
    using namespace ManualReloadRenderRuntime;
    if(!out||!VRMenu::ManualReloadActive()||!IsGameplayModeActive()||IsNativeMainMenuCached()||!G->vrCachedViewValid)return false;
    RefreshManualReloadHeldSample();ManualReloadHandling::Handling held;ManualReloadHandling::Sample sample;
    AcquireSRWLockShared(&lock);held=handling;sample=handlingSample;ReleaseSRWLockShared(&lock);
    if(held.State()!=ManualReloadHandling::Mode::Carry||!sample.valid)return false;
    float inverse[12],view[12];if(!MountInverse(G->vrViewCorrection3x4,inverse))return false;
    MountMultiply(inverse,G->vrCachedView3x4,view);
    MountMultiply(view,held.HandHeld()?sample.worldMagazine:held.ReleaseWorld(),out);return MountFinite(out,12);
}
bool GetReloadHoldingCurls(float out[5]){
    if(!out||!VRMenu::ManualReloadActive()||!IsGameplayModeActive()
        ||IsNativeMainMenuCached()||ScriptedHandPerformanceActive()||VRMenu::GetSettings().gamepadMode)return false;
    AcquireSRWLockShared(&ManualReloadRenderRuntime::lock);
    const bool held=ManualReloadRenderRuntime::handling.HasMagazine();
    ReleaseSRWLockShared(&ManualReloadRenderRuntime::lock);
    if(held)ManualReloadGrip::Curls(out);return held;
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
    if(p.jointBound){
        __try {const auto* skin=*reinterpret_cast<const float* const*>(p.resource+0x50);float relative[12];
            if(!skin||!MountFinite(skin+49*36+12,12))return;
            MountMultiply(skin+49*36+12,p.jointFromMagazine,relative);
            MountMultiply(current.nativeGun,relative,nativeMag);
        }__except(EXCEPTION_EXECUTE_HANDLER){return;}
    }
    MountMultiply(current.affine,nativeMag,current.portEye);
    if(!MountFinite(current.portEye,12)||!MountFinite(current.nativeGun,12))return;
    memcpy(current.usedAffine,current.affine,48);memcpy(current.rawHandEye,eyeFromHand,48);
    memcpy(current.inverseCorrection,inverse,48);current.supplyValid=Supply(current.portEye,current.supplyEye);current.boltValid=false;
    __try {const auto* skin=*reinterpret_cast<const float* const*>(p.resource+0x50);float root[12],bolt[12];
        const float datum[12]={1,0,0,.03955078125f,0,1,0,.02105712890625f,0,0,1,-.02838134765625f};
        if(skin){MountMultiply(current.nativeGun,skin+12,root);MountMultiply(current.affine,root,current.receiverEye);
            MountMultiply(current.nativeGun,skin+51*36+12,bolt);MountMultiply(current.affine,bolt,root);MountMultiply(root,datum,current.boltEye);
            current.boltValid=MountFinite(current.receiverEye,12)&&MountFinite(current.boltEye,12);}
    }__except(EXCEPTION_EXECUTE_HANDLER){current.boltValid=false;}
    current.handled={};
    current.handFrame=G->frame_no;current.lateFrame=~0u;current.valid=true;
    AcquireSRWLockExclusive(&lock);early=current;ReleaseSRWLockExclusive(&lock);
}

bool ConstrainManualReloadHand(float eyeFromHand[12],float eyeFromWatch[12]){
    using namespace ManualReloadRenderRuntime;
    Early current;ManualReloadHandling::Handling handler;
    AcquireSRWLockShared(&lock);current=early;handler=handling;ReleaseSRWLockShared(&lock);
    if(VRMenu::ManualReloadActive()&&current.valid&&current.handFrame==G->frame_no
        &&handler.Identity()==current.owner&&handler.State()!=ManualReloadHandling::Mode::None){
        float reference[12];MountMultiply(eyeFromHand,HealingVisual::ModelFromGrip(),reference);
        auto handled=handler.Evaluate(reference,current.portEye,current.supplyEye,G->vrCachedView3x4,current.boltEye,current.receiverEye,GetTickCount64());
        AcquireSRWLockExclusive(&lock);if(early.owner==current.owner&&early.handFrame==G->frame_no)early.handled=handled;ReleaseSRWLockExclusive(&lock);
        if(handled.valid&&handled.hand){
            float inverseGrip[12],inverseHand[12],desired[12],delta[12],watch[12];
            if(!MountInverse(HealingVisual::ModelFromGrip(),inverseGrip)||!MountInverse(eyeFromHand,inverseHand))return false;
            MountMultiply(handled.reference,inverseGrip,desired);MountMultiply(desired,inverseHand,delta);MountMultiply(delta,eyeFromWatch,watch);
            memcpy(eyeFromHand,desired,48);memcpy(eyeFromWatch,watch,48);return true;
        }return false;
    }
#if defined(METRO_TEST_HARNESS)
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
    held=handling.Identity()==p.owner&&handling.HasMagazine();if(held)memcpy(grab,handling.Attachment(),48);
#if defined(METRO_TEST_HARNESS)
    if(!held){held=trialHeld&&trialOwner==p.owner;if(held)memcpy(grab,referenceFromMagazine,48);}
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
    ManualReloadRuntime::NativeState native;Phase phase;bool busy=false,handHeld=false,detached=false,valid=false;
    AcquireSRWLockShared(&ManualReloadRuntime::lock);
    native=ManualReloadRuntime::shared.native;valid=ManualReloadRuntime::shared.nativeValid;
    phase=ManualReloadRuntime::shared.session.State();busy=ManualReloadRuntime::shared.session.Busy();
    handHeld=ManualReloadRuntime::shared.session.HandHeld();
    detached=ManualReloadRuntime::shared.magazineDetached&&native.ammo.magazine==0
        &&ManualReloadRuntime::SameMagazineGun(ManualReloadRuntime::shared.magazineOwner,native.owner);
    ReleaseSRWLockShared(&ManualReloadRuntime::lock);
    if(!valid||!ManualReloadRuntime::FastOwner(reinterpret_cast<void*>(native.owner.weapon)))return false;
    const auto p=CurrentProfile(native.owner,native.hud);
    if(!p.valid||!MatchPalette(p,indices,palette,count))return false;
    Frame next;if(!BeginFrame(p,phase,busy,handHeld,detached,nativeParent,submittedParent,next))return false;
    if(!eye){
        const auto slot=ReloadMagazineAppearance::Slot(indices);float inverse[12];
        if(slot<3&&MountInverse(next.gunFromMagazine,inverse)){
            AcquireSRWLockExclusive(&lock);
            if(appearanceOwner!=p.owner){currentAppearance={};appearanceOwner=p.owner;
                currentAppearance.lifetime=p.owner.lifetime;currentAppearance.asset=reinterpret_cast<std::uintptr_t>(p.resource);}
            auto* copy=currentAppearance.palette[slot];memset(copy,0,sizeof(currentAppearance.palette[slot]));
            memcpy(copy,palette,4*sizeof(float));memcpy(currentAppearance.material[slot],nativeParent+12,4*sizeof(float));
            for(unsigned i=0;i<ManualReloadVisual::Bones(indices);++i){const auto global=ManualReloadVisual::Global(indices,i);
                const auto* m=palette+4+i*12;
                if(global>=2&&global<=49&&!ManualReloadVisual::Zero(m))MountMultiply(inverse,m,copy+4+i*12);}
            currentAppearance.mask|=1u<<slot;appearanceFrames[slot]=G->frame_no;
            // Native unload keeps the carried count. Never overwrite a held
            // unit with the empty gun's fresh-supply preview on weapon return.
            if(phase==Phase::Held&&handling.Identity()==p.owner&&handling.HasMagazine()){
                memcpy(heldAppearance.palette[slot],copy,sizeof(currentAppearance.palette[slot]));
                memcpy(heldAppearance.material[slot],currentAppearance.material[slot],sizeof(currentAppearance.material[slot]));}
            ReleaseSRWLockExclusive(&lock);
        }
    }
    next.paletteEyes|=1u<<eye;next.parts|=indices==19221?1u:indices==7560?2u:4u;
    AcquireSRWLockExclusive(&lock);frame=next;ReleaseSRWLockExclusive(&lock);
    // Returning false in Ready leaves the original native CB bound, byte-for-byte.
    if(phase==Phase::NeedsCycle&&indices!=19221)return false;
    return next.modify&&ManualReloadVisual::Patch(indices,palette,count,next.delta,next.hide,next.boltMove?next.boltDelta:nullptr);
}
bool GetReloadContentsSnapshot(bool held,ReloadMagazineAppearance::Snapshot* out){
    using namespace ManualReloadRenderRuntime;if(!out)return false;
    unsigned freshAmount=0;bool fresh=!held;ManualReload::Owner freshOwner;
    if(!held){AcquireSRWLockShared(&ManualReloadRuntime::lock);
        const auto& state=ManualReloadRuntime::shared;
        freshAmount=(std::min)(state.native.ammo.capacity,state.native.ammo.reserve);
        freshOwner=state.native.owner;
        const bool valid=state.nativeValid&&state.native.ammo.capacity==30;
        ReleaseSRWLockShared(&ManualReloadRuntime::lock);if(!valid||!freshAmount)return false;}
    AcquireSRWLockShared(&lock);const auto& source=held?heldAppearance:currentAppearance;
    bool valid=source.mask==7&&source.lifetime==CurrentManualReloadEngineLifetime()
        &&(held||appearanceOwner==freshOwner);
    if(held){fresh=handling.Carried().fresh;freshAmount=handling.Carried().amount;}
    if(valid){*out=source;if(fresh)valid=freshPoses&&ReloadMagazineAppearance::ApplyFresh(*freshPoses,freshAmount,*out);}
    ReleaseSRWLockShared(&lock);return valid;
}
bool SetReloadFreshPoses(const ReloadMagazineAppearance::FreshPoses* poses){
    if(!poses)return false;
    std::unique_ptr<ReloadMagazineAppearance::FreshPoses> copy(new(std::nothrow) ReloadMagazineAppearance::FreshPoses(*poses));
    if(!copy)return false;
    AcquireSRWLockExclusive(&ManualReloadRenderRuntime::lock);
    ManualReloadRenderRuntime::freshPoses=std::move(copy);
    ReleaseSRWLockExclusive(&ManualReloadRenderRuntime::lock);return true;
}
bool GetReloadContentsIdentity(unsigned slot,std::uint64_t* lifetime,std::uintptr_t* asset){
    using namespace ManualReloadRenderRuntime;if(slot>=3||!lifetime||!asset)return false;
    AcquireSRWLockShared(&lock);const bool valid=appearanceFrames[slot]==G->frame_no&&(currentAppearance.mask&(1u<<slot));
    if(valid){*lifetime=currentAppearance.lifetime;*asset=currentAppearance.asset;}
    ReleaseSRWLockShared(&lock);return valid;
}
void SetReloadContentsVisualReady(std::uint64_t lifetime,std::uintptr_t asset,unsigned mask){
    using namespace ManualReloadRenderRuntime;AcquireSRWLockExclusive(&lock);
    contentsReadyLifetime=lifetime;contentsReadyAsset=asset;contentsReadyMask=mask;ReleaseSRWLockExclusive(&lock);
}
bool GetReloadPouchPose(float mount[12],bool* fresh,float* magazineScale){
    if(!mount||!fresh||!magazineScale||!VRMenu::ManualReloadActive()||!IsGameplayModeActive()
        ||IsNativeMainMenuCached()||IsPauseMenuExpected()||IsInventoryMenuHeld()||IsJournalPresented()
        ||VRMenu::IsOpen()||VRMenu::GetSettings().gamepadMode)return false;
    EquipmentSnapshot snapshot;float tracking[12];
    if(!GetEquipmentSnapshot(snapshot)
        ||!EquipmentMount(EquipmentLayout::AmmoPouch,snapshot.body,EquipmentLayout::Anchor(EquipmentLayout::AmmoPouch),tracking)
        ||!NativeVisualReplay::TrackingItemToHead(snapshot.head,tracking,GetTrackingWorldScale(),mount))return false;
    AcquireSRWLockShared(&ManualReloadRuntime::lock);
    const auto& shared=ManualReloadRuntime::shared;
    *fresh=shared.nativeValid&&shared.native.owner.epoch==snapshot.body.epoch&&shared.native.ammo.reserve!=0;
    const auto owner=shared.native.owner;
    ReleaseSRWLockShared(&ManualReloadRuntime::lock);
    *magazineScale=1;
    if(*fresh){
        AcquireSRWLockShared(&ManualReloadRenderRuntime::lock);
        const auto& cached=ManualReloadRenderRuntime::early;
        *fresh=cached.valid&&cached.owner==owner&&G->frame_no-cached.handFrame<=1;
        if(*fresh)*magazineScale=ManualReloadHandling::Scale(cached.portEye);
        ReleaseSRWLockShared(&ManualReloadRenderRuntime::lock);
        if(!std::isfinite(*magazineScale)||*magazineScale<.25f||*magazineScale>4){*fresh=false;*magazineScale=1;}
    }
    return true;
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
    if(!ManualReloadVisual::RigidParentNear(expected,nativeParent,next.rigidTolerance))return false;
    if(!next.jointBound){AcquireSRWLockExclusive(&lock);
        if(profile.valid&&profile.owner==next.owner&&!profile.jointBound){
            profile.jointBound=ManualReloadVisual::JointAttachment(next.nativeGun,next.magazineJoint,nativeParent,profile.jointFromMagazine);
            if(profile.jointBound)profile.collisionValid=false;
        }
        ReleaseSRWLockExclusive(&lock);
    }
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
    if(!ManualReloadVisual::RigidParentNear(expected,nativeParent,next.rigidTolerance))return;
    next.rigidEyes|=1u<<eye;
    AcquireSRWLockExclusive(&lock);frame=next;ReleaseSRWLockExclusive(&lock);
    const bool ready=next.collisionReady&&next.paletteEyes==3&&next.rigidEyes==3&&next.parts==7;
    AcquireSRWLockExclusive(&ManualReloadRuntime::lock);
    if(ready&&ManualReloadRuntime::shared.native.owner==next.owner){
        ManualReloadRuntime::shared.renderReady=true;ManualReloadRuntime::shared.renderOwner=next.owner;ManualReloadRuntime::shared.renderFrame=next.frame;
    }
    ReleaseSRWLockExclusive(&ManualReloadRuntime::lock);
}

#if defined(METRO_TEST_HARNESS)
extern "C" bool MetroManualReloadHandlingState(std::uint64_t* out,unsigned words){
    using namespace ManualReloadRenderRuntime;if(!out||words<120)return false;
    ManualReloadHandling::Handling h;ManualReloadHandling::Sample s;unsigned f=~0u;
    AcquireSRWLockShared(&lock);h=handling;s=handlingSample;f=handlingFrame;ReleaseSRWLockShared(&lock);
    memset(out,0,120*sizeof(*out));out[0]=unsigned(h.State());out[1]=h.Consumes()?1u:0u;out[2]=s.valid?1u:0u;out[3]=f;
    AcquireSRWLockShared(&ManualReloadRuntime::lock);
    out[4]=ManualReloadRuntime::shared.inputAllowed?1u:0u;out[5]=ManualReloadRuntime::shared.renderFrame;
    out[6]=ManualReloadRuntime::shared.returningAttached?1u:0u;out[7]=unsigned(ManualReloadRuntime::shared.session.State());
    out[114]=ManualReloadRuntime::shared.queuedAt;out[115]=ManualReloadRuntime::shared.revision;
    ReleaseSRWLockShared(&ManualReloadRuntime::lock);
    const float values[]={s.guideAngle,s.guidePositionError,s.guideRotationError,s.guideBlend,s.boltDistance};
    for(unsigned i=0;i<5;++i){std::uint32_t bits=0;memcpy(&bits,values+i,4);out[8+i]=bits;}
    out[13]=s.guideVisible?1u:0u;out[14]=s.supplyValid?1u:0u;out[15]=s.boltValid?1u:0u;
    const float* arrays[]={s.rawReference,s.visibleReference,s.seat,s.magazine,s.supply,s.boltHome,s.receiver,s.worldMagazine};
    for(unsigned a=0;a<8;++a)for(unsigned i=0;i<12;++i){std::uint32_t bits=0;memcpy(&bits,arrays[a]+i,4);out[16+a*12+i]=bits;}
    out[112]=h.Identity().weapon;out[113]=h.Identity().epoch;out[116]=G->frame_no;
    out[117]=unsigned(InterlockedCompareExchange(&ManualReloadRuntime::fastEligible,0,0));return true;
}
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
