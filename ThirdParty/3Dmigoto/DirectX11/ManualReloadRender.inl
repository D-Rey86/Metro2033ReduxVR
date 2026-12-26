// Eye bits describe draw routes. AER draws the current physical eye through
// route zero, while True Stereo must qualify the native and twin routes.
static unsigned RequiredReloadDrawRoutes()
{
    return StereoTwin::gDoubleDraw ? 3u : 1u;
}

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
    bool valid=false,strip=false,bullpup=false,beltBox=false,vsv=false,tikhar=false,helsing=false,hellbreath=false,flame=false,extended=false,aksu=false;
};
struct Frame {
    Owner owner;unsigned frame=~0u,paletteEyes=0,rigidEyes=0,parts=0,helsingAmount=0;
    float nativeGun[12]={},submittedGun[12]={},gunFromMagazine[12]={};
    float magazineJoint[12]={};
    float rigidTolerance[3]={.00003f,.00003f,.00003f};
    float seatedMagazine[12]={},targetMagazine[12]={},delta[12]={};
    float boltDelta[12]={},boltDistance=0;
    float coverDelta[12]={},latchDelta[12]={},coverSkin[12]={},knobDelta[12]={};bool coverMove=false,latchMove=false;
    bool boltMove=false,jointBound=false,collisionReady=false;
    bool valid=false,modify=false,hide=false,strip=false,bullpup=false,beltBox=false,vsv=false,tikhar=false,helsing=false,hellbreath=false,flame=false,extended=false,aksu=false;
};
static SRWLOCK lock=SRWLOCK_INIT;
static Profile profile;
static Frame frame;
static ManualReloadHandling::Handling handling;
static ManualReloadHandling::Sample handlingSample;
static ManualReload::Owner handlingSampleOwner;
static unsigned handlingFrame=~0u;
static ReloadMagazineAppearance::Snapshot currentAppearance,heldAppearance;
static std::unique_ptr<ReloadMagazineAppearance::FreshPoses> freshPoses;
static std::unique_ptr<ReloadMagazineAppearance::ExtendedPoses> extendedPoses;
static volatile LONG extendedShellReady=0;
static std::unique_ptr<ReloadMagazineAppearance::StripPoses> stripPoses;
static std::unique_ptr<ReloadMagazineAppearance::BullpupPoses> bullpupPoses;
static std::unique_ptr<ReloadMagazineAppearance::BeltBoxPoses> beltBoxPoses;
static std::unique_ptr<ReloadMagazineAppearance::VSVPoses> vsvPoses;
static std::unique_ptr<ReloadMagazineAppearance::TikharPoses> tikharPoses;
static std::unique_ptr<ReloadMagazineAppearance::HelsingPoses> helsingPoses;
static std::unique_ptr<ReloadMagazineAppearance::HellbreathPoses> hellbreathPoses;
static std::unique_ptr<ReloadMagazineAppearance::FlamePose> flamePose;
static Owner appearanceOwner;
static unsigned appearanceFrames[3]={~0u,~0u,~0u};
static std::uint64_t contentsReadyLifetime=0;
static std::uintptr_t contentsReadyAsset=0;
static unsigned contentsReadyMask=0;
static bool ContentsReady(const Owner& owner){
    AcquireSRWLockShared(&lock);
    const bool poses=currentAppearance.extended?(extendedPoses&&InterlockedCompareExchange(&extendedShellReady,0,0)!=0):currentAppearance.flame?bool(flamePose):currentAppearance.hellbreath?bool(hellbreathPoses):currentAppearance.helsing?bool(helsingPoses):currentAppearance.tikhar?bool(tikharPoses):currentAppearance.vsv?bool(vsvPoses):currentAppearance.beltBox?bool(beltBoxPoses):currentAppearance.bullpup?bool(bullpupPoses):currentAppearance.strip?bool(stripPoses):bool(freshPoses);
    const bool ready=poses&&appearanceOwner==owner&&currentAppearance.mask==ReloadMagazineAppearance::RequiredMask(currentAppearance)
        &&contentsReadyMask==ReloadMagazineAppearance::RequiredMask(currentAppearance)&&contentsReadyLifetime==owner.lifetime&&contentsReadyAsset==currentAppearance.asset;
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
    ReloadPouchReserve::GrabVolume pouch;
};
static Early early;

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
            &&(!strcmp(root.asset->name,"dynamic/hud/weapon/ak/ak")||!strcmp(root.asset->name,"dynamic/hud/weapon/aksu/aksu"))){
            result.aksu=!strcmp(root.asset->name,"dynamic/hud/weapon/aksu/aksu");
            __try {
                const auto weapon=reinterpret_cast<const BYTE*>(owner.weapon);
                const unsigned count=*reinterpret_cast<const WORD*>(weapon+0xb82);
                const unsigned capacity=*reinterpret_cast<const WORD*>(weapon+0xb80);
                if(count<=16&&count<=capacity){
                    unsigned matches=0;
                    for(unsigned i=1;i<=count;++i){const auto& child=gun.models[i];
                        if(child.asset&&(!strcmp(child.asset->name,"dynamic/hud/weapon/att/att_magazin_1")||!strcmp(child.asset->name,"dynamic/hud/weapon/att/att_magazin_2"))){
                            result.extended=!strcmp(child.asset->name,"dynamic/hud/weapon/att/att_magazin_2");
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
        }else if(gun.identity&&root.hud==hud&&root.asset
            &&!strcmp(root.asset->name,"dynamic/hud/weapon/ubludok/ubludok")){
            result.hud=static_cast<const BYTE*>(root.hud);result.resource=static_cast<const BYTE*>(root.resource);
            result.rootAsset=root.asset;result.magazineHud=result.hud;result.magazineResource=result.resource;
            result.strip=true;result.jointBound=true;
            const float identity[]={1,0,0,0,0,1,0,0,0,0,1,0};memcpy(result.jointFromMagazine,identity,48);
            __try {result.valid=result.resource&&result.resource[0x89]==42;}
            __except(EXCEPTION_EXECUTE_HANDLER){result.valid=false;}
        }
        if(gun.identity&&root.hud==hud&&root.asset&&!strcmp(root.asset->name,"dynamic/hud/weapon/ognemet_mini/ognemet_dlc")){
            result=Profile{};result.owner=owner;result.identity=gun.identity;result.hud=static_cast<const BYTE*>(root.hud);
            result.resource=static_cast<const BYTE*>(root.resource);result.rootAsset=root.asset;result.magazineHud=result.hud;result.magazineResource=result.resource;
            result.flame=true;result.jointBound=true;const float identity[]={1,0,0,0,0,1,0,0,0,0,1,0};memcpy(result.jointFromMagazine,identity,48);
            __try{result.valid=result.resource&&result.resource[0x89]==37;}__except(EXCEPTION_EXECUTE_HANDLER){result.valid=false;}
        }
        if(gun.identity&&root.hud==hud&&root.asset&&!strcmp(root.asset->name,"dynamic/hud/weapon/railgun_hand/railgun_hand")){
            result=Profile{};result.owner=owner;result.identity=gun.identity;result.hud=static_cast<const BYTE*>(root.hud);
            result.resource=static_cast<const BYTE*>(root.resource);result.rootAsset=root.asset;result.magazineHud=result.hud;result.magazineResource=result.resource;
            result.hellbreath=true;result.jointBound=true;const float identity[]={1,0,0,0,0,1,0,0,0,0,1,0};memcpy(result.jointFromMagazine,identity,48);
            __try{result.valid=result.resource&&result.resource[0x89]==32;}__except(EXCEPTION_EXECUTE_HANDLER){result.valid=false;}
        }
        if(gun.identity&&root.hud==hud&&root.asset&&!strcmp(root.asset->name,"dynamic/hud/weapon/helsing/helsing")){
            result=Profile{};result.owner=owner;result.identity=gun.identity;result.hud=static_cast<const BYTE*>(root.hud);
            result.resource=static_cast<const BYTE*>(root.resource);result.rootAsset=root.asset;result.magazineHud=result.hud;result.magazineResource=result.resource;
            result.helsing=true;result.jointBound=true;const float identity[]={1,0,0,0,0,1,0,0,0,0,1,0};memcpy(result.jointFromMagazine,identity,48);
            __try{result.valid=result.resource&&result.resource[0x89]==17;}__except(EXCEPTION_EXECUTE_HANDLER){result.valid=false;}
        }
        if(gun.identity&&root.hud==hud&&root.asset&&!strcmp(root.asset->name,"dynamic/hud/weapon/tihar/tihar")){
            result=Profile{};result.owner=owner;result.identity=gun.identity;result.hud=static_cast<const BYTE*>(root.hud);
            result.resource=static_cast<const BYTE*>(root.resource);result.rootAsset=root.asset;result.magazineHud=result.hud;result.magazineResource=result.resource;
            result.tikhar=true;result.jointBound=true;const float identity[]={1,0,0,0,0,1,0,0,0,0,1,0};memcpy(result.jointFromMagazine,identity,48);
            __try {result.valid=result.resource&&result.resource[0x89]==28;}__except(EXCEPTION_EXECUTE_HANDLER){result.valid=false;}
        }
        if(gun.identity&&root.hud==hud&&root.asset&&!strcmp(root.asset->name,"dynamic/hud/weapon/vsv/vsv")){
            result.hud=static_cast<const BYTE*>(root.hud);result.resource=static_cast<const BYTE*>(root.resource);
            result.rootAsset=root.asset;result.magazineHud=result.hud;result.magazineResource=result.resource;
            result.vsv=true;result.jointBound=true;
            const float identity[]={1,0,0,0,0,1,0,0,0,0,1,0};memcpy(result.jointFromMagazine,identity,48);
            __try {result.valid=result.resource&&result.resource[0x89]==41;}__except(EXCEPTION_EXECUTE_HANDLER){result.valid=false;}
        }
        if(gun.identity&&root.hud==hud&&root.asset&&!strcmp(root.asset->name,"dynamic/hud/weapon/2012/2012")){
            result.hud=static_cast<const BYTE*>(root.hud);result.resource=static_cast<const BYTE*>(root.resource);
            result.rootAsset=root.asset;result.magazineHud=result.hud;result.magazineResource=result.resource;
            result.bullpup=true;result.jointBound=true;
            const float identity[]={1,0,0,0,0,1,0,0,0,0,1,0};memcpy(result.jointFromMagazine,identity,48);
            __try {result.valid=result.resource&&result.resource[0x89]==61;}__except(EXCEPTION_EXECUTE_HANDLER){result.valid=false;}
        }
        if(gun.identity&&root.hud==hud&&root.asset&&!strcmp(root.asset->name,"dynamic/hud/weapon/shot/shot")){
            result=Profile{};result.owner=owner;result.identity=gun.identity;result.hud=static_cast<const BYTE*>(root.hud);
            result.resource=static_cast<const BYTE*>(root.resource);result.rootAsset=root.asset;result.beltBox=true;result.jointBound=true;
            const float identity[]={1,0,0,0,0,1,0,0,0,0,1,0};memcpy(result.jointFromMagazine,identity,48);
            __try {const auto weapon=reinterpret_cast<const BYTE*>(owner.weapon);
                const unsigned count=*reinterpret_cast<const WORD*>(weapon+0xb82),capacity=*reinterpret_cast<const WORD*>(weapon+0xb80);unsigned matches=0;
                if(count<=16&&count<=capacity){for(unsigned i=1;i<=count;++i){const auto& child=gun.models[i];
                    if(child.asset&&!strcmp(child.asset->name,"dynamic/hud/weapon/att/abzac_magazin_small")){
                        result.magazineHud=static_cast<const BYTE*>(child.hud);result.magazineResource=static_cast<const BYTE*>(child.resource);++matches;}
                }}
                result.valid=matches==1&&result.resource&&result.magazineResource&&result.resource[0x89]==23&&result.magazineResource[0x89]==1;
            }__except(EXCEPTION_EXECUTE_HANDLER){result.valid=false;}
        }
        AcquireSRWLockExclusive(&lock);profile=result;frame=Frame{};
        if(handling.State()!=ManualReloadHandling::Mode::Carry){handling.Reset();handlingSample={};handlingSampleOwner={};handlingFrame=~0u;}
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
static bool Supply(const float port[12],float out[12],ReloadPouchReserve::GrabVolume& pouch,bool strip=false,bool bullpup=false,bool beltBox=false,bool vsv=false,bool tikhar=false,bool helsing=false,bool hellbreath=false,bool flame=false,bool extended=false){
    pouch.valid=false;
    EquipmentSnapshot snapshot;float tracking[12],mount[12];
    if(!GetEquipmentSnapshot(snapshot)
        ||!EquipmentMount(EquipmentLayout::AmmoPouch,snapshot.body,EquipmentLayout::Anchor(EquipmentLayout::AmmoPouch),tracking)
        ||!TrackingItemToHead(snapshot.head,tracking,GetTrackingWorldScale(),mount))return false;
    const float scale=ManualReloadHandling::Scale(port);
    if(!std::isfinite(scale)||scale<.25f||scale>4)return false;
    float local[12],bounds[12],lo[3],hi[3];
    ReloadPouchGeometry::CarrierMagazine(scale,local,strip,bullpup,beltBox,vsv,tikhar,helsing,hellbreath,flame,extended);
    ReloadMagazineDrop::BoundsFor(strip,bounds,false,false,bullpup,beltBox,vsv,false,tikhar,helsing,hellbreath,false,flame,extended);
    ReloadPouchGeometry::TransformedBounds(local,bounds,lo,hi);
    const auto carrier=ReloadPouchGeometry::CarrierFor(lo,hi,scale,false);
    if(!carrier.Slots())return false;
    ReloadPouchGeometry::FirstSlot(carrier,scale,lo,hi,false,local);
    for(unsigned r=0;r<3;++r)mount[r*4+3]-=G->vrEyeOffsetView[VRPose::PrimaryRenderEye()][r];
    MountMultiply(mount,local,out);
    ReloadPouchGeometry::GrabVolume(mount,carrier,scale,lo,hi,false,pouch);
    return MountFinite(out,12);
}
static void PublishHandlingSample(const Frame& f){
    Early e;ManualReloadHandling::Handling state;
    AcquireSRWLockShared(&lock);e=early;state=handling;ReleaseSRWLockShared(&lock);
    if(state.HasMagazine()&&state.Identity()!=f.owner&&state.Identity().lifetime==f.owner.lifetime&&(state.IsHelsing()||state.IsHellbreath()||state.IsFlame()||f.helsing||f.hellbreath||f.flame))return;
    ManualReloadHandling::Sample next;next.strip=f.strip;next.bullpup=f.bullpup;next.beltBox=f.beltBox;next.vsv=f.vsv;next.tikhar=f.tikhar;next.helsing=f.helsing;next.hellbreath=f.hellbreath;next.flame=f.flame;next.extended=f.extended;PhysicalThrowables::HandFrame hand;
    if(!e.valid||e.owner!=f.owner||e.handFrame!=f.frame||!GetPhysicalThrowableHand(false,&hand)
        ||hand.frame!=f.frame||!hand.referenceValid)return;
    MountMultiply(e.rawHandEye,hand.modelFromReference,next.rawReference);
    float visible[12];MountMultiply(hand.submittedFromModel,hand.modelFromReference,visible);
    MountMultiply(G->vrViewCorrection3x4,visible,next.visibleReference);
    if(f.strip||f.tikhar){
        AcquireSRWLockShared(&sRenderedContactLock);const auto contact=sRenderedContact;ReleaseSRWLockShared(&sRenderedContactLock);
        if(contact.valid&&f.frame-contact.frame<=1&&contact.epoch==hand.epoch&&contact.recenter==hand.recenter&&contact.device==hand.device){
            MountMultiply(hand.submittedFromModel,ChargerHandleGrab::ModelFromContactBox(contact.prologue),visible);
            MountMultiply(G->vrViewCorrection3x4,visible,next.contactHandBox);
            next.contactHandHalf=ChargerHandleGrab::ContactHalfSize(contact.prologue);
        }
    }
    MountMultiply(G->vrViewCorrection3x4,f.seatedMagazine,next.seat);MountMultiply(G->vrViewCorrection3x4,f.targetMagazine,next.magazine);
#if defined(METRO_WEAPON_HOLSTER)
    next.originalWeaponOrientation = UsesOriginalLeftHandWeaponOrientation()
        && !ReversesWinding(f.submittedGun);
#endif
    // Reuse the existing submitted-seat -> eye -> world chain used by held
    // magazines. This is the installed unit, independent of either hand pose.
    float worldFromEye[12];
    if(G->vrCachedViewValid&&MountInverse(G->vrCachedView3x4,worldFromEye)){
        MountMultiply(worldFromEye,next.seat,next.worldSeat);
        next.worldSeatValid=MountFinite(next.worldSeat,12);
    }
    memcpy(next.supply,e.supplyEye,48);next.supplyValid=e.supplyValid;next.pouch=e.pouch;
    memcpy(next.boltHome,e.boltEye,48);memcpy(next.receiver,e.receiverEye,48);next.boltValid=e.boltValid;
    if(state.HasMagazine()){
        next.helsingAmount=state.Carried().amount;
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
    }else if(state.State()==ManualReloadHandling::Mode::BoltReturn){
        next.guideVisible=e.handled.valid&&std::abs(f.boltDistance-e.handled.boltDistance)<=.000001f;
    }
    next.valid=MountFinite(next.rawReference,12)&&MountFinite(next.visibleReference,12)&&MountFinite(next.seat,12)&&MountFinite(next.magazine,12);
    AcquireSRWLockExclusive(&lock);handlingSample=next;handlingSampleOwner=f.owner;handlingFrame=f.frame;ReleaseSRWLockExclusive(&lock);
}
static bool CollisionEnvelope(const Profile& p,const float gunFromMagazine[12],unsigned count){
    if(p.collisionValid&&p.collisionCount==count)return true;
    float inverse[12],bounds[12];if(!p.valid||!p.rootAsset||!MountInverse(gunFromMagazine,inverse))return false;
    if(p.flame)std::memcpy(bounds,ManualReloadFlame::Bounds(),48);
    else __try {
        const auto* skin=*reinterpret_cast<const float* const*>(p.resource+0x50);if(!skin)return false;
        const auto* visible=reinterpret_cast<const std::uint32_t*>(p.resource+0x10);
        const std::uint32_t selected[]={visible[0]&(p.hellbreath?0xffff0006u:p.helsing?0x0001ff00u:p.tikhar?0x07fff030u:p.vsv?0x7ffffa00u:p.beltBox?0x0003f7e0u:p.bullpup?0xffffc8c0u:p.strip?0xffffffe0u:0xfffffffcu),visible[1]&(p.hellbreath?0u:p.helsing?0u:p.tikhar?0u:p.vsv?1u:p.beltBox?0u:p.bullpup?0x003fffffu:p.strip?0x0000000fu:0x0003ffffu),0u,0u};
        std::uint64_t cartridges=((std::uint64_t(visible[1])<<32)|visible[0])>>(p.hellbreath?16:p.helsing?8:p.tikhar?12:p.vsv?11:p.beltBox?12:p.bullpup?14:p.strip?6:2);
        cartridges&=(1ull<<(p.hellbreath?15:p.helsing?8:p.tikhar?15:p.vsv?20:p.beltBox?6:p.bullpup?40:p.strip?30:45))-1;unsigned visibleCount=0;while(cartridges){cartridges&=cartridges-1;++visibleCount;}
        if(visibleCount!=(p.beltBox?(std::min)(count,6u):count))return false;
        bool movingVisible=false;for(unsigned i=0;i<p.rootAsset->count;++i){const unsigned bone=p.rootAsset->influences[i].bone;
            if(selected[bone/32]&(1u<<(bone%32))){movingVisible=true;break;}}
        WorldContact::Affine parent;memcpy(parent.m,inverse,48);WorldContact::Vec low,high;
        if(movingVisible){
            if(!WeaponCollisionGeometry::Bounds(*p.rootAsset,skin+12,p.flame?37:p.hellbreath?32:p.helsing?17:p.tikhar?28:p.vsv?41:p.beltBox?23:p.bullpup?61:p.strip?42:52,36,selected,parent,low,high))return false;
            const float moving[]={low.x,low.y,low.z,high.x,high.y,high.z};
            if(!ManualReloadGuide::CollisionBoxes(moving,bounds,p.strip,p.bullpup,p.beltBox,p.vsv,p.tikhar,p.helsing,p.hellbreath,p.flame,p.extended))return false;
        }else if(!ManualReloadGuide::CollisionBoxes(nullptr,bounds,p.strip,p.bullpup,p.beltBox,p.vsv,p.tikhar,p.helsing,p.hellbreath,p.flame,p.extended))return false;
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
static bool MatchPalette(const Profile& p,unsigned indices,const float* palette,unsigned count,const float nativeParent[12]){
    const auto family=p.flame?ManualReloadVisual::Family::Flame:p.hellbreath?ManualReloadVisual::Family::Hellbreath:p.helsing?ManualReloadVisual::Family::Helsing:p.tikhar?ManualReloadVisual::Family::Tikhar:p.vsv?ManualReloadVisual::Family::VSV:p.beltBox?ManualReloadVisual::Family::BeltBox:p.bullpup?ManualReloadVisual::Family::Bullpup:p.strip?ManualReloadVisual::Family::Bastard:p.aksu?ManualReloadVisual::Family::AKSU:ManualReloadVisual::Family::Kalash;
    const unsigned bones=ManualReloadVisual::Bones(indices,family);
    if(!bones||count<4+bones*12||count>1024)return false;
    __try {
        if(p.resource[0x89]!=(p.flame?37:p.hellbreath?32:p.helsing?17:p.tikhar?28:p.vsv?41:p.beltBox?23:p.bullpup?61:p.strip?42:52)||(!p.strip&&!p.bullpup&&!p.vsv&&!p.tikhar&&!p.helsing&&!p.hellbreath&&!p.flame&&p.magazineResource[0x89]!=1))return false;
        const auto* skin=*reinterpret_cast<const float* const*>(p.resource+0x50);if(!skin)return false;
        unsigned visible=0;
        for(unsigned i=0;i<bones;++i){const auto* m=palette+4+i*12;if(ManualReloadVisual::Zero(m))continue;
            if(!ManualReloadVisual::Near(m,skin+ManualReloadVisual::Global(indices,i,family)*36+12))return false;++visible;
        }
        // An empty cartridge draw has no identity-bearing matrix. Its same-frame
        // native instance must instead match the already qualified body parent.
        if(!visible){
            Frame prior;Early hand;AcquireSRWLockShared(&lock);prior=frame;hand=early;ReleaseSRWLockShared(&lock);
            if(prior.valid&&prior.owner==p.owner&&prior.frame==G->frame_no)
                return true; // BeginFrame retains each family's existing parent tolerance.
            // Lost Tunnels draws the empty Bastard tips before its body. The
            // current owned HUD/hand publication independently supplies the
            // native parent, so identity must not depend on body draw order.
            // Keep this fallback to the measured family, frame and owner.
            float world[12],tolerance[3];
            return p.strip&&hand.valid&&hand.owner==p.owner&&hand.handFrame==G->frame_no
                &&G->vrCachedViewValid&&World(p.hud,world)
                &&ManualReloadVisual::ViewParentTolerance(world,G->vrCachedView3x4,hand.inverseCorrection,hand.nativeGun,tolerance)
                &&ManualReloadVisual::RigidParentNear(hand.nativeGun,nativeParent,tolerance);
        }
        return true;
    }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
static bool BeginFrame(const Profile& p,
    Phase phase,bool busy,bool handHeld,bool detached,const float nativeParent[12],const float submittedParent[12],Frame& result){
    AcquireSRWLockShared(&lock);result=frame;ReleaseSRWLockShared(&lock);
    if(result.valid&&result.owner==p.owner&&result.frame==G->frame_no)
        return p.tikhar?ManualReloadVisual::RigidParentNear(result.nativeGun,nativeParent,result.rigidTolerance):ManualReloadVisual::Near(result.nativeGun,nativeParent);
    result=Frame{};result.owner=p.owner;result.frame=G->frame_no;result.strip=p.strip;result.bullpup=p.bullpup;result.beltBox=p.beltBox;result.vsv=p.vsv;result.tikhar=p.tikhar;result.helsing=p.helsing;result.hellbreath=p.hellbreath;result.flame=p.flame;result.extended=p.extended;result.aksu=p.aksu;
    float gunWorld[12],magWorld[12],inverse[12];
    if(!World(p.hud,gunWorld)||!World(p.magazineHud,magWorld)||!MountInverse(gunWorld,inverse))return false;
    MountMultiply(inverse,magWorld,result.gunFromMagazine);
    __try {const auto* skin=*reinterpret_cast<const float* const*>(p.resource+0x50);
        const unsigned joint=p.flame?ManualReloadFlame::Magazine:p.hellbreath?1:p.helsing?16:p.tikhar?4:p.vsv?9:p.beltBox?1:p.bullpup?11:p.strip?5:49;
        if(!skin||!MountFinite(skin+joint*36+12,12))return false;
        memcpy(result.magazineJoint,skin+joint*36+12,48);
        if(p.beltBox)memcpy(result.coverSkin,skin+2*36+12,48);
    }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
    result.jointBound=p.jointBound;
    if(p.jointBound)MountMultiply(result.magazineJoint,p.jointFromMagazine,result.gunFromMagazine);
    unsigned collisionCount=unsigned(InterlockedCompareExchange(&ManualReloadRuntime::fastVisualCount,0,0));
    // Hellbreath's follower and visibility use the preview count during
    // reload. Helsing and the flamethrower retain native gun-count geometry.
    if(p.helsing||p.flame){__try{collisionCount=*reinterpret_cast<const unsigned*>(p.owner.weapon+0x448);}__except(EXCEPTION_EXECUTE_HANDLER){return false;}}
    result.collisionReady=CollisionEnvelope(p,result.gunFromMagazine,collisionCount);
    result.helsingAmount=collisionCount;
    // A supply-count update can precede the native follower/visibility update
    // by one frame. It must still suspend physical progress, but an already
    // owned detached magazine must remain hidden during that transition.
    if(!result.collisionReady&&!(p.jointBound&&(detached||(busy&&(handHeld||phase==Phase::Empty)))))return false;
    if(!MountFinite(nativeParent,12)||!MountFinite(submittedParent,12))return false;
    memcpy(result.nativeGun,nativeParent,48);memcpy(result.submittedGun,submittedParent,48);
    if(!p.strip&&!p.bullpup&&!p.vsv&&!ManualReloadVisual::RigidJoinTolerance(gunWorld,magWorld,nativeParent,result.rigidTolerance,inverse))return false;
    MountMultiply(submittedParent,result.gunFromMagazine,result.seatedMagazine);
    if(p.tikhar){
        ManualReloadHandling::Handling state;AcquireSRWLockShared(&lock);state=handling;ReleaseSRWLockShared(&lock);
        __try {const auto* skin=*reinterpret_cast<const float* const*>(p.resource+0x50);float inverseRoot[12],hinge[12],moved[12];
            const auto* root=skin?skin+12:nullptr;if(!root||!MountInverse(root,inverseRoot))return false;
            result.coverMove=state.CoverAngle()>.000001f;result.latchMove=state.LatchAngle()>.000001f;
            if(result.coverMove){ManualReloadTikhar::Hinge(false,state.CoverAngle(),hinge);MountMultiply(root,hinge,moved);MountMultiply(moved,inverseRoot,result.coverDelta);
                // While open, the articulated channel owns the seat. The
                // detachable tube's native pose may change independently.
                float articulated[12];MountMultiply(result.coverDelta,skin+27*36+12,articulated);MountMultiply(submittedParent,articulated,result.seatedMagazine);}
            if(result.latchMove){ManualReloadTikhar::Hinge(true,state.LatchAngle(),hinge);MountMultiply(root,hinge,moved);MountMultiply(moved,inverseRoot,result.latchDelta);}
        }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
    }
    memcpy(result.targetMagazine,result.seatedMagazine,48);
    result.modify=detached||(busy&&phase!=Phase::NeedsCycle)||(p.tikhar&&(result.coverMove||result.latchMove));result.hide=detached||phase==Phase::Empty;
    Early e;ManualReloadHandling::Handling handler;
    AcquireSRWLockShared(&lock);e=early;handler=handling;ReleaseSRWLockShared(&lock);
    if(e.valid&&e.owner==p.owner&&e.handFrame==G->frame_no){
        // Reuse the native magazine as a placement preview while the reload
        // settings page owns input. No second draw, mesh, inventory item or
        // renderer is created; normal gun presentation returns on page exit.
        if(!p.helsing&&!p.hellbreath&&!p.flame&&!busy&&VRMenu::IsOpen()&&VRMenu::CurrentTab()==5&&e.supplyValid){
            MountMultiply(e.inverseCorrection,e.supplyEye,result.targetMagazine);result.hide=false;result.modify=true;
        }
        // Fresh supply has its own cached rigid draw. Keep the native gun
        // magazine hidden while empty instead of moving that draw to the pouch.
        if(handler.Identity()==p.owner&&e.handled.valid&&e.handled.magazineOverride){
            MountMultiply(e.inverseCorrection,e.handled.magazine,result.targetMagazine);result.hide=false;result.modify=true;
        }
    }
    const auto handMode=handler.State();
    if(handler.Identity()==p.owner&&(handMode==ManualReloadHandling::Mode::Bolt
        ||handMode==ManualReloadHandling::Mode::BoltReturn)){
        bool boltReady=handMode==ManualReloadHandling::Mode::BoltReturn;
        if(boltReady)result.boltDistance=handler.ReturningBoltDistance(GetTickCount64());
        else if(e.valid&&e.owner==p.owner&&e.handled.valid){
            float visible[12];
            PhysicalThrowables::HandFrame hand;
            const unsigned age=G->frame_no-e.handFrame;
            if(!age&&GetPhysicalThrowableHand(false,&hand)&&hand.frame==G->frame_no&&hand.referenceValid){
                float reference[12];MountMultiply(hand.submittedFromModel,hand.modelFromReference,reference);
                MountMultiply(G->vrViewCorrection3x4,reference,visible);boltReady=true;
            }else if(age==1){
                // The VSV receiver can draw before the left hand. Its last
                // completed contact is in the same eye chart as this evaluation.
                AcquireSRWLockShared(&lock);
                boltReady=handlingSampleOwner==p.owner&&handlingFrame==e.handFrame&&handlingSample.valid;
                if(boltReady)memcpy(visible,handlingSample.visibleReference,48);
                ReleaseSRWLockShared(&lock);
            }
            if(boltReady){
                const float scale=ManualReloadHandling::Scale(e.receiverEye);
                if(scale<=.001f||!std::isfinite(scale))return false;
                float error=0;
                if(p.strip){const auto* axis=ManualReloadBolt::PullAxis(true);
                    for(unsigned r=0;r<3;++r){float direction=0;for(unsigned c=0;c<3;++c)direction+=e.receiverEye[r*4+c]*axis[c];
                        error-=(visible[r*4+3]-e.handled.targetReference[r*4+3])*direction/(scale*scale);}
                }else for(unsigned r=0;r<3;++r)error+=(visible[r*4+3]-e.handled.targetReference[r*4+3])*e.receiverEye[r*4+2]/(scale*scale);
                result.boltDistance=ManualReloadGuide::Clamp(e.handled.boltDistance-error,0,ManualReloadGuide::Travel(p.strip,p.vsv));
            }
        }
        if(boltReady){
            __try {const auto* skin=*reinterpret_cast<const float* const*>(p.resource+0x50);float inverseRoot[12],moved[12];
                const auto* axis=ManualReloadBolt::PullAxis(p.strip);
                const float slide[12]={1,0,0,axis[0]*result.boltDistance,0,1,0,axis[1]*result.boltDistance,0,0,1,axis[2]*result.boltDistance};
                const auto* root=skin?skin+(p.strip?37:0)*36+12:nullptr;
                if(root&&MountInverse(root,inverseRoot)){
                    MountMultiply(root,slide,moved);MountMultiply(moved,inverseRoot,result.boltDelta);result.boltMove=std::abs(result.boltDistance)>.000001f;
                    if(result.boltMove)result.modify=true;
                }
            }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
        }
    }
    if(busy&&handHeld){
        bool held=false;float attachment[12]={};
        if(handler.Identity()==p.owner&&handler.HasMagazine()){
            memcpy(attachment,handler.Attachment(),48);held=true;
        }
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
    if(p.beltBox){
        __try {const auto* skin=*reinterpret_cast<const float* const*>(p.resource+0x50);float inverseRoot[12],hinge[12],moved[12];
            const auto* root=skin?skin+18*36+12:nullptr;
            if(root&&MountInverse(root,inverseRoot)){
                result.coverMove=handler.CoverAngle()>.000001f;result.latchMove=handler.LatchAngle()>.000001f;
                if(result.coverMove){
                    ManualReloadAbzats::Hinge(false,handler.CoverAngle(),hinge);MountMultiply(root,hinge,moved);MountMultiply(moved,inverseRoot,result.coverDelta);
                    float relative[12],inverseCover[12],combined[12];ManualReloadAbzats::KnobRelative(handler.CoverAngle(),handler.CoverOpeningWeight(),relative);
                    if(!MountInverse(result.coverSkin,inverseCover))return false;MountMultiply(result.coverDelta,result.coverSkin,combined);MountMultiply(combined,relative,moved);MountMultiply(moved,inverseCover,result.knobDelta);
                }
                if(result.latchMove){ManualReloadAbzats::Hinge(true,handler.LatchAngle(),hinge);MountMultiply(root,hinge,moved);MountMultiply(moved,inverseRoot,result.latchDelta);}
                if(result.coverMove||result.latchMove)result.modify=true;
            }
        }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
    }
    result.valid=true;NoteLate(result);PublishHandlingSample(result);return true;
}
}

static bool HeldReloadWorldPose(const ManualReloadHandling::Handling& held,
    PhysicalThrowables::HandFrame& hand,float reference[12],float magazine[12]){
    using namespace NativeVisualReplay;
    if(!GetPhysicalThrowableHand(false,&hand)||G->frame_no-hand.frame>1||!hand.referenceValid)return false;
    MountMultiply(hand.worldFromModel,hand.modelFromReference,reference);
    MountMultiply(reference,held.Attachment(),magazine);
    return MountFinite(magazine,12);
}

static bool RefreshManualReloadHeldSample(){
    using namespace ManualReloadRenderRuntime;
    ManualReloadHandling::Handling held;ManualReloadHandling::Sample next;
    AcquireSRWLockShared(&lock);held=handling;next=handlingSample;ReleaseSRWLockShared(&lock);
    if(!held.HasMagazine()||!G->vrCachedViewValid)return false;
    next.helsing=held.IsHelsing();next.hellbreath=held.IsHellbreath();next.flame=held.IsFlame();next.extended=held.IsExtended();next.helsingAmount=held.Carried().amount;
    PhysicalThrowables::HandFrame hand;
    // Use the completed hand's own world chart. Input can precede this frame's
    // hand draw; mixing its prior eye matrix with a new camera would move it.
    float reference[12];if(!HeldReloadWorldPose(held,hand,reference,next.worldMagazine))return false;
    MountMultiply(G->vrCachedView3x4,reference,next.visibleReference);memcpy(next.rawReference,next.visibleReference,48);
    MountMultiply(G->vrCachedView3x4,next.worldMagazine,next.magazine);
    if(hand.frame==G->frame_no)ManualReloadDropsRuntime::SampleMotion(hand,held.Identity(),held.Attachment(),next);
    next.valid=MountFinite(next.worldMagazine,12)&&MountFinite(next.visibleReference,12);
    AcquireSRWLockExclusive(&lock);
    if(handling.Identity()==held.Identity()&&handling.HasMagazine())handlingSample=next;
    ReleaseSRWLockExclusive(&lock);return next.valid;
}
bool GetHeldReloadPose(const float worldToSubmitted[12],float out[12]){
    if(GetLooseHeldPose(worldToSubmitted,out))return true;
    using namespace ManualReloadRenderRuntime;
    if(!worldToSubmitted||!out||!VRMenu::ManualReloadActive()||!IsGameplayModeActive()||IsNativeMainMenuCached()||!G->vrCachedViewValid)return false;
    ManualReloadHandling::Handling held;
    AcquireSRWLockShared(&lock);held=handling;ReleaseSRWLockShared(&lock);
    if(held.State()!=ManualReloadHandling::Mode::Carry)return false;
    // A reflection can render the carried item with another camera. Use that
    // pass's submitted transform without publishing its view into reload input.
    float world[12],reference[12];PhysicalThrowables::HandFrame hand;
    if(held.HandHeld()&&!HeldReloadWorldPose(held,hand,reference,world))return false;
    MountMultiply(worldToSubmitted,held.HandHeld()?world:held.ReleaseWorld(),out);return MountFinite(out,12);
}
bool GetReloadHoldingCurls(float out[5]){
    if(!out||!VRMenu::ManualReloadActive()||!IsGameplayModeActive()
        ||IsNativeMainMenuCached()||ScriptedHandPerformanceActive()||VRMenu::GetSettings().gamepadMode)return false;
    if(ManualReloadLooseRuntime::HoldingCurls(out))return true;
    AcquireSRWLockShared(&ManualReloadRenderRuntime::lock);
    const bool held=ManualReloadRenderRuntime::handling.HasMagazine();
    const bool lever=ManualReloadRenderRuntime::handling.IsBeltBox()
        &&ManualReloadRenderRuntime::handling.State()==ManualReloadHandling::Mode::Latch;
    const bool flame=ManualReloadRenderRuntime::handling.IsFlame(),hellbreath=ManualReloadRenderRuntime::handling.IsHellbreath(),strip=ManualReloadRenderRuntime::handling.IsStrip(),bullpup=ManualReloadRenderRuntime::handling.IsBullpup(),beltBox=ManualReloadRenderRuntime::handling.IsBeltBox(),vsv=ManualReloadRenderRuntime::handling.IsVSV(),tikhar=ManualReloadRenderRuntime::handling.IsTikhar(),helsing=ManualReloadRenderRuntime::handling.IsHelsing();
    ReleaseSRWLockShared(&ManualReloadRenderRuntime::lock);
    if(lever)std::memcpy(out,ManualReloadAbzats::LeverCurls(),5*sizeof(float));
    else if(held)ManualReloadGrip::Curls(out,strip,bullpup,beltBox,vsv,tikhar,helsing,hellbreath,flame);
    return held||lever;
}

void NoteManualReloadGunAffine(const float firstEyeAffine[12]){
    ManualReloadLooseRuntime::NoteAffine(firstEyeAffine);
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
void NoteManualReloadHand(const float eyeFromHand[12],bool opening){
    ManualReloadLooseRuntime::NoteHand(eyeFromHand,LeftEquipmentGrip(opening));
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
            const unsigned joint=p.flame?ManualReloadFlame::Magazine:p.hellbreath?1:p.helsing?16:p.tikhar?4:p.vsv?9:p.beltBox?1:p.bullpup?11:p.strip?5:49;
            if(!skin||!MountFinite(skin+joint*36+12,12))return;
            MountMultiply(skin+joint*36+12,p.jointFromMagazine,relative);
            MountMultiply(current.nativeGun,relative,nativeMag);
        }__except(EXCEPTION_EXECUTE_HANDLER){return;}
    }
    MountMultiply(current.affine,nativeMag,current.portEye);
    if(p.tikhar){ManualReloadHandling::Handling state;AcquireSRWLockShared(&lock);state=handling;ReleaseSRWLockShared(&lock);
        __try {const auto* skin=*reinterpret_cast<const float* const*>(p.resource+0x50);float inverseRoot[12],hinge[12],moved[12],delta[12],articulated[12];
            if(state.CoverAngle()>0&&skin&&MountInverse(skin+12,inverseRoot)&&ManualReloadTikhar::Hinge(false,state.CoverAngle(),hinge)){
                MountMultiply(skin+12,hinge,moved);MountMultiply(moved,inverseRoot,delta);float model[12];MountMultiply(delta,skin+27*36+12,model);
                MountMultiply(current.nativeGun,model,articulated);MountMultiply(current.affine,articulated,current.portEye);}
        }__except(EXCEPTION_EXECUTE_HANDLER){return;}}

    if(!MountFinite(current.portEye,12)||!MountFinite(current.nativeGun,12))return;
    memcpy(current.usedAffine,current.affine,48);memcpy(current.rawHandEye,eyeFromHand,48);
    memcpy(current.inverseCorrection,inverse,48);
    current.supplyValid=ManualReloadShoulder::UseWaistPouch&&Supply(current.portEye,current.supplyEye,
        current.pouch,p.strip,p.bullpup,p.beltBox,p.vsv,p.tikhar,p.helsing,p.hellbreath,p.flame,p.extended);
    current.boltValid=false;
    __try {const auto* skin=*reinterpret_cast<const float* const*>(p.resource+0x50);float root[12],bolt[12];
        if(skin&&(p.tikhar||p.helsing||p.hellbreath||p.flame)){MountMultiply(current.nativeGun,skin+(p.flame?29:0)*36+12,root);MountMultiply(current.affine,root,current.receiverEye);}
        else if(skin&&p.beltBox){MountMultiply(current.nativeGun,skin+18*36+12,root);MountMultiply(current.affine,root,current.receiverEye);}
        else if(skin&&!p.bullpup){MountMultiply(current.nativeGun,skin+(p.strip?37:0)*36+12,root);MountMultiply(current.affine,root,current.receiverEye);
            MountMultiply(current.nativeGun,skin+(p.vsv?39:p.strip?41:51)*36+12,bolt);MountMultiply(current.affine,bolt,root);MountMultiply(root,ManualReloadBolt::HandleDatum(p.strip,p.vsv,p.aksu),current.boltEye);
            current.boltValid=MountFinite(current.receiverEye,12)&&MountFinite(current.boltEye,12);}
    }__except(EXCEPTION_EXECUTE_HANDLER){current.boltValid=false;}
    current.handled={};
    current.handFrame=G->frame_no;current.lateFrame=~0u;current.valid=true;
    AcquireSRWLockExclusive(&lock);early=current;ReleaseSRWLockExclusive(&lock);
}

void FinalizeManualReloadHandSample(){
    using namespace ManualReloadRenderRuntime;
    if(!VRMenu::ManualReloadActive())return;
    Frame current;bool needed=false;
    AcquireSRWLockShared(&lock);
    current=frame;needed=handlingFrame!=G->frame_no||!handlingSample.valid;
    ReleaseSRWLockShared(&lock);
    if(needed&&current.valid&&current.frame==G->frame_no
        &&ManualReloadRuntime::FastOwner(reinterpret_cast<void*>(current.owner.weapon))){
        NoteLate(current);PublishHandlingSample(current);
    }
}
static bool ReadFlamePumpBinding(const BYTE* weapon,float root[12],float nativeParent[12],const float* palette,unsigned indices,unsigned count,float* tolerance){
    using namespace ManualReloadRenderRuntime;Profile p;Early e;AcquireSRWLockShared(&lock);p=profile;e=early;ReleaseSRWLockShared(&lock);
    if(!p.valid||!p.flame||p.owner.weapon!=reinterpret_cast<std::uintptr_t>(weapon)||e.owner!=p.owner||!e.valid
        ||G->frame_no-e.handFrame>1||!VRMenu::ManualReloadActive()||!ManualReloadRuntime::FastOwner(const_cast<BYTE*>(weapon)))return false;
    __try{if(p.resource[0x89]!=37||*reinterpret_cast<const BYTE* const*>(p.hud+0x110)!=weapon+8)return false;
        const auto* skin=*reinterpret_cast<const float* const*>(p.resource+0x50);if(!skin||!MountFinite(skin+29*36+12,12))return false;
        if(palette){const unsigned bones=indices==40740?9u:indices==2472?25u:0u;static const unsigned body[]={25,26,27,28,29,30,31,32,35};
            if(!bones||count<4+bones*12)return false;for(unsigned i=0;i<bones;++i)
                if(!ManualReloadVisual::Near(palette+4+i*12,skin+(indices==40740?body[i]:i)*36+12))return false;}
        memcpy(root,skin+29*36+12,48);memcpy(nativeParent,e.nativeGun,48);
        if(tolerance){
            float world[12];
            if(!G->vrCachedViewValid||!World(p.hud,world)
                ||!ManualReloadVisual::ViewParentTolerance(world,G->vrCachedView3x4,e.inverseCorrection,nativeParent,tolerance))return false;
        }
        return MountFinite(nativeParent,12);
    }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
static bool ReadHellbreathChargeBinding(const BYTE* weapon,float root[12],float nativeParent[12],const float* palette,unsigned indices,unsigned count,float* tolerance){
    using namespace ManualReloadRenderRuntime;Profile p;Early e;AcquireSRWLockShared(&lock);p=profile;e=early;ReleaseSRWLockShared(&lock);
    if(!p.valid||!p.hellbreath||p.owner.weapon!=reinterpret_cast<std::uintptr_t>(weapon)||e.owner!=p.owner||!e.valid
        ||G->frame_no-e.handFrame>1||!VRMenu::ManualReloadActive()||!ManualReloadRuntime::FastOwner(const_cast<BYTE*>(weapon)))return false;
    __try{if(p.resource[0x89]!=32||*reinterpret_cast<const BYTE* const*>(p.hud+0x110)!=weapon+8)return false;
        const auto* skin=*reinterpret_cast<const float* const*>(p.resource+0x50);if(!skin||!MountFinite(skin+12,12))return false;
        if(palette){const unsigned bones=indices==15222?6u:indices==4647?19u:0u;
            if(!bones||count<4+bones*12)return false;for(unsigned i=0;i<bones;++i)
                if(!ManualReloadVisual::Near(palette+4+i*12,skin+HellbreathCharge::Skeleton(indices,i)*36+12))return false;
        }
        memcpy(root,skin+12,48);memcpy(nativeParent,e.nativeGun,48);
        if(tolerance){float world[12];if(!World(p.hud,world)||!ManualReloadVisual::RigidJoinTolerance(world,world,nativeParent,tolerance))return false;}
        return MountFinite(nativeParent,12);
    }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
static bool MatchHellbreathChargeAttachment(const BYTE* weapon,unsigned indices,const float component[12]){
    using namespace ManualReloadRenderRuntime;
    if(!HellbreathCharge::AttachmentDraw(indices))return false;
    struct Binding {std::uint32_t config;float parent[12],tolerance[3];};
    // All rigid parts of a HUD attachment share its submitted parent. Read
    // the active weapon's attachment table once for both eyes and all draws.
    static Binding bindings[32];
    static unsigned count=0,frameNumber=~0u;
    static const BYTE* owner=nullptr;
    if(frameNumber!=G->frame_no||owner!=weapon){
        frameNumber=G->frame_no;owner=weapon;count=0;
        Profile p;Early e;
        AcquireSRWLockShared(&lock);p=profile;e=early;ReleaseSRWLockShared(&lock);
        if(!p.valid||!p.hellbreath||p.owner.weapon!=reinterpret_cast<std::uintptr_t>(weapon)||e.owner!=p.owner||!e.valid)return false;
        __try {
            const unsigned partCount=*reinterpret_cast<const WORD*>(weapon+0xb82);
            const auto* parts=*reinterpret_cast<const BYTE* const* const*>(weapon+0xb78);
            float world[12],inverse[12],nativeFromWorld[12];
            if(!parts||partCount>32||!World(p.hud,world)||!MountInverse(world,inverse))return false;
            MountMultiply(e.nativeGun,inverse,nativeFromWorld);
            for(unsigned i=0;i<partCount;++i){
                const auto* part=parts[i];
                if(!part)continue;
                const auto* config=*reinterpret_cast<const BYTE* const*>(part+0x1b8);
                const auto* hud=*reinterpret_cast<const BYTE* const*>(part+0x4f8);
                if(!config||!hud||*reinterpret_cast<const BYTE* const*>(hud+0x110)!=part+8)continue;
                const auto* ref=*reinterpret_cast<const BYTE* const*>(hud+8);
                const auto* model=ref?*reinterpret_cast<const BYTE* const*>(ref):nullptr;
                const auto* resource=model?*reinterpret_cast<const BYTE* const*>(model+8):nullptr;
                if(!resource||resource[0x89]!=1)continue;
                const auto* skin=*reinterpret_cast<const float* const*>(resource+0x50);
                float partWorld[12];
                if(!skin||!MountFinite(skin+12,12)||!World(hud,partWorld))continue;
                auto& binding=bindings[count];
                binding.config=*reinterpret_cast<const std::uint32_t*>(config+4);
                if(!binding.config||!ManualReloadVisual::RigidJoinTolerance(world,partWorld,e.nativeGun,binding.tolerance,inverse))continue;
                MountMultiply(nativeFromWorld,partWorld,binding.parent);
                MountMultiply(binding.parent,skin+12,binding.parent);
                ++count;
            }
        }__except(EXCEPTION_EXECUTE_HANDLER){count=0;return false;}
    }
    for(unsigned i=0;i<count;++i){
        const auto& binding=bindings[i];
        if(HellbreathCharge::AttachmentDraw(indices,binding.config)
            &&ManualReloadVisual::RigidParentNear(binding.parent,component,binding.tolerance))return true;
    }
    return false;
}
bool ConstrainManualReloadHand(float eyeFromHand[12],float eyeFromWatch[12],bool opening,bool& pumpHandleLocked){
    const float* modelFromGrip=LeftEquipmentGrip(opening);
    pumpHandleLocked=ConstrainHellbreathChargeHand(eyeFromHand,eyeFromWatch,opening)
        ||ConstrainPneumaticPumpHandleHand(eyeFromHand,eyeFromWatch,opening);
    if(pumpHandleLocked)return true;
    if(ManualReloadLooseRuntime::Constrain(eyeFromHand,eyeFromWatch,modelFromGrip))return true;
    using namespace ManualReloadRenderRuntime;
    Early current;ManualReloadHandling::Handling handler;
    AcquireSRWLockShared(&lock);current=early;handler=handling;ReleaseSRWLockShared(&lock);
    if(VRMenu::ManualReloadActive()&&current.valid&&current.handFrame==G->frame_no
        &&handler.Identity()==current.owner&&handler.State()!=ManualReloadHandling::Mode::None){
        float reference[12];MountMultiply(eyeFromHand,modelFromGrip,reference);
        auto handled=handler.Evaluate(reference,current.portEye,current.supplyEye,G->vrCachedView3x4,current.boltEye,current.receiverEye,GetTickCount64());
        AcquireSRWLockExclusive(&lock);if(early.owner==current.owner&&early.handFrame==G->frame_no)early.handled=handled;ReleaseSRWLockExclusive(&lock);
        if(handled.valid&&handled.hand){
            float inverseGrip[12],inverseHand[12],desired[12],delta[12],watch[12];
            if(!MountInverse(modelFromGrip,inverseGrip)||!MountInverse(eyeFromHand,inverseHand))return false;
            MountMultiply(handled.reference,inverseGrip,desired);MountMultiply(desired,inverseHand,delta);MountMultiply(delta,eyeFromWatch,watch);
            memcpy(eyeFromHand,desired,48);memcpy(eyeFromWatch,watch,48);return true;
        }return false;
    }
    (void)eyeFromHand;(void)eyeFromWatch;return false;
}

bool GetManualReloadGunCollision(const void* hud,const void** excludedAttachment,std::uint32_t excludedBones[4]){
    if(ManualReloadLooseRuntime::GunCollision(hud,excludedAttachment,excludedBones))return true;
    using namespace ManualReloadRenderRuntime;
    if(!excludedAttachment||!excludedBones||!VRMenu::ManualReloadActive()
        ||!InterlockedCompareExchange(&ManualReloadRuntime::fastDetached,0,0))return false;
    Profile p;AcquireSRWLockShared(&lock);p=profile;ReleaseSRWLockShared(&lock);
    if(!p.valid||p.flame||!p.collisionValid||p.hud!=hud||!ManualReloadRuntime::FastOwner(reinterpret_cast<void*>(p.owner.weapon)))return false;
    *excludedAttachment=(p.strip||p.bullpup||p.vsv||p.tikhar||p.helsing||p.hellbreath)?nullptr:p.magazineHud;excludedBones[0]=p.hellbreath?0xffff0006u:p.helsing?0x0001ff00u:p.tikhar?0x07fff030u:p.vsv?0x7ffffa00u:p.beltBox?0x0003f7e0u:p.bullpup?0xffffc8c0u:p.strip?0xffffffe0u:0xfffffffcu;excludedBones[1]=p.hellbreath?0u:p.helsing?0u:p.tikhar?0u:p.vsv?1u:p.beltBox?0u:p.bullpup?0x003fffffu:p.strip?0x0000000fu:0x0003ffffu;excludedBones[2]=excludedBones[3]=0;return true;
}
bool GetManualReloadHandCollision(float attachment[12],float bounds[12],std::uintptr_t* identity){
    if(ManualReloadLooseRuntime::HandCollision(attachment,bounds,identity))return true;
    using namespace ManualReloadRenderRuntime;
    if(!attachment||!bounds||!identity||!VRMenu::ManualReloadActive()
        ||!InterlockedCompareExchange(&ManualReloadRuntime::fastDetached,0,0))return false;
    Profile p;bool held=false;float grab[12]={};unsigned amount=0;
    AcquireSRWLockShared(&lock);p=profile;
    held=handling.Identity()==p.owner&&handling.HasMagazine();if(held){memcpy(grab,handling.Attachment(),48);amount=handling.Carried().amount;}
    ReleaseSRWLockShared(&lock);
    if(!held||!p.valid||!p.collisionValid||(!p.helsing&&!p.hellbreath&&!p.flame&&p.collisionCount!=unsigned(InterlockedCompareExchange(&ManualReloadRuntime::fastVisualCount,0,0)))
        ||!ManualReloadRuntime::FastOwner(reinterpret_cast<void*>(p.owner.weapon)))return false;
    memcpy(attachment,grab,48);memcpy(bounds,p.helsing?ManualReloadHelsing::CountBounds(amount):p.collisionBounds,48);
    *identity=p.identity^p.owner.weapon^(std::uintptr_t((p.helsing?amount:p.collisionCount)+1)*1099511628211ull);return true;
}

bool PrepareManualReloadPalette(const ManualReloadVisual::PackedWeaponDraw& range,unsigned eye,unsigned long long vertexShader,unsigned long long pixelShader,
    float* palette,unsigned count,const float nativeParent[12],const float submittedParent[12],bool* militaryCartridges){
    const unsigned indices=range.indexCount;
    if(ManualReloadLoose::Bones(indices))return ManualReloadLoose::Part(indices,vertexShader,pixelShader)
        &&ManualReloadLooseRuntime::Palette(range,eye,palette,count,nativeParent,submittedParent);
    using namespace ManualReloadRenderRuntime;
    // Qualify against the actual owned profile below. A second hard-coded
    // family list here rejected VSV/Tikhar before reaching that exact check.
    if(!VRMenu::ManualReloadActive()||eye>1)return false;
    ManualReloadRuntime::NativeState native;Phase phase;bool busy=false,handHeld=false,detached=false,valid=false;
    unsigned visibleAmmoType=0;bool showRounds=false;
    AcquireSRWLockShared(&ManualReloadRuntime::lock);
    native=ManualReloadRuntime::shared.native;valid=ManualReloadRuntime::shared.nativeValid;
    phase=ManualReloadRuntime::shared.session.State();busy=ManualReloadRuntime::shared.session.Busy();
    handHeld=ManualReloadRuntime::shared.session.HandHeld();
    detached=ManualReloadRuntime::MagazineDetachedLocked(native);
    visibleAmmoType=native.ammo.type;
    showRounds=native.ammo.magazine!=0;
    const auto& session=ManualReloadRuntime::shared.session;
    if(session.Identity()==native.owner&&session.SeatedRounds(visibleAmmoType))showRounds=true;
    ReleaseSRWLockShared(&ManualReloadRuntime::lock);
    if(!valid||!ManualReloadRuntime::FastOwner(reinterpret_cast<void*>(native.owner.weapon)))return false;
    const auto p=CurrentProfile(native.owner,native.hud);
    const auto family=p.flame?ManualReloadVisual::Family::Flame:p.hellbreath?ManualReloadVisual::Family::Hellbreath:p.helsing?ManualReloadVisual::Family::Helsing:p.tikhar?ManualReloadVisual::Family::Tikhar:p.vsv?ManualReloadVisual::Family::VSV:p.beltBox?ManualReloadVisual::Family::BeltBox:p.bullpup?ManualReloadVisual::Family::Bullpup:p.strip?ManualReloadVisual::Family::Bastard:p.aksu?ManualReloadVisual::Family::AKSU:ManualReloadVisual::Family::Kalash;
    if(!ManualReloadVisual::Part(indices,vertexShader,pixelShader,family))return false;
    if(!p.valid||!MatchPalette(p,indices,palette,count,nativeParent))return false;
    Frame next;if(!BeginFrame(p,phase,busy,handHeld,detached,nativeParent,submittedParent,next))return false;
    const auto slot=ReloadMagazineAppearance::Slot(indices,p.strip,p.bullpup,p.beltBox,p.vsv,p.tikhar,p.helsing,p.hellbreath,p.flame,p.aksu);
    // Once seated, the physical magazine owns its appearance while the bolt
    // and native inventory still report the outgoing ammo grade.
    if(militaryCartridges&&slot>0&&slot<3&&native.ammo.selectable
        &&visibleAmmoType==3&&showRounds&&!next.hide)
        *militaryCartridges=true;
    if(p.tikhar&&!eye){NoteLate(next);PublishHandlingSample(next);}
    if(!eye){
        float inverse[12];
        if(slot<3&&MountInverse(next.gunFromMagazine,inverse)){
            AcquireSRWLockExclusive(&lock);
            if(appearanceOwner!=p.owner||currentAppearance.extended!=p.extended||currentAppearance.asset!=reinterpret_cast<std::uintptr_t>(p.extended&&!p.aksu?p.magazineResource:p.resource)){currentAppearance={};appearanceOwner=p.owner;
                currentAppearance.lifetime=p.owner.lifetime;currentAppearance.asset=reinterpret_cast<std::uintptr_t>(p.extended&&!p.aksu?p.magazineResource:p.resource);currentAppearance.strip=p.strip;currentAppearance.bullpup=p.bullpup;currentAppearance.beltBox=p.beltBox;currentAppearance.vsv=p.vsv;currentAppearance.tikhar=p.tikhar;currentAppearance.helsing=p.helsing;currentAppearance.hellbreath=p.hellbreath;currentAppearance.flame=p.flame;currentAppearance.extended=p.extended;currentAppearance.aksu=p.aksu;}
            auto* copy=currentAppearance.palette[slot];memset(copy,0,sizeof(currentAppearance.palette[slot]));
            memcpy(copy,palette,4*sizeof(float));memcpy(currentAppearance.material[slot],nativeParent+12,4*sizeof(float));
            for(unsigned i=0;i<ManualReloadVisual::Bones(indices,family);++i){const auto global=ManualReloadVisual::Global(indices,i,family);
                const auto* m=palette+4+i*12;
                if((p.flame?ManualReloadFlame::ReplayBone(global):p.hellbreath?ManualReloadHellbreath::MagazineBone(global):p.helsing?ManualReloadHelsing::ReplayBone(global):p.tikhar?ManualReloadTikhar::MagazineBone(global):p.vsv?ManualReloadVSV::MagazineBone(global):p.beltBox?ManualReloadAbzats::MagazineBone(global):p.bullpup?ManualReloadBullpup::MagazineBone(global):p.strip?(global>=5&&global<=35):(global>=2&&global<=49))&&!ManualReloadVisual::Zero(m))MountMultiply(inverse,m,copy+4+i*12);}
            if(p.flame&&flamePose){currentAppearance.mask=1;ReloadMagazineAppearance::ApplyFresh(*flamePose,0,currentAppearance);}
            if(p.helsing)currentAppearance.helsingAmount=next.helsingAmount;
            currentAppearance.mask|=1u<<slot;appearanceFrames[slot]=G->frame_no;
            // Native unload keeps the carried count. Never overwrite a held
            // unit with the empty gun's fresh-supply preview on weapon return.
            if(!p.helsing&&!p.hellbreath&&!p.flame&&phase==Phase::Held&&handling.Identity()==p.owner&&handling.HasMagazine()){
                memcpy(heldAppearance.palette[slot],copy,sizeof(currentAppearance.palette[slot]));
                memcpy(heldAppearance.material[slot],currentAppearance.material[slot],sizeof(currentAppearance.material[slot]));}
            ReleaseSRWLockExclusive(&lock);
        }
    }
    next.paletteEyes|=1u<<eye;next.parts|=1u<<ReloadMagazineAppearance::Slot(indices,p.strip,p.bullpup,p.beltBox,p.vsv,p.tikhar,p.helsing,p.hellbreath,p.flame,p.aksu);
    AcquireSRWLockExclusive(&lock);frame=next;ReleaseSRWLockExclusive(&lock);
    // Returning false in Ready leaves the original native CB bound, byte-for-byte.
    if((p.strip||p.bullpup||p.vsv)&&next.collisionReady&&next.paletteEyes==RequiredReloadDrawRoutes()&&next.parts==7){
        AcquireSRWLockExclusive(&ManualReloadRuntime::lock);
        if(ManualReloadRuntime::shared.native.owner==next.owner){ManualReloadRuntime::shared.renderReady=true;
            ManualReloadRuntime::shared.renderOwner=next.owner;ManualReloadRuntime::shared.renderFrame=next.frame;}
        ReleaseSRWLockExclusive(&ManualReloadRuntime::lock);
    }
    if((p.hellbreath||p.flame)&&next.collisionReady&&next.paletteEyes==RequiredReloadDrawRoutes()&&next.parts==1){
        AcquireSRWLockExclusive(&ManualReloadRuntime::lock);if(ManualReloadRuntime::shared.native.owner==next.owner){ManualReloadRuntime::shared.renderReady=true;ManualReloadRuntime::shared.renderOwner=next.owner;ManualReloadRuntime::shared.renderFrame=next.frame;}ReleaseSRWLockExclusive(&ManualReloadRuntime::lock);}
    if(p.tikhar&&next.collisionReady&&next.paletteEyes==RequiredReloadDrawRoutes()&&next.rigidEyes==RequiredReloadDrawRoutes()&&next.parts==3){
        AcquireSRWLockExclusive(&ManualReloadRuntime::lock);if(ManualReloadRuntime::shared.native.owner==next.owner){ManualReloadRuntime::shared.renderReady=true;ManualReloadRuntime::shared.renderOwner=next.owner;ManualReloadRuntime::shared.renderFrame=next.frame;}ReleaseSRWLockExclusive(&ManualReloadRuntime::lock);}
    if(!p.beltBox&&!p.tikhar&&phase==Phase::NeedsCycle&&indices!=(p.vsv?13329u:p.strip?16251u:p.aksu?13494u:19221u))return false;
    if(p.tikhar&&next.modify){for(unsigned i=0;i<26;++i){const unsigned bone=ManualReloadVisual::Global(indices,i,family);auto* matrix=palette+4+i*12;
        if(ManualReloadVisual::Zero(matrix))continue;if(bone==27&&next.coverMove)MountMultiply(next.coverDelta,matrix,matrix);else if(bone==2&&next.latchMove)MountMultiply(next.latchDelta,matrix,matrix);}}
    if(p.beltBox&&next.modify){
        for(unsigned i=0;i<ManualReloadVisual::Bones(indices,family);++i){const auto bone=ManualReloadVisual::Global(indices,i,family);auto* matrix=palette+4+i*12;
            if(ManualReloadVisual::Zero(matrix))continue;
            if(next.coverMove&&ManualReloadAbzats::CoverBone(bone))MountMultiply(bone==3?next.knobDelta:next.coverDelta,matrix,matrix);
            else if(next.latchMove&&bone==20)MountMultiply(next.latchDelta,matrix,matrix);
        }
    }
    return next.modify&&ManualReloadVisual::Patch(indices,palette,count,next.delta,next.hide,next.boltMove?next.boltDelta:nullptr,family);
}
bool IsReloadFlameBodyHidden(){
    using namespace ManualReloadRenderRuntime;Frame shown;AcquireSRWLockShared(&lock);shown=frame;ReleaseSRWLockShared(&lock);
    return VRMenu::ManualReloadActive()&&shown.valid&&shown.flame&&shown.hide&&shown.frame==G->frame_no&&ManualReloadRuntime::FastOwner(reinterpret_cast<void*>(shown.owner.weapon));
}
bool IsReloadHelsingBodyHidden(){
    using namespace ManualReloadRenderRuntime;Frame shown;AcquireSRWLockShared(&lock);shown=frame;ReleaseSRWLockShared(&lock);
    return VRMenu::ManualReloadActive()&&shown.valid&&shown.helsing&&shown.hide&&shown.frame==G->frame_no&&ManualReloadRuntime::FastOwner(reinterpret_cast<void*>(shown.owner.weapon));
}
bool GetReloadContentsSnapshot(bool held,ReloadMagazineAppearance::Snapshot* out,unsigned pouchAmount){
    if(GetLooseReloadAppearance(held,out))return true;
    using namespace ManualReloadRenderRuntime;if(!out)return false;
    unsigned freshAmount=0;bool fresh=!held,military=false;ManualReload::Owner freshOwner;
    if(!held){AcquireSRWLockShared(&ManualReloadRuntime::lock);
        const auto& state=ManualReloadRuntime::shared;
        freshOwner=state.native.owner;
        military=state.pouchOwner==freshOwner&&state.pouchMilitary;
        const auto stock=ManualReloadRuntime::PouchStock(state.native.ammo,military);
        const unsigned available=ReloadPouchReserve::Available(state.native.ammo,stock,state.session,freshOwner);
        const unsigned capacity=state.native.ammo.capacity;
        freshAmount=(std::min)(available,pouchAmount ? (std::min)(pouchAmount,capacity) : capacity);
        const bool valid=state.nativeValid&&state.native.ammo.capacity==(state.native.flame?200u:state.native.hellbreath?15u:state.native.helsing?8u:state.native.tikhar?15u:state.native.vsv?20u:state.native.beltBox?20u:state.native.bullpup?40u:state.native.extended?45u:30u);
        ReleaseSRWLockShared(&ManualReloadRuntime::lock);if(!valid||!freshAmount)return false;}
    AcquireSRWLockShared(&lock);const auto& source=held?heldAppearance:currentAppearance;
    bool valid=source.mask==ReloadMagazineAppearance::RequiredMask(source)&&source.lifetime==CurrentManualReloadEngineLifetime()
        &&(held||appearanceOwner==freshOwner);
    if(held){fresh=handling.Carried().fresh;freshAmount=handling.Carried().amount;military=handling.Carried().type==3;}
    if(valid){*out=source;out->military=military;if(fresh)valid=source.extended?(extendedPoses&&ReloadMagazineAppearance::ApplyFresh(*extendedPoses,freshAmount,*out)):source.flame?(flamePose&&ReloadMagazineAppearance::ApplyFresh(*flamePose,freshAmount,*out)):source.hellbreath?(hellbreathPoses&&ReloadMagazineAppearance::ApplyFresh(*hellbreathPoses,freshAmount,*out)):source.helsing?(helsingPoses&&ReloadMagazineAppearance::ApplyFresh(*helsingPoses,freshAmount,*out)):source.tikhar?(tikharPoses&&ReloadMagazineAppearance::ApplyFresh(*tikharPoses,freshAmount,*out)):source.vsv?(vsvPoses&&ReloadMagazineAppearance::ApplyFresh(*vsvPoses,freshAmount,*out)):source.beltBox?(beltBoxPoses&&ReloadMagazineAppearance::ApplyFresh(*beltBoxPoses,freshAmount,*out)):source.bullpup?(bullpupPoses&&ReloadMagazineAppearance::ApplyFresh(*bullpupPoses,freshAmount,*out)):source.strip?(stripPoses&&ReloadMagazineAppearance::ApplyFresh(*stripPoses,freshAmount,*out))
        :(freshPoses&&ReloadMagazineAppearance::ApplyFresh(*freshPoses,freshAmount,*out));}
    ReleaseSRWLockShared(&lock);return valid;
}
void SetReloadExtendedVisualReady(bool ready){InterlockedExchange(&ManualReloadRenderRuntime::extendedShellReady,ready?1:0);}
bool SetReloadExtendedPoses(const ReloadMagazineAppearance::ExtendedPoses* poses){
    if(!poses)return false;std::unique_ptr<ReloadMagazineAppearance::ExtendedPoses> copy(new(std::nothrow) ReloadMagazineAppearance::ExtendedPoses(*poses));
    if(!copy)return false;AcquireSRWLockExclusive(&ManualReloadRenderRuntime::lock);ManualReloadRenderRuntime::extendedPoses=std::move(copy);ReleaseSRWLockExclusive(&ManualReloadRenderRuntime::lock);return true;
}
bool SetReloadFreshPoses(const ReloadMagazineAppearance::FreshPoses* poses){
    if(!poses)return false;
    std::unique_ptr<ReloadMagazineAppearance::FreshPoses> copy(new(std::nothrow) ReloadMagazineAppearance::FreshPoses(*poses));
    if(!copy)return false;
    AcquireSRWLockExclusive(&ManualReloadRenderRuntime::lock);
    ManualReloadRenderRuntime::freshPoses=std::move(copy);
    ReleaseSRWLockExclusive(&ManualReloadRenderRuntime::lock);return true;
}
bool SetReloadStripPoses(const ReloadMagazineAppearance::StripPoses* poses){
    if(!poses)return false;
    std::unique_ptr<ReloadMagazineAppearance::StripPoses> copy(new(std::nothrow) ReloadMagazineAppearance::StripPoses(*poses));
    if(!copy)return false;
    AcquireSRWLockExclusive(&ManualReloadRenderRuntime::lock);ManualReloadRenderRuntime::stripPoses=std::move(copy);
    ReleaseSRWLockExclusive(&ManualReloadRenderRuntime::lock);return true;
}
bool SetReloadBullpupPoses(const ReloadMagazineAppearance::BullpupPoses* poses){
    if(!poses)return false;std::unique_ptr<ReloadMagazineAppearance::BullpupPoses> copy(new(std::nothrow) ReloadMagazineAppearance::BullpupPoses(*poses));
    if(!copy)return false;AcquireSRWLockExclusive(&ManualReloadRenderRuntime::lock);ManualReloadRenderRuntime::bullpupPoses=std::move(copy);
    ReleaseSRWLockExclusive(&ManualReloadRenderRuntime::lock);return true;
}
bool SetReloadFlamePose(const ReloadMagazineAppearance::FlamePose* poses){
    if(!poses)return false;std::unique_ptr<ReloadMagazineAppearance::FlamePose> copy(new(std::nothrow) ReloadMagazineAppearance::FlamePose(*poses));if(!copy)return false;
    AcquireSRWLockExclusive(&ManualReloadRenderRuntime::lock);ManualReloadRenderRuntime::flamePose=std::move(copy);ReleaseSRWLockExclusive(&ManualReloadRenderRuntime::lock);return true;
}
bool SetReloadHellbreathPoses(const ReloadMagazineAppearance::HellbreathPoses* poses){
    if(!poses)return false;std::unique_ptr<ReloadMagazineAppearance::HellbreathPoses> copy(new(std::nothrow) ReloadMagazineAppearance::HellbreathPoses(*poses));if(!copy)return false;
    AcquireSRWLockExclusive(&ManualReloadRenderRuntime::lock);ManualReloadRenderRuntime::hellbreathPoses=std::move(copy);ReleaseSRWLockExclusive(&ManualReloadRenderRuntime::lock);return true;
}
bool SetReloadHelsingPoses(const ReloadMagazineAppearance::HelsingPoses* poses){
    if(!poses)return false;std::unique_ptr<ReloadMagazineAppearance::HelsingPoses> copy(new(std::nothrow) ReloadMagazineAppearance::HelsingPoses(*poses));if(!copy)return false;
    AcquireSRWLockExclusive(&ManualReloadRenderRuntime::lock);ManualReloadRenderRuntime::helsingPoses=std::move(copy);ReleaseSRWLockExclusive(&ManualReloadRenderRuntime::lock);return true;
}
bool SetReloadTikharPoses(const ReloadMagazineAppearance::TikharPoses* poses){
    if(!poses)return false;std::unique_ptr<ReloadMagazineAppearance::TikharPoses> copy(new(std::nothrow) ReloadMagazineAppearance::TikharPoses(*poses));if(!copy)return false;
    AcquireSRWLockExclusive(&ManualReloadRenderRuntime::lock);ManualReloadRenderRuntime::tikharPoses=std::move(copy);ReleaseSRWLockExclusive(&ManualReloadRenderRuntime::lock);return true;
}
bool SetReloadVSVPoses(const ReloadMagazineAppearance::VSVPoses* poses){
    if(!poses)return false;std::unique_ptr<ReloadMagazineAppearance::VSVPoses> copy(new(std::nothrow) ReloadMagazineAppearance::VSVPoses(*poses));
    if(!copy)return false;AcquireSRWLockExclusive(&ManualReloadRenderRuntime::lock);ManualReloadRenderRuntime::vsvPoses=std::move(copy);
    ReleaseSRWLockExclusive(&ManualReloadRenderRuntime::lock);return true;
}
bool SetReloadBeltBoxPoses(const ReloadMagazineAppearance::BeltBoxPoses* poses){
    if(!poses)return false;std::unique_ptr<ReloadMagazineAppearance::BeltBoxPoses> copy(new(std::nothrow) ReloadMagazineAppearance::BeltBoxPoses(*poses));
    if(!copy)return false;AcquireSRWLockExclusive(&ManualReloadRenderRuntime::lock);ManualReloadRenderRuntime::beltBoxPoses=std::move(copy);
    ReleaseSRWLockExclusive(&ManualReloadRenderRuntime::lock);return true;
}
bool GetReloadContentsIdentity(unsigned slot,std::uint64_t* lifetime,std::uintptr_t* asset,bool* strip,bool* bullpup,bool* beltBox,bool* vsv,bool* tikhar,bool* helsing,bool* hellbreath,bool* flame){
    using namespace ManualReloadRenderRuntime;if(slot>=3||!lifetime||!asset)return false;
    AcquireSRWLockShared(&lock);const bool valid=appearanceFrames[slot]==G->frame_no&&(currentAppearance.mask&(1u<<slot));
    if(valid){*lifetime=currentAppearance.lifetime;*asset=currentAppearance.asset;if(strip)*strip=currentAppearance.strip;if(bullpup)*bullpup=currentAppearance.bullpup;if(beltBox)*beltBox=currentAppearance.beltBox;if(vsv)*vsv=currentAppearance.vsv;if(tikhar)*tikhar=currentAppearance.tikhar;if(helsing)*helsing=currentAppearance.helsing;if(hellbreath)*hellbreath=currentAppearance.hellbreath;if(flame)*flame=currentAppearance.flame;}
    ReleaseSRWLockShared(&lock);return valid;
}
bool GetReloadContentsDrawIdentity(unsigned indices,unsigned* slot,std::uint64_t* lifetime,std::uintptr_t* asset,bool* strip,bool* bullpup,bool* beltBox,bool* vsv,bool* tikhar,bool* helsing,bool* hellbreath,bool* flame,bool* aksu){
    using namespace ManualReloadRenderRuntime;if(!slot||!lifetime||!asset||!strip||!bullpup||!beltBox||!vsv)return false;
    AcquireSRWLockShared(&lock);const auto& a=currentAppearance;
    const unsigned selected=ReloadMagazineAppearance::Slot(indices,a.strip,a.bullpup,a.beltBox,a.vsv,a.tikhar,a.helsing,a.hellbreath,a.flame,a.aksu);
    const bool valid=selected<3&&appearanceFrames[selected]==G->frame_no&&(a.mask&(1u<<selected));
    if(valid){*slot=selected;*lifetime=a.lifetime;*asset=a.asset;*strip=a.strip;*bullpup=a.bullpup;*beltBox=a.beltBox;*vsv=a.vsv;if(tikhar)*tikhar=a.tikhar;if(helsing)*helsing=a.helsing;if(hellbreath)*hellbreath=a.hellbreath;if(flame)*flame=a.flame;if(aksu)*aksu=a.aksu;}
    ReleaseSRWLockShared(&lock);return valid;
}
void SetReloadContentsVisualReady(std::uint64_t lifetime,std::uintptr_t asset,unsigned mask){
    using namespace ManualReloadRenderRuntime;AcquireSRWLockExclusive(&lock);
    contentsReadyLifetime=lifetime;contentsReadyAsset=asset;contentsReadyMask=mask;ReleaseSRWLockExclusive(&lock);
}
bool GetReloadPouchPose(float mount[12],bool* fresh,float* magazineScale,unsigned& reserve,unsigned& capacity,
    bool* strip,bool* bullpup,bool* beltBox,bool* vsv,bool* tikhar,bool* helsing,bool* hellbreath,bool* flame,bool* extended){
    bool carrierCalibration=false;
    if(VRMenu::IsOpen()&&VRMenu::CurrentTab()==5){AcquireSRWLockShared(&ManualReloadRuntime::lock);carrierCalibration=ManualReloadRuntime::shared.nativeValid&&(ManualReloadRuntime::shared.native.helsing||ManualReloadRuntime::shared.native.hellbreath||ManualReloadRuntime::shared.native.flame);ReleaseSRWLockShared(&ManualReloadRuntime::lock);}
    if(!mount||!fresh||!magazineScale||!VRMenu::ManualReloadActive()||!IsGameplayModeActive()
        ||IsNativeMainMenuCached()||IsPauseMenuExpected()||IsInventoryMenuHeld()||IsJournalPresented()
        ||(!carrierCalibration&&VRMenu::IsOpen())||VRMenu::GetSettings().gamepadMode)return false;
    EquipmentSnapshot snapshot;float tracking[12];
    if(!GetEquipmentSnapshot(snapshot)
        ||!EquipmentMount(EquipmentLayout::AmmoPouch,snapshot.body,EquipmentLayout::Anchor(EquipmentLayout::AmmoPouch),tracking)
        ||!NativeVisualReplay::TrackingItemToHead(snapshot.head,tracking,GetTrackingWorldScale(),mount))return false;
    AcquireSRWLockShared(&ManualReloadRuntime::lock);
    const auto& shared=ManualReloadRuntime::shared;
    const auto supply=ManualReloadRuntime::PouchStock(shared.native.ammo,shared.pouchOwner==shared.native.owner&&shared.pouchMilitary);
    reserve=ReloadPouchReserve::Available(shared.native.ammo,supply,shared.session,shared.native.owner);
    capacity=shared.native.ammo.fuel ? reserve : shared.native.ammo.capacity;
    *fresh=shared.nativeValid&&shared.native.owner.epoch==snapshot.body.epoch&&reserve!=0;
    const auto owner=shared.native.owner;
    const bool feedStrip=shared.native.bastard,bullpupMagazine=shared.native.bullpup;if(strip)*strip=feedStrip;if(bullpup)*bullpup=bullpupMagazine;const bool helsingMagazine=shared.native.helsing;if(helsing)*helsing=helsingMagazine;const bool hellbreathMagazine=shared.native.hellbreath;if(hellbreath)*hellbreath=hellbreathMagazine;const bool extendedMagazine=shared.native.extended;if(extended)*extended=extendedMagazine;const bool flameHose=shared.native.flame;if(flame)*flame=flameHose;const bool tikharMagazine=shared.native.tikhar;if(tikhar)*tikhar=tikharMagazine;const bool vsvMagazine=shared.native.vsv;if(vsv)*vsv=vsvMagazine;const bool beltBoxMagazine=shared.native.beltBox;if(beltBox)*beltBox=beltBoxMagazine;
    ReleaseSRWLockShared(&ManualReloadRuntime::lock);
    *magazineScale=1;
    if(*fresh&&(feedStrip||bullpupMagazine||beltBoxMagazine||vsvMagazine||tikharMagazine||helsingMagazine||hellbreathMagazine||flameHose||extendedMagazine)&&!ManualReloadRenderRuntime::ContentsReady(owner))*fresh=false;
    if(*fresh||beltBoxMagazine||vsvMagazine||tikharMagazine||helsingMagazine||hellbreathMagazine||flameHose||extendedMagazine){
        AcquireSRWLockShared(&ManualReloadRenderRuntime::lock);
        const auto& cached=ManualReloadRenderRuntime::early;
        const bool cachedScale=cached.valid&&cached.owner==owner&&G->frame_no-cached.handFrame<=1;
        if(*fresh)*fresh=cachedScale;
        if(cachedScale)*magazineScale=ManualReloadHandling::Scale(cached.portEye);
        ReleaseSRWLockShared(&ManualReloadRenderRuntime::lock);
        if(!std::isfinite(*magazineScale)||*magazineScale<.25f||*magazineScale>4){*fresh=false;*magazineScale=1;}
    }
    return true;
}
static bool AbzatsRigidExpected(const ManualReloadRenderRuntime::Frame& f,unsigned indices,float expected[12]){
    using namespace NativeVisualReplay;float parent[12];
    if(!f.valid||!f.beltBox)return false;
    if(indices==612){MountMultiply(f.nativeGun,f.gunFromMagazine,parent);MountMultiply(parent,ManualReloadAbzats::BoxBridge(),expected);return true;}
    if(indices==324){MountMultiply(f.nativeGun,f.coverSkin,expected);return true;}return false;
}
bool GetReloadMechanismCollisionSkin(const void* hud,float* out,unsigned capacity,unsigned* count){
    using namespace ManualReloadRenderRuntime;
    if(!out||!count||!VRMenu::ManualReloadActive())return false;
    Profile p;ManualReloadHandling::Handling state;AcquireSRWLockShared(&lock);p=profile;state=handling;ReleaseSRWLockShared(&lock);
    if(p.valid&&p.hellbreath&&p.hud==hud&&capacity>=32&&ManualReloadRuntime::FastOwner(reinterpret_cast<void*>(p.owner.weapon))){
        bool active=false;float rest[12];AcquireSRWLockShared(&sPumpLock);
        active=sPump.native.hellbreath&&reinterpret_cast<std::uintptr_t>(sPump.native.weapon)==p.owner.weapon&&sPump.visual&&sPump.rootValid&&sPump.frame==G->frame_no;
        memcpy(rest,sPump.restRoot,48);ReleaseSRWLockShared(&sPumpLock);if(!active)return false;
        __try{const auto* skin=*reinterpret_cast<const float* const*>(p.resource+0x50);if(!skin||p.resource[0x89]!=32)return false;
            for(unsigned i=0;i<32;++i)memcpy(out+i*12,skin+i*36+12,48);
            if(!HellbreathCharge::PinBones(out,32,skin+12,rest))return false;*count=32;return true;
        }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
    }
    if(p.valid&&p.flame&&p.hud==hud&&capacity>=37&&ManualReloadRuntime::FastOwner(reinterpret_cast<void*>(p.owner.weapon))){
        bool active=false;float rest[12],angle=0;AcquireSRWLockShared(&sPumpLock);
        active=sPump.native.flame&&reinterpret_cast<std::uintptr_t>(sPump.native.weapon)==p.owner.weapon&&sPump.visual&&sPump.rootValid&&sPump.frame==G->frame_no;
        memcpy(rest,sPump.restRoot,48);angle=sPump.stroke.angle;ReleaseSRWLockShared(&sPumpLock);if(!active)return false;
        __try{const auto* skin=*reinterpret_cast<const float* const*>(p.resource+0x50);if(!skin||p.resource[0x89]!=37)return false;
            float inverse[12],delta[12],lever[12],piston[12],link[12];if(!MountInverse(skin+29*36+12,inverse))return false;MountMultiply(rest,inverse,delta);
            for(unsigned i=0;i<37;++i)MountMultiply(delta,skin+i*36+12,out+i*12);
            FlamePump::Lever(angle,lever);FlamePump::Coupled(angle,piston,link);MountMultiply(rest,piston,out+26*12);MountMultiply(rest,lever,out+27*12);MountMultiply(rest,link,out+28*12);
            *count=37;return true;
        }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
    }
    if(!p.valid||!(p.beltBox||p.tikhar)||capacity<(p.tikhar?28u:23u)||p.hud!=hud||state.Identity()!=p.owner||!state.MechanismOpen()
        ||!ManualReloadRuntime::FastOwner(reinterpret_cast<void*>(p.owner.weapon)))return false;
    if(p.tikhar){__try{const auto* skin=*reinterpret_cast<const float* const*>(p.resource+0x50);if(!skin||p.resource[0x89]!=28)return false;
        for(unsigned i=0;i<28;++i)memcpy(out+i*12,skin+i*36+12,48);float inverse[12],hinge[12],moved[12],delta[12];if(!MountInverse(out,inverse))return false;
        if(state.CoverAngle()>0){ManualReloadTikhar::Hinge(false,state.CoverAngle(),hinge);MountMultiply(out,hinge,moved);MountMultiply(moved,inverse,delta);for(unsigned i=0;i<28;++i)if(i==27||ManualReloadTikhar::MagazineBone(i))MountMultiply(delta,out+i*12,out+i*12);}
        if(state.LatchAngle()>0){ManualReloadTikhar::Hinge(true,state.LatchAngle(),hinge);MountMultiply(out,hinge,moved);MountMultiply(moved,inverse,delta);MountMultiply(delta,out+2*12,out+2*12);}
        *count=28;return true;}__except(EXCEPTION_EXECUTE_HANDLER){return false;}}
    __try {const auto* skin=*reinterpret_cast<const float* const*>(p.resource+0x50);if(!skin||p.resource[0x89]!=23)return false;
        for(unsigned i=0;i<23;++i)memcpy(out+i*12,skin+i*36+12,48);
        float inverse[12],hinge[12],moved[12],delta[12];if(!MountInverse(out+18*12,inverse))return false;
        if(state.CoverAngle()>0){ManualReloadAbzats::Hinge(false,state.CoverAngle(),hinge);MountMultiply(out+18*12,hinge,moved);MountMultiply(moved,inverse,delta);
            float relative[12],inverseCover[12],combined[12],knob[12];ManualReloadAbzats::KnobRelative(state.CoverAngle(),state.CoverOpeningWeight(),relative);
            if(!MountInverse(out+2*12,inverseCover))return false;MountMultiply(delta,out+2*12,combined);MountMultiply(combined,relative,moved);MountMultiply(moved,inverseCover,knob);
            for(unsigned i=0;i<23;++i)if(ManualReloadAbzats::CoverBone(i))MountMultiply(i==3?knob:delta,out+i*12,out+i*12);}
        if(state.LatchAngle()>0){ManualReloadAbzats::Hinge(true,state.LatchAngle(),hinge);MountMultiply(out+18*12,hinge,moved);MountMultiply(moved,inverse,delta);MountMultiply(delta,out+20*12,out+20*12);}
        *count=23;return true;
    }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
bool IsDupletBarrelRigidShader(unsigned indices,unsigned long long vertex,unsigned long long pixel){
    if(indices==36)return vertex==0x65C62A5148831C58ull&&pixel==0xE9F91510B3E6DA0Cull;
    return indices==96?vertex==0x9420C1D720E7C3B8ull&&pixel==0xE805657ED2D4FC5Eull
        :vertex==0x65C62A5148831C58ull&&pixel==0x6597099FD3B895DBull;
}
bool IsDupletBarrelPaletteShader(unsigned indices,unsigned long long vertex,unsigned long long pixel){
    return indices!=96&&vertex==0x79BA9F1ECFAF0CA1ull&&pixel==0x6597099FD3B895DBull;
}
bool PrepareDupletBarrelRigid(const ManualReloadVisual::PackedWeaponDraw& range,unsigned eye,
    unsigned long long vertex,unsigned long long pixel,const float nativeParent[12],float* submitted){
    return IsDupletBarrelRigidShader(range.indexCount,vertex,pixel)
        &&ManualReloadLooseRuntime::BarrelAttachmentDraw(range,eye,nativeParent,submitted);
}
bool PrepareDupletBarrelPalette(const ManualReloadVisual::PackedWeaponDraw& range,unsigned eye,
    unsigned long long vertex,unsigned long long pixel,float* palette,unsigned count,
    const float nativeParent[12],const float submittedParent[12]){
    return palette&&count>=16&&count<=1024&&IsDupletBarrelPaletteShader(range.indexCount,vertex,pixel)
        &&ManualReloadLooseRuntime::BarrelAttachmentDraw(range,eye,nativeParent,nullptr,palette+4,submittedParent);
}
bool PrepareManualReloadRigid(unsigned indices,unsigned long long vertexShader,unsigned long long pixelShader,
    const float nativeParent[12],float submittedParent[12]){
    using namespace ManualReloadRenderRuntime;
    const bool helsingRigid=indices==48&&vertexShader==0x9420C1D720E7C3B8ull&&pixelShader==0xC60F5D5B4F618297ull;
    if(helsingRigid){
        if(!VRMenu::ManualReloadActive())return false;Frame next;AcquireSRWLockShared(&lock);next=frame;ReleaseSRWLockShared(&lock);
        if(!next.valid||!next.helsing||next.frame!=G->frame_no||!ManualReloadRuntime::FastOwner(reinterpret_cast<void*>(next.owner.weapon)))return false;
        float expected[12];MountMultiply(next.nativeGun,next.gunFromMagazine,expected);
        if(!ManualReloadVisual::RigidParentNear(expected,nativeParent,next.rigidTolerance)||!next.modify)return false;
        if(next.hide)memset(submittedParent,0,48);else memcpy(submittedParent,next.targetMagazine,48);return true;
    }
    if(!VRMenu::ManualReloadActive()||(indices!=2184&&indices!=2616&&indices!=612&&indices!=324&&indices!=1188)||vertexShader!=0x65C62A5148831C58ull
        ||pixelShader!=0x6597099FD3B895DBull)return false;
    if(indices==1188){
        ManualReloadRuntime::NativeState native;ManualReload::Phase phase;bool busy=false,held=false,detached=false,valid=false;
        AcquireSRWLockShared(&ManualReloadRuntime::lock);native=ManualReloadRuntime::shared.native;valid=ManualReloadRuntime::shared.nativeValid&&native.tikhar;
        phase=ManualReloadRuntime::shared.session.State();busy=ManualReloadRuntime::shared.session.Busy();held=ManualReloadRuntime::shared.session.HandHeld();
        detached=ManualReloadRuntime::MagazineDetachedLocked(native);ReleaseSRWLockShared(&ManualReloadRuntime::lock);
        if(!valid||!ManualReloadRuntime::FastOwner(reinterpret_cast<void*>(native.owner.weapon)))return false;const auto p=CurrentProfile(native.owner,native.hud);if(!p.valid||!p.tikhar)return false;
        Early e;AcquireSRWLockShared(&lock);e=early;ReleaseSRWLockShared(&lock);if(!e.affineValid||e.affineFrame!=G->frame_no||e.owner!=native.owner)return false;
        float inverse[12],nativeGun[12],submittedGun[12];__try{const auto* skin=*reinterpret_cast<const float* const*>(p.resource+0x50);if(!skin||!MountInverse(skin+4*36+12,inverse))return false;}__except(EXCEPTION_EXECUTE_HANDLER){return false;}
        MountMultiply(nativeParent,inverse,nativeGun);
        // The Tikhar's rigid draw reconstructs the gun in first-eye space.
        // BeginFrame expects the submitted parent, since PublishHandlingSample
        // applies the view correction when converting the tube back to the eye.
        float eyeGun[12];
        MountMultiply(e.affine,nativeGun,eyeGun);
        const float* submittedFromEye=e.inverseCorrection;
        if(!e.valid||e.handFrame!=G->frame_no){
            if(!G->vrCachedViewValid||!MountInverse(G->vrViewCorrection3x4,inverse))return false;
            submittedFromEye=inverse;
        }
        MountMultiply(submittedFromEye,eyeGun,submittedGun);
        Frame next;
        if(!BeginFrame(p,phase,busy,held,detached,nativeGun,submittedGun,next))return false;AcquireSRWLockExclusive(&lock);frame=next;ReleaseSRWLockExclusive(&lock);
        if(!next.modify)return false;
        if(next.hide)memset(submittedParent,0,48);
        else{
            // Apply the same native-space articulation as the ball palette.
            // Rebase it to the tube joint so the caller can use this draw's mount.
            float movedTube[12];
            MountMultiply(next.delta,next.gunFromMagazine,movedTube);
            return ManualReloadVisual::LocalRigidDelta(next.gunFromMagazine,movedTube,submittedParent);
        }
        return true;
    }
    Frame next;AcquireSRWLockShared(&lock);next=frame;ReleaseSRWLockShared(&lock);
    if(next.beltBox){
        float expected[12];if(next.frame!=G->frame_no||!AbzatsRigidExpected(next,indices,expected)
            ||!ManualReloadRuntime::FastOwner(reinterpret_cast<void*>(next.owner.weapon))
            ||!ManualReloadVisual::RigidParentNear(expected,nativeParent,next.rigidTolerance))return false;
        if(indices==612){if(!next.modify)return false;if(next.hide)memset(submittedParent,0,48);else MountMultiply(next.targetMagazine,ManualReloadAbzats::BoxBridge(),submittedParent);return true;}
        if(indices==324&&next.coverMove){float moved[12];MountMultiply(next.coverDelta,next.coverSkin,moved);MountMultiply(next.submittedGun,moved,submittedParent);return true;}
        return false;
    }
    if(indices!=(next.extended?2616u:2184u)||!next.valid||next.strip||next.bullpup||next.vsv||next.tikhar||next.helsing||next.hellbreath||next.flame||next.frame!=G->frame_no||!ManualReloadRuntime::FastOwner(reinterpret_cast<void*>(next.owner.weapon)))return false;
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
    const bool helsingRigid=indices==48&&vertexShader==0x9420C1D720E7C3B8ull&&pixelShader==0xC60F5D5B4F618297ull;
    if(helsingRigid){
        if(!VRMenu::ManualReloadActive()||eye>1)return;Frame next;AcquireSRWLockShared(&lock);next=frame;ReleaseSRWLockShared(&lock);
        if(!next.valid||!next.helsing||next.frame!=G->frame_no||!ManualReloadRuntime::FastOwner(reinterpret_cast<void*>(next.owner.weapon)))return;
        float expected[12];MountMultiply(next.nativeGun,next.gunFromMagazine,expected);if(!ManualReloadVisual::RigidParentNear(expected,nativeParent,next.rigidTolerance))return;
        next.rigidEyes|=1u<<eye;next.parts|=2;AcquireSRWLockExclusive(&lock);
        if(!eye&&appearanceOwner==next.owner&&currentAppearance.helsing){memset(currentAppearance.palette[1],0,sizeof(currentAppearance.palette[1]));memcpy(currentAppearance.material[1],nativeParent+12,16);currentAppearance.mask|=2;appearanceFrames[1]=G->frame_no;
            if(handling.Identity()==next.owner&&handling.HasMagazine())memcpy(heldAppearance.material[1],currentAppearance.material[1],16);}
        frame=next;ReleaseSRWLockExclusive(&lock);
        if(next.collisionReady&&next.paletteEyes==RequiredReloadDrawRoutes()&&next.rigidEyes==RequiredReloadDrawRoutes()&&next.parts==3){AcquireSRWLockExclusive(&ManualReloadRuntime::lock);if(ManualReloadRuntime::shared.native.owner==next.owner){ManualReloadRuntime::shared.renderReady=true;ManualReloadRuntime::shared.renderOwner=next.owner;ManualReloadRuntime::shared.renderFrame=next.frame;}ReleaseSRWLockExclusive(&ManualReloadRuntime::lock);}return;
    }
    if(!VRMenu::ManualReloadActive()||eye>1||(indices!=2184&&indices!=2616&&indices!=612&&indices!=324&&indices!=1188)||vertexShader!=0x65C62A5148831C58ull
        ||pixelShader!=0x6597099FD3B895DBull)return;
    Frame next;AcquireSRWLockShared(&lock);next=frame;ReleaseSRWLockShared(&lock);
    if(indices==1188){
        if(!next.valid||!next.tikhar||next.frame!=G->frame_no||!ManualReloadRuntime::FastOwner(reinterpret_cast<void*>(next.owner.weapon)))return;
        float expected[12];MountMultiply(next.nativeGun,next.gunFromMagazine,expected);if(!ManualReloadVisual::RigidParentNear(expected,nativeParent,next.rigidTolerance))return;
        next.rigidEyes|=1u<<eye;next.parts|=2;AcquireSRWLockExclusive(&lock);
        if(!eye){if(appearanceOwner!=next.owner){currentAppearance={};appearanceOwner=next.owner;currentAppearance.lifetime=next.owner.lifetime;currentAppearance.asset=reinterpret_cast<std::uintptr_t>(profile.resource);currentAppearance.tikhar=true;}
            memset(currentAppearance.palette[1],0,sizeof(currentAppearance.palette[1]));memcpy(currentAppearance.material[1],nativeParent+12,16);currentAppearance.mask|=2;appearanceFrames[1]=G->frame_no;
            if(handling.Identity()==next.owner&&handling.HasMagazine()){memcpy(heldAppearance.material[1],currentAppearance.material[1],16);}}
        frame=next;ReleaseSRWLockExclusive(&lock);return;
    }
    if(next.beltBox){
        float expected[12];if(next.frame!=G->frame_no||!AbzatsRigidExpected(next,indices,expected)
            ||!ManualReloadRuntime::FastOwner(reinterpret_cast<void*>(next.owner.weapon))
            ||!ManualReloadVisual::RigidParentNear(expected,nativeParent,next.rigidTolerance))return;
        if(indices!=612)return;
        next.rigidEyes|=1u<<eye;next.parts|=4;
        AcquireSRWLockExclusive(&lock);
        if(!eye&&appearanceOwner==next.owner&&currentAppearance.beltBox){
            memset(currentAppearance.palette[2],0,sizeof(currentAppearance.palette[2]));
            memcpy(currentAppearance.material[2],nativeParent+12,16);currentAppearance.mask|=4;appearanceFrames[2]=G->frame_no;
            if(handling.Identity()==next.owner&&handling.HasMagazine()){
                memcpy(heldAppearance.material[2],currentAppearance.material[2],16);memcpy(heldAppearance.palette[2],currentAppearance.palette[2],sizeof(currentAppearance.palette[2]));}
        }
        frame=next;ReleaseSRWLockExclusive(&lock);
        const bool ready=next.collisionReady&&next.paletteEyes==RequiredReloadDrawRoutes()&&next.rigidEyes==RequiredReloadDrawRoutes()&&next.parts==7;
        if(ready){AcquireSRWLockExclusive(&ManualReloadRuntime::lock);
            if(ManualReloadRuntime::shared.native.owner==next.owner){ManualReloadRuntime::shared.renderReady=true;ManualReloadRuntime::shared.renderOwner=next.owner;ManualReloadRuntime::shared.renderFrame=next.frame;}
            ReleaseSRWLockExclusive(&ManualReloadRuntime::lock);}
        return;
    }
    if(indices!=(next.extended?2616u:2184u)||!next.valid||next.strip||next.bullpup||next.vsv||next.tikhar||next.helsing||next.hellbreath||next.flame||next.frame!=G->frame_no)return;
    float expected[12];NativeVisualReplay::MountMultiply(next.nativeGun,next.gunFromMagazine,expected);
    if(!ManualReloadVisual::RigidParentNear(expected,nativeParent,next.rigidTolerance))return;
    next.rigidEyes|=1u<<eye;
    AcquireSRWLockExclusive(&lock);frame=next;ReleaseSRWLockExclusive(&lock);
    const bool ready=next.collisionReady&&next.paletteEyes==RequiredReloadDrawRoutes()&&next.rigidEyes==RequiredReloadDrawRoutes()&&next.parts==7;
    AcquireSRWLockExclusive(&ManualReloadRuntime::lock);
    if(ready&&ManualReloadRuntime::shared.native.owner==next.owner){
        ManualReloadRuntime::shared.renderReady=true;ManualReloadRuntime::shared.renderOwner=next.owner;ManualReloadRuntime::shared.renderFrame=next.frame;
    }
    ReleaseSRWLockExclusive(&ManualReloadRuntime::lock);
}
