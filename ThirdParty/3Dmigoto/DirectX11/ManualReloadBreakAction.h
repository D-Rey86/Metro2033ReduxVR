#pragma once
#include "ManualReload.h"
#include "NativeVisualMount.h"
#include <cmath>
#include <algorithm>

// Duplet's native per-side contract. Present cases and live ammunition are
// different: BF0/1 describe presence; BF4/5 describe spent cases. Opening and
// dropping a fresh shell never credit reserve. Only the owned native adapter
// debits a shell when its matching command is acknowledged.
namespace ManualReloadBreakAction {
using ManualReload::Owner;
// Native 2F39A0 canonical live-barrel order for the four-barrel attachment.
inline unsigned QuadLive(unsigned rounds){
    static constexpr unsigned masks[]={0,2,10,11,15};return rounds<=4?masks[rounds]:0;
}
inline unsigned QuadShells(unsigned live){return (live&1u)|((live&4u)>>1)|((live&2u)<<1)|(live&8u);}
struct Ammo {
    std::uintptr_t stock=0;
    unsigned rounds=0,reserve=0,capacity=0,present=0,spent=0;
    bool unlimited=false;
    unsigned Mask()const{return capacity==2?3u:capacity==4?15u:capacity==6?63u:0u;}
    unsigned Live()const{return present&~spent&Mask();}
    bool Valid()const{
        unsigned count=0;for(auto bits=Live();bits;bits&=bits-1)++count;
        return stock&&Mask()&&(unlimited?capacity==6&&reserve==capacity:reserve<=0x7fffffffu)
            &&!(present&~Mask())&&!(spent&~Mask())&&rounds==count;
    }
    bool SamePool(const Ammo& b)const{return stock==b.stock&&capacity==b.capacity&&unlimited==b.unlimited;}
    bool operator==(const Ammo& b)const{return SamePool(b)&&rounds==b.rounds&&reserve==b.reserve&&present==b.present&&spent==b.spent;}
    std::uint64_t Total()const{return std::uint64_t(rounds)+reserve;}
};
struct Command {
    Owner owner;
    Ammo expected;
    std::uint64_t sequence=0;
    unsigned side=~0u;
    unsigned amount=1;
    bool Valid()const{return owner.Valid()&&expected.Valid()&&sequence&&side<expected.capacity
        &&(expected.capacity!=4||(side==(expected.rounds<2?1u:0u)&&amount&&amount<=2-expected.rounds%2
            &&amount<=expected.reserve&&amount<=4-expected.rounds&&expected.Live()==QuadLive(expected.rounds)));}
};
struct Ack {
    Owner owner;
    Ammo before,after;
    std::uint64_t sequence=0;
    bool issued=false;
};
class Session {
    Owner owner_;
    Ammo ammo_;
    Command pending_;
    std::uint64_t sequence_=0;
    unsigned ejected_=0;
    unsigned heldAmount_=0,heldShells_=0;
    bool bundle_=false,seatArmed_=true;
    bool bound_=false,open_=false,held_=false;
public:
    const Owner& Identity()const{return owner_;}
    const Ammo& NativeAmmo()const{return ammo_;}
    const Command& Pending()const{return pending_;}
    bool Bound()const{return bound_;}
    bool Open()const{return open_;}
    bool Held()const{return held_;}
    unsigned HeldAmount()const{return held_?heldAmount_:0;}
    unsigned HeldShells()const{return held_?heldShells_:0;}
    bool Bundle()const{return held_&&bundle_;}
    bool SeatArmed()const{return seatArmed_;}
    void LeaveSeatRegion(){if(held_&&!pending_.Valid())seatArmed_=true;}
    bool BlocksFire()const{return open_||pending_.Valid();}
    unsigned Ejected()const{return ejected_&~ammo_.Live();}
    void Abort(){pending_={};held_=false;open_=false;ejected_=0;heldAmount_=heldShells_=0;bundle_=false;seatArmed_=true;}
    void Invalidate(){Abort();bound_=false;owner_={};ammo_={};}
    bool Observe(const Owner& owner,const Ammo& ammo){
        if(!owner.Valid()||!ammo.Valid()){Invalidate();return false;}
        if(!bound_||owner!=owner_||!ammo_.SamePool(ammo)){Abort();owner_=owner;ammo_=ammo;bound_=true;return true;}
        if(pending_.Valid())return true;
        // Native input/type changes release physical ownership. Ordinary reserve
        // pickups are allowed and never add another held shell.
        if(ammo.rounds!=ammo_.rounds||ammo.present!=ammo_.present||ammo.spent!=ammo_.spent)Abort();
        ammo_=ammo;
        if(!ammo.reserve)held_=false;
        return true;
    }
    bool SetOpen(bool value){
        if(!bound_||pending_.Valid()||held_)return false;
        open_=value;
        if(value)ejected_|=ammo_.spent;
        return true;
    }
    bool PickUp(){
        if(!bound_||!open_||held_||pending_.Valid()||!ammo_.reserve||ammo_.rounds==ammo_.capacity)return false;
        if(ammo_.capacity==4&&ammo_.Live()!=QuadLive(ammo_.rounds))return false;
        held_=true;heldAmount_=1;heldShells_=1;bundle_=false;seatArmed_=true;
        if(ammo_.capacity==4)
            heldShells_=QuadShells(QuadLive(ammo_.rounds+1)&~ammo_.Live());
        return true;
    }
    bool Drop(){if(!held_||pending_.Valid())return false;held_=false;heldAmount_=heldShells_=0;bundle_=false;return true;}
    bool Seat(unsigned side){
        if(!bound_||!open_||!held_||pending_.Valid()||side>=ammo_.capacity||!ammo_.reserve
            ||(ammo_.capacity!=4&&(ammo_.Live()&(1u<<side))))return false;
        if(ammo_.capacity==4&&(!seatArmed_||side!=(ammo_.rounds<2?1u:0u)||ammo_.Live()!=QuadLive(ammo_.rounds)))return false;
        pending_.owner=owner_;pending_.expected=ammo_;pending_.side=side;pending_.sequence=++sequence_;
        pending_.amount=ammo_.capacity==4?(std::min)((std::min)(heldAmount_,ammo_.reserve),2-ammo_.rounds%2):1;
        if(!pending_.sequence)pending_.sequence=++sequence_;
        return true;
    }
    bool Acknowledge(const Ack& ack){
        if(!pending_.Valid()||ack.owner!=pending_.owner||ack.sequence!=pending_.sequence)return false;
        const auto command=pending_;pending_={};
        const unsigned bit=1u<<command.side,other=command.expected.Mask()^bit;
        const bool common=ack.issued&&ack.before.Valid()&&ack.after.Valid()
            &&ack.before==command.expected&&ack.before.SamePool(ack.after)
            &&ack.after.rounds==ack.before.rounds+command.amount
            &&(ack.before.unlimited?ack.after.reserve==ack.before.reserve:
                ack.before.reserve==ack.after.reserve+command.amount);
        const bool quad=command.expected.capacity==4;
        const bool accepted=common&&(quad?ack.after.Live()==QuadLive(ack.after.rounds)&&!ack.after.spent:
            bool(ack.after.present&bit)&&!(ack.after.spent&bit)&&(ack.before.Live()&other)==(ack.after.Live()&other));
        if(!accepted){Abort();return false;}
        if(quad){
            heldAmount_-=command.amount;heldShells_&=~QuadShells(ack.after.Live()&~ack.before.Live());
            ammo_=ack.after;held_=heldAmount_!=0;seatArmed_=false;ejected_&=~ack.after.Live();return true;
        }
        ammo_=ack.after;held_=false;ejected_&=~bit;return true;
    }
};

// Fixed hinge fitted to 468 native partial/empty samples. The maximum measured
// translational residual is .000000395 model units; no controller-dependent
// mount, reload-animation root motion or guessed pivot is accumulated here.
constexpr float PivotY=.03599985f,PivotZ=.11615962f;
inline bool Hinge(float angle,float out[12]){
    if(!out||!std::isfinite(angle))return false;
    const float c=std::cos(angle),s=std::sin(angle);
    const float matrix[]={1,0,0,0,0,c,-s,PivotY-c*PivotY+s*PivotZ,0,s,c,PivotZ-s*PivotY-c*PivotZ};
    std::memcpy(out,matrix,sizeof(matrix));return true;
}
}
