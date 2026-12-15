#include "ManualReloadOpening.h"
#include "ManualReloadFlick.h"
namespace ManualReloadLooseRuntime {
using namespace NativeVisualReplay;
using ManualReloadDuplet::BarrelAttachment;
using ManualReloadDuplet::BarrelAttachmentSlots;
struct Presentation {
    Owner owner;
    unsigned affineFrame=~0u,handFrame=~0u,receiverFrame=~0u,paletteFrame=~0u,dupletDrawFrame=~0u,eyes[4]={},barrelEyes=0,suppressorEyes=0,laserEyes=0;
    float affine[12]={},nativeGun[12]={},receiver[12]={},rawHand[12]={},reference[12]={},supply[12]={},carrierRound[12]={};
    float dupletSubmittedReceiver[12]={};
    float rigidTolerance[3]={};
    bool affineValid=false,valid=false,receiverValid=false,supplyValid=false;
    ReloadPouchReserve::GrabVolume pouch;
};
struct Interaction {
    Owner owner;
    bool wasGrip=true,barrel=false,hammer=false,bigunBlocked=true;
    ManualReloadOpening::Button openingButton;
    ManualReloadFlick::Gesture closingFlick;
    float startAngle=0,polar=0,grab[12]={},worldShell[12]={},startReference[12]={};
    bool worldValid=false;
};
static float PouchContactDistance(const Presentation& shown,const float grip[12]){
    float inverse[12],target[12];
    if(!shown.supplyValid||!MountInverse(grip,inverse))return (std::numeric_limits<float>::infinity)();
    MountMultiply(shown.supply,inverse,target);
    float squared=0;
    for(unsigned r=0;r<3;++r){
        const float d=shown.reference[r*4+3]-target[r*4+3];
        squared+=d*d;
    }
    MountMultiply(shown.carrierRound,inverse,target);
    float carrierSquared=0;
    for(unsigned r=0;r<3;++r){
        const float d=shown.reference[r*4+3]-target[r*4+3];
        carrierSquared+=d*d;
    }
    return (std::min)(squared,carrierSquared);
}
static Presentation presentation;
static Interaction interaction;
static ReloadMagazineAppearance::Snapshot shellAppearance;
static ReloadMagazineAppearance::Snapshot heldAppearance;
static void UpdateQuadHeldAppearanceLocked(){
    if(session.Held())ManualReloadDupletQuad::Palette(session.HeldShells(),session.Bundle(),heldAppearance.palette[0],ReloadMagazineAppearance::PaletteFloats);
}
static std::uint64_t shellLifetime=0;
static std::uintptr_t shellAsset=0;
static bool shellReady=false;
static unsigned shellAppearanceFrame=~0u;
static std::uintptr_t geometryIdentity=0;
struct BarrelBinding {
    Owner owner;
    BarrelAttachment kind=BarrelAttachment::None;
    const BYTE* hud=nullptr;
    const BYTE* resource=nullptr;
    float bounds[6]={},rootFromAttachment[12]={};
    ManualReloadVisual::PackedWeaponDraw draws[4];
};
static BarrelBinding barrelBindings[BarrelAttachmentSlots];
static ManualReloadVisual::PackedWeaponDraw breakActionBodyDraws[3];
static unsigned BarrelBindingSlot(BarrelAttachment kind){return kind==BarrelAttachment::Laser?2u:kind==BarrelAttachment::Suppressor?1u:0u;}
static LONG BarrelKindBit(BarrelAttachment kind){return kind==BarrelAttachment::None?0:1L<<static_cast<unsigned>(kind);}

static bool BarrelSkin(const Native& current,const BarrelBinding& binding,float root[12],float childSkin[12]){
    if(binding.owner!=current.owner||binding.kind==BarrelAttachment::None||!Owns(current))return false;
    __try {
        const auto modelRef=*reinterpret_cast<const BYTE* const*>(binding.hud+8);
        if(!modelRef)return false;
        const auto model=*reinterpret_cast<const BYTE* const*>(modelRef);
        if(!model||*reinterpret_cast<const BYTE* const*>(model+8)!=binding.resource||binding.resource[0x89]!=1)return false;
        const auto* skin=*reinterpret_cast<const float* const*>(current.resource+0x50);
        const auto* attachmentSkin=*reinterpret_cast<const float* const*>(binding.resource+0x50);
        if(!skin||!attachmentSkin)return false;
        memcpy(root,skin+20*36+12,48);
        memcpy(childSkin,attachmentSkin+12,48);
    }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
    return MountFinite(root,12)&&MountFinite(childSkin,12);
}
static bool BarrelWorld(const Native& current,const BarrelBinding& binding,float gun[12],float child[12],float gunFromAttachment[12]){
    float inverse[12];
    if(!ManualReloadRenderRuntime::World(current.hud,gun)||!ManualReloadRenderRuntime::World(binding.hud,child)
        ||!MountInverse(gun,inverse))return false;
    MountMultiply(inverse,child,gunFromAttachment);
    return true;
}
static void ResetBarrelEyesLocked(){
    if(presentation.paletteFrame==G->frame_no)return;
    presentation.paletteFrame=G->frame_no;
    presentation.barrelEyes=presentation.suppressorEyes=presentation.laserEyes=0;
    memset(presentation.eyes,0,sizeof(presentation.eyes));
}
static void UpdateBarrelRenderReadyLocked(){
    const unsigned routes=RequiredReloadDrawRoutes();
    const bool barrelReady=barrelBindings[0].kind==BarrelAttachment::None||presentation.barrelEyes==routes;
    const bool suppressorReady=barrelBindings[1].kind==BarrelAttachment::None||presentation.suppressorEyes==(routes|(routes<<2));
    const bool laserReady=barrelBindings[2].kind==BarrelAttachment::None||presentation.laserEyes==routes;
    if(barrelReady&&suppressorReady&&laserReady&&presentation.eyes[0]==routes&&presentation.eyes[1]==routes&&presentation.eyes[2]==routes
        &&(!native.shambler||presentation.eyes[3]==routes)){
        renderReady=true;
        renderOwner=native.owner;
    }
}
static bool BarrelAttachmentDraw(const ManualReloadVisual::PackedWeaponDraw& range,unsigned eye,const float parent[12],
    float* submitted,float* palette,const float* submittedParent){
    const auto kind=ManualReloadDuplet::AttachmentKind(range.indexCount);
    if(kind==BarrelAttachment::None||!range.Valid()||!VRMenu::ManualReloadActive()||!MountFinite(parent,12))return false;
    const unsigned slot=BarrelBindingSlot(kind),part=ManualReloadDuplet::AttachmentPartSlot(range.indexCount);
    Native current;Presentation shown;BarrelBinding binding;float opening=0;bool enabled=false;
    AcquireSRWLockShared(&lock);
    current=native;shown=presentation;binding=barrelBindings[slot];opening=angle;enabled=valid&&geometryReady;
    ReleaseSRWLockShared(&lock);
    if(!enabled||kind!=binding.kind||!current.quiet||!shown.receiverValid||shown.owner!=current.owner
        ||shown.receiverFrame!=G->frame_no||shown.dupletDrawFrame!=G->frame_no)return false;
    float root[12],skin[12];
    if(!BarrelSkin(current,binding,root,skin)||(palette&&!ManualReloadVisual::Near(palette,skin)))return false;
    const bool newDraw=!(binding.draws[part]==range);
    if(newDraw){
        // Learn the immutable part range only from its actual owned draw.
        // The native child HUD world can lag behind the draw during turns.
        float gun[12],child[12],attachment[12],expected[12],tolerance[3],inverseRoot[12];
        if(!BarrelWorld(current,binding,gun,child,attachment)
            ||!ManualReloadVisual::RigidJoinTolerance(gun,child,parent,tolerance)
            ||!MountInverse(root,inverseRoot))return false;
        MountMultiply(shown.nativeGun,attachment,expected);
        if(!palette)MountMultiply(expected,skin,expected);
        if(!ManualReloadVisual::RigidParentNear(parent,expected,tolerance))return false;
        MountMultiply(inverseRoot,attachment,binding.rootFromAttachment);
    }
    if(newDraw||eye<2){
        AcquireSRWLockExclusive(&lock);
        auto& live=barrelBindings[slot];
        const bool same=native.owner==current.owner&&live.hud==binding.hud&&live.resource==binding.resource;
        if(same){
            if(newDraw){
                live.draws[part]=range;
                memcpy(live.rootFromAttachment,binding.rootFromAttachment,48);
            }
            if(eye<2){
                ResetBarrelEyesLocked();
                if(kind==BarrelAttachment::Laser){if(range.indexCount!=36)presentation.laserEyes|=1u<<eye;}
                else if(kind==BarrelAttachment::Suppressor)presentation.suppressorEyes|=1u<<(eye+2*part);
                else presentation.barrelEyes|=1u<<eye;
                UpdateBarrelRenderReadyLocked();
            }
        }
        ReleaseSRWLockExclusive(&lock);
        if(!same)return false;
    }
    if((!submitted&&!palette)||opening==0)return false;
    // Rebuild the child from the same submitted receiver as the moving barrel.
    // The native instance can carry the preceding camera pose on a turn.
    float hinge[12],barrel[12],target[12];
    if(!ManualReloadBreakAction::Hinge(opening,hinge))return false;
    MountMultiply(shown.dupletSubmittedReceiver,hinge,barrel);
    MountMultiply(barrel,binding.rootFromAttachment,target);
    if(palette){
        float inverse[12],local[12];
        if(!MountInverse(submittedParent,inverse))return false;
        MountMultiply(inverse,target,local);
        MountMultiply(local,skin,palette);
        return MountFinite(palette,12);
    }
    MountMultiply(target,skin,submitted);
    return MountFinite(submitted,12);
}
static bool FixedAttachment(const Native& current,const BYTE* member,const WorldCollisionNative::ModelBinding& child){
    if(!member||!child.resource||child.asset->count!=1||child.asset->influences[0].bone!=0)return false;
    __try {
        if(static_cast<const BYTE*>(child.resource)[0x89]!=1)return false;
        const auto table=*reinterpret_cast<const BYTE* const*>(member);
        if(table!=base+0xaa85e0&&table!=base+0xaab4c0)return false;
        const auto configuration=*reinterpret_cast<const BYTE* const*>(member+0x440);
        if(!configuration)return false;
        const auto token=*reinterpret_cast<const char* const*>(configuration+0x70);
        if(!token)return false;
        const char* socket=token+0x14;
        // These sockets are on bones left alone by each reload palette.
        // For example, the quad Duplet's scope mount is on the receiver,
        // even though the quad barrels themselves follow the hinge.
        if(current.bigun)return !strcmp(socket,"loc_dzinn")||!strcmp(socket,"loc_zvonok")||!strcmp(socket,"loc_lazer");
        if(!current.revolver&&!current.shambler)return !strcmp(socket,"loc_butt")||!strcmp(socket,"loc_klema");
        if(!strcmp(socket,"loc_barrel")||!strcmp(socket,"loc_glushak")||!strcmp(socket,"loc_kolimator")
            ||!strcmp(socket,"loc_lazer")||!strcmp(socket,"loc_mount")||!strcmp(socket,"loc_envg"))return true;
        return current.revolver&&(!strcmp(socket,"loc_butt")||!strcmp(socket,"loc_optika")||!strcmp(socket,"loc_pivot"));
    }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
static bool Geometry(const Native& current){
    AcquireSRWLockShared(&WorldCollisionRuntime::lock);
    const auto& gun=WorldCollisionRuntime::gun;
    AcquireSRWLockShared(&lock);const bool cached=geometryOwner==current.owner&&geometryIdentity==gun.identity;
    bool qualified=geometryReady;ReleaseSRWLockShared(&lock);
    if(!cached){
        BarrelBinding nextBarrels[BarrelAttachmentSlots];
        const auto& root=gun.models[0];
        qualified=gun.identity&&root.hud==current.hud&&root.resource==current.resource&&root.asset
            &&!strcmp(root.asset->name,current.bigun?"dynamic/hud/weapon/bigun/bigun":current.shambler?"dynamic/hud/weapon/uboynicheg/uboynicheg":current.revolver?"dynamic/hud/weapon/revolver/a_revolver":"dynamic/hud/weapon/duplet/duplet");
        if(current.bigun&&qualified&&!ManualReloadBigun::ModelMatches(root.asset->sha))qualified=false;
        __try {const auto weapon=reinterpret_cast<const BYTE*>(current.owner.weapon);
            const unsigned count=*reinterpret_cast<const WORD*>(weapon+0xb82),capacity=*reinterpret_cast<const WORD*>(weapon+0xb80);
            const auto attachments=*reinterpret_cast<const BYTE* const* const*>(weapon+0xb78);
            if(count>16||count>capacity||(count&&!attachments))qualified=false;
            else for(unsigned i=1;i<=count&&qualified;++i){const auto& child=gun.models[i];
                if(!child.hud)continue;
                if(!child.asset){qualified=false;break;}
                if(FixedAttachment(current,attachments[i-1],child))continue;
                const auto* name=child.asset->name;
                if(!current.revolver&&!current.shambler&&!current.bigun
                    &&(!strcmp(name,"dynamic/hud/weapon/att/duplet_quadbarrel")
                    ||!strcmp(name,"dynamic/hud/weapon/att/duplet_barrel_long")
                    ||!strcmp(name,"dynamic/hud/weapon/att/duplet_silencer")
                    ||!strcmp(name,"dynamic/hud/weapon/att/att_lazer"))){
                    const bool quad=!strcmp(name,"dynamic/hud/weapon/att/duplet_quadbarrel");
                    const bool suppressor=!strcmp(name,"dynamic/hud/weapon/att/duplet_silencer");
                    const bool laser=!strcmp(name,"dynamic/hud/weapon/att/att_lazer");
                    if(laser){
                        const auto member=attachments[i-1];
                        const auto configuration=member?*reinterpret_cast<const BYTE* const*>(member+0x440):nullptr;
                        if(!configuration||!NativeEntityNameEquals(*reinterpret_cast<const BYTE* const*>(configuration+0x70),"loc_lazer")){
                            qualified=false;
                            break;
                        }
                    }
                    const auto kind=quad?BarrelAttachment::Quad:suppressor?BarrelAttachment::Suppressor
                        :laser?BarrelAttachment::Laser:BarrelAttachment::Long;
                    auto& nextBarrel=nextBarrels[BarrelBindingSlot(kind)];
                    const bool modelMatches=quad?ManualReloadDupletQuad::ModelMatches(child.asset->sha)
                        :suppressor?ManualReloadDuplet::SuppressorModelMatches(child.asset->sha)
                        :laser?ManualReloadDuplet::LaserModelMatches(child.asset->sha)
                        :ManualReloadDuplet::LongBarrelModelMatches(child.asset->sha);
                    if((!suppressor&&!laser&&quad!=current.quad)||!modelMatches||nextBarrel.kind!=BarrelAttachment::None
                        ||!child.resource||static_cast<const BYTE*>(child.resource)[0x89]!=1
                        ||child.asset->count!=1||child.asset->influences[0].bone!=0){
                        qualified=false;
                        break;
                    }
                    nextBarrel.owner=current.owner;
                    nextBarrel.kind=kind;
                    nextBarrel.hud=static_cast<const BYTE*>(child.hud);
                    nextBarrel.resource=static_cast<const BYTE*>(child.resource);
                    const auto& box=child.asset->influences[0];
                    memcpy(nextBarrel.bounds,&box.low,12);
                    memcpy(nextBarrel.bounds+3,&box.high,12);
                }else qualified=false;
            }
        }__except(EXCEPTION_EXECUTE_HANDLER){qualified=false;}
        if(current.quad&&nextBarrels[0].kind!=BarrelAttachment::Quad)qualified=false;
        AcquireSRWLockExclusive(&lock);
        if(valid&&native.owner==current.owner){
            geometryOwner=current.owner;
            geometryIdentity=gun.identity;
            geometryReady=qualified;
            LONG mask=0;
            for(unsigned i=0;i<BarrelAttachmentSlots;++i){
                barrelBindings[i]=qualified?nextBarrels[i]:BarrelBinding{};
                mask|=BarrelKindBit(barrelBindings[i].kind);
            }
            for(auto& draw:breakActionBodyDraws)draw={};
            renderReady=false;
            renderOwner={};
            presentation.paletteFrame=~0u;
            InterlockedExchange(&barrelAttachmentMask,mask);
        }else qualified=false;
        ReleaseSRWLockExclusive(&lock);
    }
    ReleaseSRWLockShared(&WorldCollisionRuntime::lock);return qualified;
}
static bool NearBarrelAttachment(const Native& current,const float reference[12],float opening,float radius){
    BarrelBinding bindings[BarrelAttachmentSlots];
    AcquireSRWLockShared(&lock);memcpy(bindings,barrelBindings,sizeof(bindings));ReleaseSRWLockShared(&lock);
    float hinge[12],inverseHinge[12],point[12];
    if(!ManualReloadBreakAction::Hinge(opening,hinge)||!MountInverse(hinge,inverseHinge))return false;
    MountMultiply(inverseHinge,reference,point);
    for(const auto& binding:bindings){
        float gun[12],world[12],attachment[12],root[12],skin[12],child[12],inverseChild[12],relative[12];
        if(!BarrelSkin(current,binding,root,skin)||!BarrelWorld(current,binding,gun,world,attachment))continue;
        MountMultiply(attachment,skin,child);
        if(!MountInverse(child,inverseChild))continue;
        MountMultiply(root,point,relative);
        MountMultiply(inverseChild,relative,relative);
        float distance=0;
        for(unsigned r=0;r<3;++r){
            const float p=relative[r*4+3];
            const float d=p<binding.bounds[r]?binding.bounds[r]-p:p>binding.bounds[r+3]?p-binding.bounds[r+3]:0;
            distance+=d*d;
        }
        if(distance<=radius*radius)return true;
    }
    return false;
}
static bool Pouch(float mount[12]){
    EquipmentSnapshot body;float tracking[12];
    return GetEquipmentSnapshot(body)&&EquipmentMount(EquipmentLayout::AmmoPouch,body.body,EquipmentLayout::Anchor(EquipmentLayout::AmmoPouch),tracking)
        &&TrackingItemToHead(body.head,tracking,GetTrackingWorldScale(),mount);
}
static bool ShellWorld(const PhysicalThrowables::HandFrame& hand,const Native& current,float out[12],bool bundle=false){
    if(!hand.referenceValid||!hand.Matches(G->frame_no,current.owner.recenter,sChargerInputLeftIndex,current.owner.epoch,current.owner.viewGeneration))return false;
    float reference[12];MountMultiply(hand.worldFromModel,hand.modelFromReference,reference);
    MountMultiply(reference,ManualReloadLoose::Grip(current.revolver,current.shambler,current.bigun,bundle),out);return MountFinite(out,12);
}
static bool Receiver(const Native& current,Presentation& next){
    float inverse[12],view[12],world[12],root[12],parent[12];
    if(!MountInverse(G->vrViewCorrection3x4,inverse)||!ManualReloadRenderRuntime::World(current.hud,world))return false;
    __try {const auto* skin=*reinterpret_cast<const float* const*>(current.resource+0x50);
        if(!skin||!MountFinite(skin+ManualReloadLoose::Root(current.revolver,current.shambler,current.bigun)*36+12,12))return false;memcpy(root,skin+ManualReloadLoose::Root(current.revolver,current.shambler,current.bigun)*36+12,48);
    }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
    MountMultiply(inverse,G->vrCachedView3x4,view);MountMultiply(view,world,next.nativeGun);
    if(!ManualReloadVisual::ViewParentTolerance(world,G->vrCachedView3x4,inverse,next.nativeGun,next.rigidTolerance))return false;
    MountMultiply(next.nativeGun,root,parent);MountMultiply(next.affine,parent,next.receiver);
    next.receiverFrame=G->frame_no;next.receiverValid=MountFinite(next.receiver,12);return next.receiverValid;
}
static void NoteAffine(const float affine[12]){
    Native current;Presentation next;bool enabled=false;
    AcquireSRWLockShared(&lock);current=native;next=presentation;enabled=valid;ReleaseSRWLockShared(&lock);
    if(!enabled||!VRMenu::ManualReloadActive()||!current.allowed||!Owns(current)||!MountFinite(affine,12))return;
    if(next.owner!=current.owner)next={};
    next.owner=current.owner;next.affineFrame=G->frame_no;next.affineValid=true;
    memcpy(next.affine,affine,48);
    // Weapon appearance, button opening and a right-wrist closure use the
    // receiver before the hand draw. NoteHand reuses the same native sample.
    if(!current.bigun&&(next.receiverFrame!=G->frame_no||!next.receiverValid)){
        next.receiverValid=false;if(G->vrCachedViewValid&&Geometry(current))Receiver(current,next);
    }
    AcquireSRWLockExclusive(&lock);if(native.owner==current.owner)presentation=next;ReleaseSRWLockExclusive(&lock);
}
static void NoteHand(const float hand[12],const float* modelFromGrip){
    Native current;Presentation next;bool enabled=false;
    AcquireSRWLockShared(&lock);current=native;next=presentation;enabled=valid;ReleaseSRWLockShared(&lock);
    if(!enabled||!VRMenu::ManualReloadActive()||!current.allowed||!Owns(current)||!G->vrCachedViewValid
        ||!next.affineValid||next.affineFrame!=G->frame_no||next.handFrame==G->frame_no||next.owner!=current.owner||!Geometry(current))return;
    float pouch[12],supply[12];
    if(next.receiverFrame!=G->frame_no||!next.receiverValid){if(!Receiver(current,next))return;}
    memcpy(next.rawHand,hand,48);MountMultiply(hand,modelFromGrip,next.reference);
    next.supplyValid=ManualReloadShoulder::UseWaistPouch&&Pouch(pouch);
    next.pouch.valid=false;
    if(next.supplyValid){
        const float scale=ManualReloadHandling::Scale(next.receiver);
        ManualReloadLoose::Supply(current.revolver,scale,supply,current.shambler,current.bigun);
        MountMultiply(pouch,supply,next.supply);
        memcpy(next.carrierRound,next.supply,48);
        float lo[3],hi[3];
        ReloadPouchGeometry::CarrierRound(scale,current.revolver,current.shambler,current.bigun,supply);
        ReloadPouchGeometry::CarrierRoundBounds(supply,scale,current.revolver,current.shambler,current.bigun,lo,hi);
        const auto carrier=ReloadPouchGeometry::CarrierFor(lo,hi,scale,true,current.bigun);
        if(carrier.Slots()){
            ReloadPouchGeometry::GrabVolume(pouch,carrier,scale,lo,hi,true,next.pouch);
            ReloadPouchGeometry::FirstSlot(carrier,scale,lo,hi,true,supply);
            MountMultiply(pouch,supply,next.carrierRound);
        }
    }
    next.handFrame=G->frame_no;next.valid=MountFinite(next.reference,12)&&MountFinite(next.receiver,12);
    AcquireSRWLockExclusive(&lock);if(native.owner==next.owner)presentation=next;ReleaseSRWLockExclusive(&lock);
}
static bool Palette(const ManualReloadVisual::PackedWeaponDraw& range,unsigned eye,float* palette,unsigned count,
    const float parent[12],const float submittedParent[12]){
    const unsigned indices=range.indexCount;
    const auto bones=ManualReloadLoose::Bones(indices);if(!bones||eye>1||!palette||count<4+12*bones||count>1024)return false;
    const bool duplet=ManualReloadDuplet::Bones(indices)!=0;
    const unsigned slot=ManualReloadLoose::Slot(indices);
    Native current;Presentation shown;Session state;float opening=0;ManualReloadShambler::Pose pump;bool enabled=false;
    AcquireSRWLockShared(&lock);current=native;shown=presentation;state=session;opening=angle;pump=shamblerPose;enabled=valid;
    const bool breakAction=duplet||current.revolver;
    const bool knownDraw=breakAction&&geometryOwner==current.owner&&range.Valid()&&breakActionBodyDraws[slot]==range;
    ReleaseSRWLockShared(&lock);
    if(!enabled||(current.revolver!=ManualReloadLoose::RevolverPart(indices)||current.shambler!=ManualReloadLoose::ShamblerPart(indices))||!VRMenu::ManualReloadActive()||!Owns(current)||shown.owner!=current.owner
        ||!shown.receiverValid||shown.receiverFrame!=G->frame_no)return false;
    float root[12],cylinder[12];
    if(knownDraw?!MountFinite(parent,12):!ManualReloadVisual::RigidParentNear(parent,shown.nativeGun,shown.rigidTolerance))return false;
    __try {const auto* skin=*reinterpret_cast<const float* const*>(current.resource+0x50);if(!skin)return false;
        for(unsigned i=0;i<bones;++i){const auto* matrix=palette+4+12*i;
            if(!ManualReloadVisual::Zero(matrix)&&!ManualReloadVisual::Near(matrix,skin+36*ManualReloadLoose::Global(indices,i)+12))return false;}
        memcpy(root,skin+ManualReloadLoose::Root(current.revolver,current.shambler,current.bigun)*36+12,48);
        if(current.revolver&&indices==6840)memcpy(cylinder,skin+12,48);
    }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
    const bool shamblerMoved=current.shambler&&(opening>.000001f||!ManualReloadVisual::Near(pump.cylinder,HandFingerPose::Identity().m));
    float receiver[12],submittedReceiver[12];
    if(duplet&&!eye){
        MountMultiply(submittedParent,root,submittedReceiver);
        // The weapon shader applies this correction during projection. The
        // hand and guide already use the corrected first-eye view, while
        // barrel children still need the original submitted instance space.
        MountMultiply(G->vrViewCorrection3x4,submittedReceiver,receiver);
        if(!MountFinite(receiver,12))return false;
    }
    AcquireSRWLockExclusive(&lock);
    if(native.owner==current.owner){
        ResetBarrelEyesLocked();
        if(breakAction&&!eye&&geometryOwner==current.owner&&!knownDraw&&range.Valid())
            breakActionBodyDraws[slot]=range;
        if(duplet&&!eye&&geometryOwner==current.owner){
            // All three first-person parts share this submitted parent. Use
            // it for the extension too when the CPU HUD pose is a tick behind.
            memcpy(presentation.receiver,receiver,48);
            memcpy(presentation.dupletSubmittedReceiver,submittedReceiver,48);
            presentation.dupletDrawFrame=G->frame_no;
        }
        presentation.eyes[slot]|=1u<<eye;
        if((slot==2||(current.shambler&&slot==3))&&!eye){
            const unsigned part=current.shambler?slot-2:0;
            if(shellAppearanceFrame!=G->frame_no){shellAppearance={};shellAppearanceFrame=G->frame_no;}
            shellAppearance.shell=true;shellAppearance.bullet=current.revolver;shellAppearance.shambler=current.shambler;
            shellAppearance.mask|=1u<<part;shellAppearance.asset=reinterpret_cast<std::uintptr_t>(current.resource);shellAppearance.lifetime=current.owner.lifetime;
            memcpy(shellAppearance.palette[part],palette,16);
            const float identity[]={1,0,0,0,0,1,0,0,0,0,1,0};memcpy(shellAppearance.palette[part]+4+((current.revolver||current.shambler)?6:0)*12,identity,48);
            memcpy(shellAppearance.material[part],parent+12,16);
            if(current.quad)ManualReloadDupletQuad::Palette(1,false,shellAppearance.palette[0],ReloadMagazineAppearance::PaletteFloats);
        }
        UpdateBarrelRenderReadyLocked();
    }
    ReleaseSRWLockExclusive(&lock);
    if(current.shambler)return shamblerMoved&&ManualReloadShambler::Patch(indices,palette,count,root,pump);
    if(!current.quiet)return false;
    if(current.revolver)return ManualReloadRevolver::Patch(indices,palette,count,root,opening,state.Ejected(),current.ammo.Live(),indices==6840?cylinder:nullptr);
    return ManualReloadDuplet::Patch(indices,palette,count,root,opening,state.Ejected(),current.ammo.Live(),current.quad);
}
static bool Constrain(float hand[12],float watch[12],const float* modelFromGrip){
    Interaction held;Presentation shown;float opening=0;Native current;ManualReloadShambler::Pose pump;
    AcquireSRWLockShared(&lock);current=native;held=interaction;shown=presentation;opening=angle;pump=shamblerPose;ReleaseSRWLockShared(&lock);
    if(current.bigun)return ConstrainBigun(hand,watch,modelFromGrip);
    if(!VRMenu::ManualReloadActive()||!held.barrel||held.owner!=shown.owner||!shown.valid||shown.handFrame!=G->frame_no)return false;
    float hinge[12],barrel[12],reference[12],inverseGrip[12],inverseHand[12],desired[12],delta[12],movedWatch[12];
    if(current.shambler)memcpy(hinge,pump.delta[0],48);else if(!ManualReloadLoose::Hinge(current.revolver,opening,hinge))return false;
    if(!MountInverse(modelFromGrip,inverseGrip)||!MountInverse(hand,inverseHand))return false;
    MountMultiply(shown.receiver,hinge,barrel);MountMultiply(barrel,held.grab,reference);
    if(current.shambler){float raw[12];MountMultiply(hand,modelFromGrip,raw);float squared=0;
        for(unsigned r=0;r<3;++r){for(unsigned c=0;c<3;++c)reference[r*4+c]=raw[r*4+c];const float d=reference[r*4+3]-raw[r*4+3];squared+=d*d;}
        const float units=GetTrackingWorldScale(),escape=1-ManualReloadHandling::Smooth((std::sqrt(squared)-.04f*units)/(.04f*units));
        if(!ManualReloadHandling::Blend(raw,reference,escape,reference))return false;}
    MountMultiply(reference,inverseGrip,desired);
    MountMultiply(desired,inverseHand,delta);MountMultiply(delta,watch,movedWatch);
    memcpy(hand,desired,48);memcpy(watch,movedWatch,48);return true;
}
static bool HoldingCurls(float out[5]){
    AcquireSRWLockShared(&lock);const bool held=session.Held(),bullet=heldAppearance.bullet,shambler=heldAppearance.shambler,bigun=heldAppearance.bigun,bundle=heldAppearance.dupletBundle;ReleaseSRWLockShared(&lock);
    if(held)ManualReloadLoose::Curls(bullet,out,shambler,bigun,bundle);return held;
}
static bool HandCollision(float attachment[12],float bounds[12],std::uintptr_t* identity){
    if(!attachment||!bounds||!identity||!VRMenu::ManualReloadActive())return false;
    Native current;bool held=false,bundle=false;unsigned slots=0;AcquireSRWLockShared(&lock);current=native;held=session.Held();bundle=session.Bundle();slots=session.HeldShells();ReleaseSRWLockShared(&lock);
    if(!held||current.owner.lifetime!=CurrentManualReloadEngineLifetime())return false;
    memcpy(attachment,ManualReloadLoose::Grip(current.revolver,current.shambler,current.bigun,bundle),48);
    if(bundle){memcpy(bounds,ManualReloadDupletQuad::BundleBounds(slots),24);memcpy(bounds+6,bounds,24);bounds[5]=bounds[8]=(bounds[2]+bounds[11])*.5f;}
    else ReloadMagazineDrop::BoundsFor(false,bounds,true,current.revolver,false,false,false,current.shambler,false,false,false,current.bigun);
    *identity=reinterpret_cast<std::uintptr_t>(current.resource)^current.owner.weapon^std::uintptr_t(0x6475706c65747368ull)^(bundle?std::uintptr_t(slots)*1099511628211ull:0);return true;
}
static bool GunCollision(const void* hud,const void** attachment,std::uint32_t excluded[4]){
    if(!attachment||!excluded||!VRMenu::ManualReloadActive())return false;
    Native current;unsigned ejected=0;AcquireSRWLockShared(&lock);current=native;ejected=session.Ejected();ReleaseSRWLockShared(&lock);
    if(!ejected||hud!=current.hud||!Owns(current))return false;
    *attachment=nullptr;excluded[0]=current.revolver?(ejected&63u)<<3:((ejected&1)?1u<<14:0u)|((ejected&2)?1u<<16:0u)|((current.quad&&(ejected&4))?1u<<15:0u)|((current.quad&&(ejected&8))?1u<<17:0u);
    excluded[1]=excluded[2]=excluded[3]=0;return true;
}
static bool UpdateInput(bool grip,bool trigger,bool blocked,bool releaseButton,bool releaseBlocked,
    DupletGraspContact& dupletGrasp,const EquipmentSnapshot& equipment,bool body,bool shoulderContact,const void* faceDrop){
    if(InterlockedCompareExchange(&bigunActive,0,0))return UpdateBigunInput(grip,trigger,blocked,
        equipment,body,shoulderContact);
    static bool wasActive=false;
    Native current;Presentation shown;Interaction held;Session state;ManualReloadShambler::Mechanism mechanism;ManualReloadShambler::Pose pump;float opening=0;bool enabled=false,drawReady=false,contents=false;ULONGLONG tick=0;
    AcquireSRWLockShared(&lock);current=native;shown=presentation;held=interaction;state=session;mechanism=shamblerMechanism;pump=shamblerPose;opening=angle;enabled=valid;tick=observed;
    drawReady=renderReady&&geometryReady&&renderOwner==current.owner;contents=shellReady&&shellLifetime==current.owner.lifetime&&shellAsset==reinterpret_cast<std::uintptr_t>(current.resource);
    ReleaseSRWLockShared(&lock);
    if(!installed||!VRMenu::ManualReloadActive()){if(wasActive)Abort();wasActive=false;return false;}
    wasActive=true;
    const bool active=enabled&&Owns(current);
    if(!active&&!state.Held()&&!held.barrel){
        AcquireSRWLockExclusive(&lock);automaticAllowed=false;interaction.wasGrip=grip;ReleaseSRWLockExclusive(&lock);return false;
    }
    const bool oldHeld=state.Held(),oldOpen=state.Open(),oldBundle=state.Bundle();const unsigned oldShells=state.HeldShells();const auto oldSequence=state.Pending().sequence;
    if(held.owner!=current.owner){held={};held.owner=current.owner;held.wasGrip=grip;}
    const bool tracked=body&&equipment.leftValid&&equipment.rightValid&&equipment.body.epoch==current.owner.epoch
        &&equipment.recenter==current.owner.recenter;
    const bool menus=VRMenu::IsOpen()||IsPauseMenuExpected()||IsNativeMainMenuCached()||IsInventoryMenuHeld()||IsJournalPresented();
    const bool safe=tracked&&!menus&&IsGameplayModeActive()&&!ScriptedHandPerformanceActive()
        &&!VRMenu::GetSettings().gamepadMode;
    const bool qualified=enabled&&safe&&GetTickCount64()-tick<=250&&current.allowed&&drawReady&&contents
        &&ManualReloadDropsRuntime::Available()&&active;
    const bool available=qualified&&!blocked;
    const bool presentationFresh=current.quiet&&shown.valid&&shown.owner==current.owner&&G->frame_no-shown.handFrame<=1;
    const bool physical=available&&presentationFresh;
    const bool receiverFresh=current.quiet&&shown.receiverValid&&shown.owner==current.owner&&G->frame_no-shown.receiverFrame<=1;
    // Only the cylinder and hinged barrels support the button toggle.
    // Clear a physical hold or stroke if the option changed while paused.
    const bool buttonOnly=!current.shambler&&VRMenu::GetSettings().buttonOnlyHinges;
    if(buttonOnly){held.barrel=false;held.closingFlick.Reset();}
    const float beforeButton=opening;
    opening=held.openingButton.Update(ManualReload::ManualButton(releaseButton,faceDrop,current.owner.weapon),
        qualified&&!releaseBlocked&&receiverFresh&&!trigger&&!held.closingFlick.Closing()&&!current.shambler
        &&!state.Held()&&!state.Pending().Valid()&&!held.barrel,
        current.revolver,GetTickCount64(),opening,ManualReloadLoose::OpenAngle(current.revolver),ManualReloadLoose::UsableAngle(current.revolver));
    if(opening>=ManualReloadLoose::UsableAngle(current.revolver)&&!current.shambler&&!state.Open())state.SetOpen(true);
    const bool buttonMoving=held.openingButton.Running()||opening!=beforeButton;
    const bool buttonClosed=buttonMoving&&opening==0&&state.Open()&&state.SetOpen(false);
    const float beforeFlick=opening;float closingAxis[3]={},receiverRight[3]={},upwardPitch[3]={};
    // A Duplet wrist stroke can begin while the button opening curve is running.
    // Once the stroke qualifies, it takes over at the current barrel angle.
    const bool tracksFlick=!buttonMoving||(!current.revolver&&!held.openingButton.Closing());
    const bool flickAllowed=!buttonOnly&&qualified&&!releaseBlocked&&receiverFresh&&(!trigger||held.closingFlick.Closing())&&!current.shambler
        &&!state.Held()&&!state.Pending().Valid()&&(!held.barrel||!current.revolver)&&tracksFlick
        &&ManualReloadFlick::ClosingAxis(equipment.head,shown.receiver,current.revolver,closingAxis)
        &&(current.revolver?ManualReloadFlick::ClosingAxis(equipment.head,shown.receiver,false,receiverRight)
            :ManualReloadFlick::UpwardPitchAxis(equipment.head,shown.receiver,upwardPitch));
    // GetTickCount64 shares timestamps across consecutive headset frames.
    // Time the directional velocity with the high-resolution monotonic clock.
    const auto flickNow = flickAllowed
        ? std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now().time_since_epoch()).count() : 0;
    opening=held.closingFlick.Update(flickAllowed,current.revolver,flickNow,G->frame_no,
        equipment.right,closingAxis,opening,ManualReloadLoose::UsableAngle(current.revolver),receiverRight,
        held.barrel&&grip,upwardPitch);
    if(held.closingFlick.Closing())held.openingButton.Cancel();
    const bool flickMoving=held.closingFlick.Closing()||opening!=beforeFlick;
    const bool flickClosed=flickMoving&&opening==0&&(!state.Open()||state.SetOpen(false));

    PhysicalThrowables::HandFrame hand;const bool haveHand=GetPhysicalThrowableHand(false,&hand);
    float shellWorld[12]={};bool worldValid=false;
    ManualReloadHandling::Sample motionSample;motionSample.shell=true;motionSample.bullet=current.revolver;motionSample.shambler=current.shambler;
    if(state.Held()&&haveHand&&ShellWorld(hand,current,shellWorld,state.Bundle())){
        worldValid=true;held.worldValid=true;memcpy(held.worldShell,shellWorld,48);
        ManualReloadDropsRuntime::SampleMotion(hand,current.owner,ManualReloadLoose::Grip(current.revolver,current.shambler,current.bigun,state.Bundle()),motionSample);
    }
    bool drop=false;unsigned cue=(buttonClosed||flickClosed)?1400u:0u;
    if(current.owner.lifetime!=CurrentManualReloadEngineLifetime()){state.Invalidate();held={};opening=0;}
    else if(!safe){held.barrel=false;}
    else if(state.Held()){
        if(!state.Pending().Valid()){
            if(!grip){drop=held.worldValid&&state.Drop();cue=drop?700:0;}
            else if(physical&&(current.shambler||opening>=ManualReloadLoose::UsableAngle(current.revolver))){
                float shell[12];MountMultiply(shown.reference,ManualReloadLoose::Grip(current.revolver,current.shambler,current.bigun,state.Bundle()),shell);
                unsigned nearest=~0u;float best=(std::numeric_limits<float>::infinity)();
                if(current.quad){
                    const bool withinCapture=ManualReloadDupletQuad::SeatNear(shown.receiver,opening,shell,current.ammo.rounds,state.Bundle(),state.HeldShells(),&best);
                    if(!withinCapture)state.LeaveSeatRegion();else if(state.SeatArmed())nearest=current.ammo.rounds<2?1u:0u;
                }else for(unsigned side=0;side<current.ammo.capacity;++side){float distance=0;
                    if((!(current.revolver||current.shambler)||side==current.ammo.rounds)&&!(state.NativeAmmo().Live()&(1u<<side))&&ManualReloadLoose::SeatNear(current.revolver,shown.receiver,opening,shell,side,&distance,current.shambler)&&distance<best){best=distance;nearest=side;}
                }
                if(nearest<current.ammo.capacity&&state.Seat(nearest))cue=1400;
            }
        }
    }else if(held.barrel){
        if(!grip||!physical)held.barrel=false;
        else{
            float inverse[12],relative[12];
            if(MountInverse(shown.receiver,inverse)){
                MountMultiply(inverse,shown.reference,relative);
                if(current.shambler){
                    const float distance=held.startAngle+held.polar-relative[11];
                    if(mechanism.Move(distance,true,physical)){held.barrel=false;cue=1400;}
                    opening=mechanism.distance;
                }else{
                const float polar=ManualReloadLoose::Polar(current.revolver,relative);
                float movement=polar-held.polar;while(movement>3.14159265f)movement-=6.28318531f;while(movement< -3.14159265f)movement+=6.28318531f;
                const auto maximum=ManualReloadLoose::OpenAngle(current.revolver);
                opening=maximum*ManualReloadHandling::AssistTurn(held.startAngle/maximum,(held.startAngle+movement)/maximum);
                if(opening<.08f)opening=0;
                if(opening>=ManualReloadLoose::UsableAngle(current.revolver)&&!state.Open()){state.SetOpen(true);cue=1400;}
                if(opening==0&&state.Open()){state.SetOpen(false);cue=1400;}
                }
            }
        }
    }else if(grip&&!held.wasGrip&&!trigger&&physical&&!buttonMoving&&!flickMoving){
        float inverse[12],relative[12];
        if(MountInverse(shown.receiver,inverse)){
            MountMultiply(inverse,shown.reference,relative);
            const float scale=ManualReloadHandling::Scale(shown.receiver),units=GetTrackingWorldScale();
            const float radius=ManualReloadHandling::MechanismGrabMetres*units/scale;
            const bool duplet=!current.revolver&&!current.shambler;
            const auto weapon=reinterpret_cast<const void*>(current.owner.weapon);
            const bool sharedGrasp=duplet&&dupletGrasp.weapon==weapon;
            float contact[12];
            memcpy(contact,relative,sizeof(contact));
            // The rendered reload hand can carry the other eye's offset in
            // AER. Use the same head-relative grasp for both contact tests.
            if(sharedGrasp)
                for(unsigned r=0;r<3;++r)contact[r*4+3]=dupletGrasp.point[r];
            const float contactScale=sharedGrasp?dupletGrasp.unitsPerMetre:units/scale;
            const bool woodContact=duplet&&ManualReloadDuplet::NearHingedForeEnd(contact,opening,
                ControllerWeaponMount::DupletSupportReach*contactScale);
            if(woodContact&&opening==0.f&&!sharedGrasp)
                dupletGrasp={weapon,{contact[3],contact[7],contact[11]},contactScale};
            const bool mechanismContact=current.shambler
                ?mechanism.needed&&ManualReloadShambler::NearPump(relative,pump,radius)
                :!woodContact
                    &&(ManualReloadLoose::Near(current.revolver,contact,opening,ManualReloadHandling::PartGrabMetres*contactScale)
                    ||(InterlockedCompareExchange(&barrelAttachmentMask,0,0)&&NearBarrelAttachment(current,contact,opening,ManualReloadHandling::PartGrabMetres*contactScale)));
            bool supply=shoulderContact;
            if(ManualReloadShoulder::UseWaistPouch){
                const auto* supplyGrip=ManualReloadLoose::Grip(current.revolver,current.shambler,current.bigun);
                const float distance=PouchContactDistance(shown,supplyGrip);
                supply=!woodContact&&(shown.pouch.Contains(shown.reference,.025f*units)||distance<=.01f*scale*scale
                    ||(!mechanismContact&&current.ammo.reserve&&distance<=.14f*.14f*units*units&&ReloadPouchAssistClear()));
            }
            if(current.shambler){
                if(supply&&!mechanism.needed&&state.SetOpen(true)&&state.PickUp()){held.worldValid=false;cue=700;}
                else if(mechanismContact){
                    float inversePump[12];if(MountInverse(pump.delta[0],inversePump)){
                        held.barrel=true;held.startAngle=mechanism.distance;held.polar=relative[11];MountMultiply(inversePump,relative,held.grab);cue=700;
                    }
                }
            }else if(supply&&state.PickUp()){held.worldValid=false;cue=700;}
            else if(!buttonOnly&&mechanismContact){
                float hinge[12],inverseHinge[12];ManualReloadLoose::Hinge(current.revolver,opening,hinge);
                if(MountInverse(hinge,inverseHinge)){
                    held.barrel=true;held.startAngle=opening;
                    held.polar=ManualReloadLoose::Polar(current.revolver,relative);
                    MountMultiply(inverseHinge,relative,held.grab);cue=700;
                }
            }
        }
    }
    if(current.shambler&&!state.Held()&&!state.Pending().Valid()&&state.Open())state.SetOpen(false);
    held.wasGrip=grip;
    bool committed=false;AcquireSRWLockExclusive(&lock);
    if(native.owner==current.owner&&native.ammo==current.ammo&&session.Held()==oldHeld&&session.Open()==oldOpen&&session.Pending().sequence==oldSequence){
        session=state;interaction=held;angle=opening;automaticAllowed=available;
        if(current.shambler){shamblerMechanism=mechanism;RefreshShamblerPoseLocked();}
        if(!oldHeld&&state.Held()){
            heldAppearance=shellAppearance;
            if(current.quad){heldAppearance.dupletBundle=state.Bundle();UpdateQuadHeldAppearanceLocked();}
        }
        committed=true;
    }
    ReleaseSRWLockExclusive(&lock);
    if(committed&&drop){
        ReloadMagazineAppearance::Snapshot dropped;AcquireSRWLockShared(&lock);
        if(heldAppearance.lifetime==current.owner.lifetime)dropped=heldAppearance;
        ReleaseSRWLockShared(&lock);
        if(oldBundle){
            using namespace WorldContact;using namespace ReloadMagazineDrop;
            Affine base;memcpy(base.m,held.worldShell,48);const auto referenceCentre=Point(base,CentreFor(false,true));
            const Vec spin={motionSample.releaseAngular[0],motionSample.releaseAngular[1],motionSample.releaseAngular[2]};
            for(unsigned slot=0;slot<4;++slot)if(oldShells&(1u<<slot)){
                float world[12];MountMultiply(held.worldShell,ManualReloadDupletQuad::Relative(slot),world);
                auto appearance=dropped;appearance.dupletBundle=false;memset(appearance.palette[0]+4,0,(ReloadMagazineAppearance::PaletteFloats-4)*sizeof(float));
                const float identity[]={1,0,0,0,0,1,0,0,0,0,1,0};memcpy(appearance.palette[0]+4+slot*12,identity,48);
                Affine item;memcpy(item.m,world,48);const auto* c=ManualReloadDupletQuad::Centre(slot);
                const auto velocity=Add(Vec{motionSample.releaseVelocity[0],motionSample.releaseVelocity[1],motionSample.releaseVelocity[2]},Cross(spin,Sub(Point(item,{c[0],c[1],c[2]}),referenceCentre)));
                const float linear[]={velocity.x,velocity.y,velocity.z};ManualReloadDropsRuntime::QueueShell(world,linear,motionSample.releaseAngular,appearance,slot);
            }
        }else ManualReloadDropsRuntime::QueueShell(held.worldShell,motionSample.releaseVelocity,motionSample.releaseAngular,dropped);
    }
    if(committed&&cue&&sVRSystem&&sChargerInputLeftIndex<vr::k_unMaxTrackedDeviceCount)sVRSystem->TriggerHapticPulse(sChargerInputLeftIndex,0,cue);
    (void)worldValid;
    return committed&&(held.barrel||state.Held());
}
}

#if defined(METRO_CONTROLLER_GRIP_HANDS) && defined(METRO_WEAPON_HOLSTER)
static bool DupletActionOpen(const void* weapon)
{
    using namespace ManualReloadLooseRuntime;
    AcquireSRWLockShared(&lock);
    const bool open = valid
        && reinterpret_cast<const void*>(native.owner.weapon) == weapon
        && (angle > 0.f || session.Open() || interaction.openingButton.Running());
    ReleaseSRWLockShared(&lock);
    return open;
}
#endif

bool IsDupletBarrelAttachmentDraw(unsigned indices){
    using namespace ManualReloadLooseRuntime;
    const LONG part=BarrelKindBit(ManualReloadDuplet::AttachmentKind(indices));
    return part&&(InterlockedCompareExchange(&barrelAttachmentMask,0,0)&part)&&VRMenu::ManualReloadActive();
}
unsigned GetDupletBarrelCollisionSkins(const void* hud,WorldCollisionNative::AttachmentSkin* out,unsigned capacity){
    using namespace ManualReloadLooseRuntime;
    if(!out||!InterlockedCompareExchange(&barrelAttachmentMask,0,0)||!VRMenu::ManualReloadActive())return 0;
    Native current;BarrelBinding bindings[BarrelAttachmentSlots];float opening=0;bool enabled=false;
    AcquireSRWLockShared(&lock);
    current=native;memcpy(bindings,barrelBindings,sizeof(bindings));opening=angle;enabled=valid&&geometryReady;
    ReleaseSRWLockShared(&lock);
    if(!enabled||hud!=current.hud||!current.quiet||opening==0)return 0;
    unsigned count=0;
    for(const auto& binding:bindings){
        if(count==capacity)break;
        float gun[12],world[12],attachment[12],root[12],skin[12],local[12];
        if(!BarrelSkin(current,binding,root,skin)||!BarrelWorld(current,binding,gun,world,attachment)
            ||!ManualReloadDupletQuad::AttachmentDelta(root,attachment,opening,local))continue;
        MountMultiply(local,skin,out[count].skin);
        if(MountFinite(out[count].skin,12))out[count++].hud=binding.hud;
    }
    return count;
}

bool GetLooseReloadIdentity(std::uint64_t* lifetime,std::uintptr_t* asset,bool* bullet,bool* shambler,unsigned part){
    using namespace ManualReloadLooseRuntime;if(!lifetime||!asset||part>1)return false;
    AcquireSRWLockShared(&lock);const bool ready=valid&&presentation.paletteFrame==G->frame_no&&(presentation.eyes[2+part]&1)&&(shellAppearance.mask&(1u<<part))
        &&shellAppearance.asset==reinterpret_cast<std::uintptr_t>(native.resource);
    if(ready){*lifetime=shellAppearance.lifetime;*asset=shellAppearance.asset;if(bullet)*bullet=shellAppearance.bullet;if(shambler)*shambler=shellAppearance.shambler;}ReleaseSRWLockShared(&lock);return ready;
}
void SetLooseReloadVisualReady(std::uint64_t lifetime,std::uintptr_t asset,bool ready){
    using namespace ManualReloadLooseRuntime;AcquireSRWLockExclusive(&lock);
    shellLifetime=lifetime;shellAsset=asset;shellReady=ready;ReleaseSRWLockExclusive(&lock);
}
static bool GetLooseReloadAppearance(bool held,ReloadMagazineAppearance::Snapshot* out){
    using namespace ManualReloadLooseRuntime;if(!out)return false;
    Native current;
    AcquireSRWLockShared(&lock);
    const bool ready=valid&&(held?session.Held()&&heldAppearance.mask==ReloadMagazineAppearance::RequiredMask(heldAppearance)&&heldAppearance.lifetime==native.owner.lifetime:
        shellReady&&shellLifetime==native.owner.lifetime&&shellAsset==reinterpret_cast<std::uintptr_t>(native.resource)
        &&shellAppearance.mask==ReloadMagazineAppearance::RequiredMask(shellAppearance)&&native.ammo.reserve!=0);
    current=native;if(ready)*out=held?heldAppearance:shellAppearance;ReleaseSRWLockShared(&lock);
    if(!ready||(!held&&!Owns(current)))return false;
    return true;
}
static bool GetLooseHeldPose(const float worldToSubmitted[12],float out[12]){
    using namespace ManualReloadLooseRuntime;
    if(!worldToSubmitted||!out)return false;
    Native current;bool held=false,bundle=false;AcquireSRWLockShared(&lock);current=native;held=session.Held();bundle=session.Bundle();ReleaseSRWLockShared(&lock);
    if(!held||!VRMenu::ManualReloadActive()||!IsGameplayModeActive()||IsNativeMainMenuCached()||IsPauseMenuExpected()||VRMenu::IsOpen()
        ||current.owner.lifetime!=CurrentManualReloadEngineLifetime())return false;
    PhysicalThrowables::HandFrame hand;float world[12];
    if(!GetPhysicalThrowableHand(false,&hand)||!ShellWorld(hand,current,world,bundle))return false;
    MountMultiply(worldToSubmitted,world,out);return MountFinite(out,12);
}
bool GetLoosePouchPose(float mount[12],bool* fresh,float* scale,unsigned& reserve,
    bool* bullet,bool* shambler,bool* bigun,bool* quad){
    using namespace ManualReloadLooseRuntime;if(!mount||!fresh||!scale||!VRMenu::ManualReloadActive()
        ||!IsGameplayModeActive()||IsNativeMainMenuCached()||IsPauseMenuExpected()||IsInventoryMenuHeld()||IsJournalPresented()
        ||VRMenu::IsOpen()||VRMenu::GetSettings().gamepadMode)return false;
    Native current;Presentation shown;bool enabled=false,ready=false;
    AcquireSRWLockShared(&lock);current=native;shown=presentation;enabled=valid;ready=shellReady&&shellLifetime==current.owner.lifetime&&shellAsset==reinterpret_cast<std::uintptr_t>(current.resource);
    const unsigned held=session.Identity()==current.owner ? session.HeldAmount() : 0;
    ReleaseSRWLockShared(&lock);
    if(!enabled||!Owns(current)||!Pouch(mount))return false;
    if(bullet)*bullet=current.revolver;if(shambler)*shambler=current.shambler;if(bigun)*bigun=current.bigun;if(quad)*quad=current.quad;
    const bool receiverReady=shown.owner==current.owner&&shown.receiverValid
        &&G->frame_no-shown.receiverFrame<=1;
    const bool supplyReady=current.shambler?receiverReady:
        shown.owner==current.owner&&shown.valid&&G->frame_no-shown.handFrame<=1;
    const bool scaleReady=current.shambler?receiverReady:shown.valid&&shown.owner==current.owner;
    *scale=scaleReady?ManualReloadHandling::Scale(shown.receiver):1;
    reserve=current.ammo.reserve-(std::min)(current.ammo.reserve,held);
    *fresh=ready&&reserve!=0&&supplyReady;
    return std::isfinite(*scale)&&*scale>=.25f&&*scale<=4;
}
bool GetLooseCollisionSkin(const void* hud,float out[27*12],unsigned* count){
    using namespace ManualReloadLooseRuntime;
    if(!out||!VRMenu::ManualReloadActive())return false;
    Native current;ManualReloadShambler::Pose pump;float opening=0;unsigned ejected=0;bool enabled=false;
    AcquireSRWLockShared(&lock);current=native;pump=shamblerPose;opening=angle;ejected=session.Ejected();enabled=valid;ReleaseSRWLockShared(&lock);
    if(current.bigun)return BigunCollisionSkin(hud,out,count);
    if(!enabled||hud!=current.hud||(!opening&&!ejected&&(!current.shambler||ManualReloadVisual::Near(pump.cylinder,HandFingerPose::Identity().m)))||!Owns(current))return false;
    __try {const auto* skin=*reinterpret_cast<const float* const*>(current.resource+0x50);if(!skin)return false;
        if(current.shambler){
            float inverse[12];const auto* root=skin+23*36+12;if(!MountInverse(root,inverse))return false;
            if(count)*count=24;
            for(unsigned bone=0;bone<24;++bone){auto* matrix=out+12*bone;memcpy(matrix,skin+36*bone+12,48);
                if(ManualReloadShambler::ManualBone(bone)&&!ManualReloadVisual::Zero(matrix)){float moved[12],delta[12];MountMultiply(root,bone==0?pump.cylinder:pump.delta[bone-5],moved);MountMultiply(moved,inverse,delta);MountMultiply(delta,matrix,matrix);}}
            return MountFinite(out,24*12);
        }
        float hinge[12],inverse[12],moved[12],delta[12];
        if(!ManualReloadLoose::Hinge(current.revolver,opening,hinge)||!MountInverse(skin+ManualReloadLoose::Root(current.revolver,current.shambler,current.bigun)*36+12,inverse))return false;
        MountMultiply(skin+ManualReloadLoose::Root(current.revolver,current.shambler,current.bigun)*36+12,hinge,moved);MountMultiply(moved,inverse,delta);
        if(count)*count=ManualReloadLoose::Count(current.revolver,current.shambler,current.bigun);
        for(unsigned bone=0;bone<ManualReloadLoose::Count(current.revolver,current.shambler,current.bigun);++bone){auto* matrix=out+12*bone;memcpy(matrix,skin+36*bone+12,48);
            if(current.revolver?ManualReloadRevolver::Moving(bone):(bone>=10&&bone<=17)||bone==6||bone==24||bone==25||bone==26){
                if(!ManualReloadVisual::Zero(matrix))MountMultiply(delta,matrix,matrix);
            }
        }
        return MountFinite(out,ManualReloadLoose::Count(current.revolver,current.shambler,current.bigun)*12);
    }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
