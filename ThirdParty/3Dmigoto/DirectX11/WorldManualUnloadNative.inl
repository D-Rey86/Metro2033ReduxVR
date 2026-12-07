namespace WorldManualUnload {
using WorldWeaponAmmo::Load;

enum class Loose { None, Duplet, Revolver };
static bool StandardDuplet(const BYTE* gun){
    static constexpr BYTE bytes[]={0x48,0x89,0x54,0x24,0x10,0x55,0x41,0x54,0x41,0x56,0x48,0x83};
    if(!Pointer(gun+0x1b8)||memcmp(api.image+0x2c11e0,bytes,sizeof(bytes)))return false;
    int mode=1;
    const auto capacity=reinterpret_cast<unsigned(*)(const void*,int*)>(api.image+0x2c11e0);
    return capacity(gun,&mode)==2&&mode!=0;
}
static Loose LooseKind(const BYTE* gun){
    if(!gun)return Loose::None;
    const auto* table=Pointer(gun);
    const auto* visual=Pointer(gun+0x100);
    const auto* model=visual?Pointer(visual+0x70):nullptr;
    if(table==api.image+0xa769f0
        &&NativeEntityNameEquals(model,"dynamic\\hud\\weapon\\duplet\\duplet"))return Loose::Duplet;
    if(table==api.image+0xa7a460
        &&NativeEntityNameEquals(model,"dynamic\\hud\\weapon\\revolver\\a_revolver"))return Loose::Revolver;
    return Loose::None;
}
static const BYTE* LooseSkin(const BYTE* gun,Loose kind){
    if(kind==Loose::None)return nullptr;
    const auto* visual=Pointer(gun+0x100);
    const auto* skin=visual?Pointer(visual+0x100):nullptr;
    return skin&&Pointer(skin)==api.image+0xbfeeb0&&skin[0x89]==(kind==Loose::Duplet?27:26)
        &&Pointer(skin+0x50)?skin:nullptr;
}

static unsigned LiveRounds(BYTE* gun,Loose kind){
    const auto rounds=*reinterpret_cast<const unsigned*>(gun+0x448);
    const unsigned capacity=kind==Loose::Revolver?6u:2u;
    if(rounds>capacity)return 0;
    if(kind==Loose::Duplet){
        unsigned live=0;
        for(unsigned slot=0;slot<2;++slot)
            if(gun[0xbf0+slot]&&!gun[0xbf4+slot])live|=1u<<slot;
        if(unsigned(bool(live&1))+unsigned(bool(live&2))==rounds)return live;
    }
    // World inventory commonly starts with the slot count before the HUD
    // initializes its per-shell flags. Use the native packed order then.
    return (1u<<rounds)-1u;
}

struct Magazine {
    void* reference=nullptr;
    BYTE* player=nullptr;
    unsigned id=0,rounds=0;
};
static Magazine magazines[24];
static BYTE* magazinePlayer=nullptr;
static bool SetRoundCount(BYTE* gun,const Load& load,unsigned count);

static bool MagazineAttachment(const BYTE* magazine,const BYTE* gun){
    if(!gun||Pointer(gun)!=api.image+0xa454a0
        ||*reinterpret_cast<const WORD*>(magazine+0x120)!=61)return false;
    const auto* visual=Pointer(magazine+0x100);
    const auto* model=visual?Pointer(visual+0x70):nullptr;
    return NativeEntityNameEquals(model,"dynamic\\hud\\weapon\\att\\att_magazin_1")
        ||NativeEntityNameEquals(model,"dynamic\\hud\\weapon\\att\\att_magazin_2");
}

static unsigned FindMagazine(const BYTE* entity,const BYTE* player){
    if(!entity||player!=magazinePlayer)return ~0u;
    const auto* reference=Pointer(entity+0xa0);
    for(unsigned i=0;i<ARRAYSIZE(magazines);++i){
        const auto& entry=magazines[i];
        if(entry.reference==reference&&entry.player==player&&entry.rounds)return i;
    }
    return ~0u;
}

static void ResetMagazines(BYTE* player){
    if(magazinePlayer==player)return;
    for(auto& entry:magazines){
        if(entry.reference)api.assign(&entry.reference,nullptr);
        entry={};
    }
    magazinePlayer=player;
}

static bool DetachMagazine(BYTE* magazine,BYTE* gun,BYTE* player,Hold& hold){
    Load load;
    if(IsCampaignWeaponGrant(gun,player)||!WorldWeaponAmmo::ReadLoad(gun,load)||!load.rounds)return false;
    for(unsigned n=0;n<ARRAYSIZE(magazines);++n){
        auto& entry=magazines[n];
        if(entry.reference&&Resolve(entry.reference))continue;
        api.assign(&entry.reference,magazine);
        if(!entry.reference)return false;
        if(!SetRoundCount(gun,load,0)){
            api.assign(&entry.reference,nullptr);
            entry={};
            return false;
        }
        entry.player=player;entry.id=load.id;entry.rounds=load.rounds;
        hold.worldMagazine=n;
        return true;
    }
    return false;
}

static bool SeparateMagazine(BYTE* magazine,BYTE* gun,BYTE* player,Hold& hold){
    hold.original=Transform(magazine);
    Parent(magazine,nullptr,2);
    api.suspendBody(magazine);
    if(!Pointer(magazine+0x318)&&!Resolve(Pointer(magazine+0x118))&&DetachMagazine(magazine,gun,player,hold))
        return true;
    Return(magazine,hold);
    return false;
}

static unsigned Credit(BYTE* player,unsigned id,unsigned rounds){
    WorldWeaponAmmo::Reserve reserve;
    if(!WorldWeaponAmmo::ReadReserve(player,id,reserve))return 0;
    const auto current=*reserve.count;
    const auto amount=(std::min)(rounds,reserve.room);
    if(!amount||current>unsigned(INT_MAX)||amount>unsigned(INT_MAX)-current)return 0;
    reserve.set(reserve.object,int(current+amount));
    if(*reserve.count!=current+amount){
        if(*reserve.count!=current)reserve.set(reserve.object,int(current));
        return 0;
    }
    WorldWeaponAmmo::NotifyPickup(player,reserve,amount);
    return amount;
}

static void FinishMagazine(Hold& hold,BYTE* entity,BYTE* player,bool stow,float scale){
    auto& entry=magazines[hold.worldMagazine];
    if(Resolve(entry.reference)!=entity||!entity)return;
    if(stow&&entry.player==player){
        const unsigned deposit=Credit(player,entry.id,entry.rounds);
        entry.rounds-=deposit;
        if(deposit)QueueInteractionHaptic(hold.hand,GameplayHaptics::Interaction::Collect);
    }
    if(!Place(entity,hold,scale,player))Move(entity,hold.pose);
    if(!entry.rounds){
        api.assign(&entry.reference,nullptr);
        entry={};
    }
}

static bool SetRoundCount(BYTE* gun,const Load& load,unsigned count){
    load.set(gun,int(count),0);
    if(*reinterpret_cast<const unsigned*>(gun+0x448)!=count||gun[0xb38]!=load.chamber){
        if(gun[0xb38]!=load.chamber)load.set(gun,int(load.rounds+load.chamber),1);
        if(*reinterpret_cast<const unsigned*>(gun+0x448)!=load.rounds)load.set(gun,int(load.rounds),0);
        return false;
    }
    WorldWeaponAmmo::UpdateFeed(gun,count);
    return true;
}

static Candidate AttachedMagazine(BYTE* gun,BYTE* player){
    Candidate result;
    auto* registry=Pointer(api.image+0xd022d0);
    if(!registry)return result;
    auto* lock=reinterpret_cast<volatile LONG*>(registry+8);
    if(InterlockedCompareExchange(lock,-1,0)!=0)return result;
    __try {
        const auto* table=*reinterpret_cast<const Entry* const*>(registry+0x10);
        const auto count=*reinterpret_cast<const unsigned short*>(registry+0x1a);
        for(unsigned i=0;table&&i<count;++i){
            auto* item=table[i].entity;
            if(!item||table[i].id!=*reinterpret_cast<const unsigned short*>(item+0x108)
                ||Pointer(item)!=api.image+0xaa85e0||Resolve(Pointer(item+0x118))!=gun)continue;
            if(ReadCandidate(item,player,gun,result)&&result.kind==Supply::Magazine)break;
        }
    }__finally{InterlockedExchange(lock,0);}
    return result;
}

static bool BeginMechanism(unsigned role,Hand& hand,const Hold& carried,const Sample& sample,BYTE* player,float scale){
    auto* gun=Resolve(carried.reference);
    const auto kind=static_cast<Loose>(carried.worldLoose);
    if(!gun||kind==Loose::None||!sample.controllerValid||IsCampaignWeaponGrant(gun,player))return false;
    const bool revolver=kind==Loose::Revolver;
    if(carried.worldAngle>=ManualReloadLoose::UsableAngle(revolver))return false;
    const auto world=Transform(gun);
    Affine inverse;
    if(!NativeVisualReplay::MountInverse(world.m,inverse.m))return false;
    const auto local=Product(inverse,sample.hand);
    if(!ManualReloadLoose::Near(revolver,local.m,carried.worldAngle,.075f*scale))return false;
    Affine inverseController;
    if(!NativeVisualReplay::MountInverse(sample.worldFromController.m,inverseController.m))return false;
    Hold next;
    next.fromHand=Product(inverseController,sample.hand);
    next.worldPolar=ManualReloadLoose::Polar(revolver,local.m);
    next.kind=Supply::WeaponMechanism;
    api.assign(&next.reference,gun);
    if(!next.reference)return false;
    next.player=player;next.hand=role;next.pose=sample.hand;
    hand.hold=next;
    QueueInteractionHaptic(role,GameplayHaptics::Interaction::Grip);
    return true;
}

static bool FollowMechanism(Hold& hold,Hold& carried,const Sample& sample){
    auto* gun=Resolve(hold.reference);
    if(!gun||carried.kind!=Supply::Weapon||Resolve(carried.reference)!=gun||!sample.controllerValid)return false;
    const auto kind=static_cast<Loose>(carried.worldLoose);
    if(kind==Loose::None)return false;
    const bool revolver=kind==Loose::Revolver;
    Affine inverse;
    if(!NativeVisualReplay::MountInverse(Transform(gun).m,inverse.m))return false;
    const auto local=Product(inverse,Product(sample.worldFromController,hold.fromHand));
    const float current=ManualReloadLoose::Polar(revolver,local.m);
    const float change=std::remainder(current-hold.worldPolar,6.28318530718f);
    if(std::isfinite(change)&&std::fabs(change)<1.f){
        const float limit=ManualReloadLoose::OpenAngle(revolver);
        carried.worldAngle=(std::max)(0.f,(std::min)(limit,carried.worldAngle+change));
    }
    hold.worldPolar=current;
    return true;
}

struct LoosePresentation {const BYTE* skin=nullptr;void* reference=nullptr;Loose kind=Loose::None;float angle=0;unsigned live=0;};
struct SkinPatch {
    const BYTE* skin=nullptr;
    void* reference=nullptr;
    BYTE* matrices=nullptr;
    bool owned[27]={};
    Affine original[27],written[27];
};
static SRWLOCK visualLock=SRWLOCK_INIT;
static std::atomic<bool> presenting{false};
static LoosePresentation presentation[2];
static SkinPatch patches[2];
static std::atomic<void*> releaseOwners[2]{};
static std::atomic<void*> releaseRequest{nullptr};

static BYTE* OwnedMatrices(const SkinPatch& patch){
    auto* gun=Resolve(patch.reference);
    if(!gun||LooseSkin(gun,LooseKind(gun))!=patch.skin)return nullptr;
    auto* current=const_cast<BYTE*>(Pointer(patch.skin+0x50));
    return current==patch.matrices?current:nullptr;
}

static void RestoreLocked(unsigned role){
    auto& patch=patches[role];
    if(!patch.reference)return;
    if(auto* matrices=OwnedMatrices(patch)){
        for(unsigned b=0;b<patch.skin[0x89];++b){
            auto* at=matrices+b*144+48;
            if(patch.owned[b]&&!memcmp(at,patch.written[b].m,48))memcpy(at,patch.original[b].m,48);
        }
    }
    api.assign(&patch.reference,nullptr);
    patch={};
}

static void PatchLocked(const LoosePresentation& draw,unsigned role){
    if(!draw.skin)return;
    const bool revolver=draw.kind==Loose::Revolver;
    auto* matrices=const_cast<BYTE*>(Pointer(draw.skin+0x50));
    if(!matrices)return;
    auto& patch=patches[role];
    if(patch.skin!=draw.skin||patch.reference!=draw.reference||patch.matrices!=matrices){
        RestoreLocked(role);
        api.assign(&patch.reference,Resolve(draw.reference));
        if(!patch.reference)return;
        patch.skin=draw.skin;patch.matrices=matrices;
    }
    Affine hinge;
    if(!ManualReloadLoose::Hinge(revolver,draw.angle,hinge.m))return;
    for(unsigned bone=0;bone<draw.skin[0x89];++bone){
        const bool moving=revolver?ManualReloadRevolver::Moving(bone):bone==24||(bone>=10&&bone<=17);
        if(!moving)continue;
        auto* matrix=reinterpret_cast<float*>(matrices+bone*144+48);
        auto& original=patch.original[bone];
        auto& written=patch.written[bone];
        if(!patch.owned[bone]||memcmp(matrix,written.m,48))memcpy(original.m,matrix,48);
        const unsigned slot=revolver?(bone>=14&&bone<=19?bone-14:~0u):bone==14?0u:bone==16?1u:~0u;
        if(slot<6&&!(draw.live&(1u<<slot)))memset(written.m,0,48);
        else if(ManualReloadVisual::Zero(original.m))written=original;
        else written=Product(hinge,original);
        patch.owned[bone]=true;
        memcpy(matrix,written.m,48);
    }
}

static bool RouteRelease(bool down,bool enabled){
    static bool previous=false,owns=false;
    if(!down){previous=owns=false;return false;}
    if(!previous){
        previous=true;
        auto* owner=enabled?releaseOwners[1].load(std::memory_order_acquire):nullptr;
        if(enabled&&!owner)owner=releaseOwners[0].load(std::memory_order_acquire);
        owns=owner!=nullptr;
        if(owns)releaseRequest.store(owner,std::memory_order_release);
    }
    return owns;
}

static void Publish(bool valid){
    LoosePresentation next[2];
    bool active=false;
    for(unsigned i=0;i<2;++i){
        const auto& hold=hands[i].hold;
        auto* gun=valid&&hold.kind==Supply::Weapon?Resolve(hold.reference):nullptr;
        const auto kind=static_cast<Loose>(hold.worldLoose);
        releaseOwners[i].store(gun&&(kind!=Loose::None||Pointer(gun)==api.image+0xa454a0)?hold.reference:nullptr,
            std::memory_order_release);
        if(gun&&hold.worldAngle>0){
            if(const auto* skin=LooseSkin(gun,kind)){
                next[i]={skin,hold.reference,kind,hold.worldAngle,hold.worldLive};
                active=true;
            }
        }
    }
    if(active||presenting.load(std::memory_order_relaxed)){
        AcquireSRWLockExclusive(&visualLock);
        presentation[0]=next[0];presentation[1]=next[1];
        for(unsigned i=0;i<2;++i){
            if(next[i].skin)PatchLocked(next[i],i);
            else RestoreLocked(i);
        }
        presenting.store(active,std::memory_order_release);
        ReleaseSRWLockExclusive(&visualLock);
    }
}

static void ApplySkin(BYTE* skin){
    if(!presenting.load(std::memory_order_acquire)||!skin||(skin[0x89]!=26&&skin[0x89]!=27))return;
    AcquireSRWLockExclusive(&visualLock);
    for(unsigned i=0;i<2;++i)
        if(presentation[i].skin==skin&&Pointer(skin+0x48)==presentation[i].reference
            &&patches[i].matrices==Pointer(skin+0x50)){PatchLocked(presentation[i],i);break;}
    ReleaseSRWLockExclusive(&visualLock);
}
}
