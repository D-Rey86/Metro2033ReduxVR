#pragma once
#include <cstdint>
#include <algorithm>
#include "ManualReloadNativeProfile.h"

// Interaction and transaction state only. Engine pointers are opaque identity
// tokens here; only the qualified native HUD adapter may dereference them.
namespace ManualReload {
// Loose rounds snap when their tip comes within this distance of the port in
// the weapon's unscaled space. The cartridge still has to face the chamber.
constexpr float LooseRoundSeatRadius = .075f;
constexpr float LooseRoundSeatRadiusSquared = LooseRoundSeatRadius * LooseRoundSeatRadius;

struct Owner {
    std::uintptr_t player=0,equipment=0,weapon=0,configuration=0,inventoryReference=0;
    std::uint64_t epoch=0;
    std::uint64_t viewGeneration=0;
    std::uint64_t lifetime=0;
    unsigned recenter=0;
    bool Valid()const{return player&&equipment&&weapon&&configuration&&inventoryReference&&epoch;}
    bool operator==(const Owner& b)const{return player==b.player&&equipment==b.equipment
        &&weapon==b.weapon&&configuration==b.configuration&&inventoryReference==b.inventoryReference
        &&epoch==b.epoch&&viewGeneration==b.viewGeneration&&lifetime==b.lifetime&&recenter==b.recenter;}
    bool operator!=(const Owner& b)const{return !(*this==b);}
};
struct Stock {
    std::uintptr_t item=0;
    unsigned reserve=0;
};
struct Ammo {
    std::uintptr_t stock=0;
    unsigned magazine=0,chamber=0,reserve=0,capacity=0,type=0;
    bool cycleWhenEmpty=true;
    bool fuel=false;
    bool selectable=false;
    bool unlimited=false;
    Stock alternate;
    Stock StockFor(unsigned requested)const{
        if(requested==type)return {stock,reserve};
        return selectable&&requested==(type==0?3u:0u)?alternate:Stock{};
    }
    bool ReturnedStock(const Ammo& before)const{
        const auto returned=StockFor(before.type);
        return returned.reserve==before.Total()&&(returned.item==before.stock||(!returned.item&&!before.Total()));
    }
    bool Valid()const{return stock&&capacity&&(fuel?(capacity==200&&!cycleWhenEmpty&&!chamber&&!type):capacity<=128)&&magazine<=capacity&&chamber<=1
        &&(unlimited?(!fuel&&!selectable&&reserve==capacity):reserve<=0x7fffffffu)&&(type==0||type==3);}
    bool SamePool(const Ammo& b)const{return stock==b.stock&&type==b.type&&capacity==b.capacity&&cycleWhenEmpty==b.cycleWhenEmpty&&fuel==b.fuel&&unlimited==b.unlimited;}
    std::uint64_t Total()const{return std::uint64_t(magazine)+chamber+reserve;}
    bool TransferPreservedSupply(const Ammo& after)const{
        return SamePool(after)&&(unlimited?reserve==after.reserve:Total()==after.Total());
    }
};
enum class Phase { Ready, Extracting, AwaitUnload, Held, Empty, Inserting, NeedsCycle, AwaitLoad };
enum class Action { None, Unload, Load };
struct Unit {
    std::uintptr_t stock=0;
    unsigned amount=0,type=0;
    bool fresh=false;
};
struct Command {
    Owner owner;
    std::uint64_t sequence=0;
    Action action=Action::None;
    unsigned amount=0;
    Ammo expected;
    Unit unit;
    bool Valid()const{return owner.Valid()&&sequence&&action!=Action::None&&expected.Valid();}
};
struct Ack {
    Owner owner;
    std::uint64_t sequence=0;
    bool issued=false,verified=false;
    Ammo before,after;
};
class Session {
    Owner owner_;
    Ammo ammo_;
    Phase phase_=Phase::Ready;
    Unit unit_;
    Command pending_;
    std::uint64_t sequence_=0;
    bool bound_=false,handHeld_=false;
    void Queue(Action action,unsigned amount){
        pending_=Command{};pending_.owner=owner_;pending_.sequence=++sequence_;
        if(!pending_.sequence)pending_.sequence=++sequence_;
        pending_.action=action;pending_.amount=amount;pending_.expected=ammo_;
        pending_.unit=unit_;
    }
    bool Stable(const Owner& owner,const Ammo& ammo)const{
        return bound_&&owner==owner_&&ammo.Valid()&&ammo_.SamePool(ammo);
    }
public:
    Phase State()const{return phase_;}
    const Owner& Identity()const{return owner_;}
    const Ammo& NativeAmmo()const{return ammo_;}
    const Unit& Carried()const{return unit_;}
    bool SeatedRounds(unsigned& type)const{
        if((phase_!=Phase::NeedsCycle&&phase_!=Phase::AwaitLoad)||!unit_.amount)return false;
        type=unit_.type;
        return true;
    }
    const Command& Pending()const{return pending_;}
    bool Bound()const{return bound_;}
    bool HandHeld()const{return handHeld_;}
    bool MagazineAttached()const{return phase_==Phase::Ready||phase_==Phase::Extracting
        ||phase_==Phase::NeedsCycle||phase_==Phase::AwaitLoad;}
    bool Busy()const{return phase_!=Phase::Ready;}
    bool BlocksFire()const{
        return Busy()&&!((phase_==Phase::Held||phase_==Phase::Empty)&&ammo_.chamber!=0);
    }
    void Abort(){
        // Native unload already returned rounds to stock. Cleanup never credits
        // a second refund, issues a compensating fill, or replays a command.
        phase_=Phase::Ready;unit_=Unit{};pending_=Command{};handHeld_=false;
    }
    void Invalidate(){Abort();owner_=Owner{};ammo_=Ammo{};bound_=false;}
    bool Observe(const Owner& owner,const Ammo& ammo){
        if(!owner.Valid()||!ammo.Valid()){Invalidate();return false;}
        if(!bound_||owner!=owner_||!ammo_.SamePool(ammo)){
            Abort();owner_=owner;ammo_=ammo;bound_=true;return true;
        }
        // A transfer awaiting acknowledgement owns its before/after boundary.
        // Polling an intermediate native store cannot complete that command.
        if(pending_.Valid())return true;
        ammo_=ammo;
        if(phase_!=Phase::Ready&&unit_.stock){
            const auto stock=ammo_.StockFor(unit_.type);
            unit_.amount=stock.item==unit_.stock?(std::min)(unit_.amount,stock.reserve):0;
            if(!unit_.amount&&unit_.fresh){phase_=Phase::Empty;unit_=Unit{};handHeld_=false;}
        }
        return true;
    }
    bool BeginExtraction(bool triggerDown){
        if(!bound_||phase_!=Phase::Ready||triggerDown)return false;
        phase_=Phase::Extracting;handHeld_=true;return true;
    }
    void CancelExtraction(){if(phase_==Phase::Extracting)Abort();}
    bool FinishExtraction(){
        if(phase_!=Phase::Extracting||pending_.Valid())return false;
        Queue(Action::Unload,0);phase_=Phase::AwaitUnload;return true;
    }
    bool PickUpFresh(unsigned type){
        const auto stock=ammo_.StockFor(type);
        if(!bound_||phase_!=Phase::Empty||!stock.item||!stock.reserve||pending_.Valid())return false;
        unit_.stock=stock.item;unit_.type=type;unit_.amount=(std::min)(ammo_.capacity,stock.reserve);
        unit_.fresh=true;handHeld_=true;phase_=Phase::Held;return true;
    }
    bool PickUpFresh(){return PickUpFresh(ammo_.type);}
    bool AdoptHeld(const Owner& owner,const Ammo& ammo,const Unit& unit){
        // A physical magazine outlives the selected gun. Its rounds were
        // already returned to reserve; rebinding never refunds or fills ammo.
        const auto stock=ammo.StockFor(unit.type);
        if(!Stable(owner,ammo)||pending_.Valid()||ammo.magazine||!unit.stock
            ||unit.stock!=stock.item||(unit.type!=ammo.type&&!stock.reserve))return false;
        unit_=unit;unit_.amount=(std::min)(unit_.amount,stock.reserve);
        ammo_=ammo;phase_=Phase::Held;handHeld_=true;return true;
    }
    bool RestoreEmptyMagazine(){if(!bound_||phase_!=Phase::Ready||pending_.Valid()||ammo_.magazine)return false;phase_=Phase::Empty;return true;}
    bool RestoreSeated(const Owner& owner,const Ammo& ammo,const Unit& unit){
        if(phase_!=Phase::Ready||!AdoptHeld(owner,ammo,unit))return false;
        phase_=Phase::Inserting;return FinishInsertion();
    }
    bool BeginInsertion(){
        if(phase_!=Phase::Held||!handHeld_||pending_.Valid())return false;
        phase_=Phase::Inserting;return true;
    }
    bool WithdrawInsertion(){
        if(phase_!=Phase::Inserting)return false;phase_=Phase::Held;return true;
    }
    bool FinishInsertion(){
        if(phase_!=Phase::Inserting||pending_.Valid())return false;
        handHeld_=false;
        if(!unit_.amount){phase_=Phase::Ready;unit_=Unit{};return true;}
        if((!ammo_.chamber||unit_.type!=ammo_.type)&&ammo_.cycleWhenEmpty){phase_=Phase::NeedsCycle;return true;}
        Queue(Action::Load,unit_.amount);phase_=Phase::AwaitLoad;return true;
    }
    bool FinishCycle(){
        if(phase_!=Phase::NeedsCycle||pending_.Valid()||!unit_.amount)return false;
        Queue(Action::Load,unit_.amount);phase_=Phase::AwaitLoad;return true;
    }
    bool Stow(){
        if(phase_!=Phase::Held&&phase_!=Phase::Inserting)return false;
        unit_=Unit{};phase_=Phase::Empty;handHeld_=false;return true;
    }
    bool Acknowledge(const Ack& ack){
        if(!pending_.Valid()||ack.owner!=pending_.owner||ack.sequence!=pending_.sequence)return false;
        const auto command=pending_;pending_=Command{};
        if(!ack.issued||!ack.verified||!Stable(ack.owner,ack.before)||!ack.after.Valid()){
            Abort();return false;
        }
        const auto before=ack.before,after=ack.after;
        if(command.action==Action::Load&&command.unit.type!=before.type){
            const auto incoming=before.StockFor(command.unit.type);
            const auto loaded=after.magazine+after.chamber;
            if(before.magazine||after.type!=command.unit.type||after.stock!=command.unit.stock
                ||incoming.item!=after.stock||!after.ReturnedStock(before)
                ||!loaded||loaded>command.amount||after.Total()!=incoming.reserve){Abort();return false;}
            ammo_=after;Abort();return true;
        }
        if(!before.TransferPreservedSupply(after)){Abort();return false;}
        ammo_=after;
        if(command.action==Action::Unload){
            if(after.magazine||after.chamber!=before.chamber
                ||(!before.unlimited&&std::uint64_t(after.reserve)!=std::uint64_t(before.reserve)+before.magazine)){Abort();return false;}
            unit_.stock=after.stock;unit_.type=after.type;unit_.amount=before.magazine;
            unit_.fresh=false;phase_=Phase::Held;return true;
        }
        const auto loadedBefore=before.magazine+before.chamber,loadedAfter=after.magazine+after.chamber;
        if(loadedAfter<loadedBefore||loadedAfter-loadedBefore>command.amount
            ||(before.unlimited?loadedAfter==loadedBefore:
                (before.reserve<after.reserve||before.reserve-after.reserve!=loadedAfter-loadedBefore))){Abort();return false;}
        phase_=Phase::Ready;unit_=Unit{};handHeld_=false;return true;
    }
};

// Caller holds the runtime's short state lock. A copied command may be seen by
// multiple HUD visits, but only the matching owner may claim it once.
struct Mailbox {
    Command command;
    std::uint64_t claimed=0;
    void Publish(const Command& value){command=value;}
    void Clear(){command=Command{};}
    bool Claim(const Owner& current,Command& out){
        if(!command.Valid()||current!=command.owner||claimed==command.sequence)return false;
        claimed=command.sequence;out=command;return true;
    }
};
}
