#pragma once
#include "EquipmentAttachment.h"
#include "BackpackJournal.h"

namespace EquipmentTransfer {
using namespace EquipmentLayout;
using EquipmentBody::Point;
using EquipmentAttachment::Context;

struct Destination {
    int index = -1;
    unsigned target = TargetCount;
    float pose[12] = {};
    const Point* fittedSlot = nullptr;
    explicit operator bool() const { return target != TargetCount; }
};

inline Point Translation(const float pose[12]) { return {pose[3],pose[7],pose[11]}; }
inline float DistanceSquared(Point a, Point b) {
    const float x=a.x-b.x,y=a.y-b.y,z=a.z-b.z;
    return x*x+y*y+z*z;
}

// The measured pack exterior has space for three rows of attachment points.
// Keep clearance between the actual mounts, including custom calibration.
constexpr float Footprint[] = {.085f,.125f,.075f,.085f,.052f,.075f,.058f,.058f,.070f,.084f};
constexpr Point Slots[] = {
    {-.27f,.00f,-.135f}, {-.09f,.00f,-.135f}, {.09f,.00f,-.135f}, {.27f,.00f,-.135f},
    {-.27f,-.18f,-.265f}, {-.09f,-.18f,-.265f}, {.09f,-.18f,-.265f}, {.27f,-.18f,-.265f},
    {-.27f,-.36f,-.215f}, {-.09f,-.36f,-.215f}, {.09f,-.36f,-.215f}, {.27f,-.36f,-.215f},
    RadioBackpackGeometry::Filter, RadioBackpackGeometry::Grenade,
    RadioBackpackGeometry::Sticky, RadioBackpackGeometry::Incendiary,
    RadioBackpackGeometry::Mask, RadioBackpackGeometry::Charger
};
constexpr unsigned FirstFittedSlot=12;
static_assert(sizeof(Footprint)/sizeof(*Footprint)==AmmoPouch, "One footprint per wearable item");

inline bool SlotFree(const Layout& layout, unsigned item, Point slot) {
    for (unsigned other=0;other<AmmoPouch;++other) {
        if (other==item||layout.targets[other]!=Backpack) continue;
        const auto at=EquipmentAttachment::PackSuspensionPoint(other,Translation(layout.backpackMounts[other]));
        // The reviewed mounts were tested together against the original meshes.
        if(EquipmentAttachment::StockPackPose(item,slot)&&EquipmentAttachment::StockPackPose(other,at))continue;
        const float clearance=Footprint[other]+Footprint[item]+.008f;
        if(DistanceSquared(at,slot)<clearance*clearance)return false;
    }
    return true;
}

// Diagnostics only: where Find stopped and the measured distances (metres).
struct FindTrace { int stage=0; float toBody=-1.f, toSource=-1.f, radius=0.f; };

inline Destination Find(const Layout& layout, unsigned item, const Context& context, Point hand,
    int retainedSlot=-1, bool journalOnPack=false, FindTrace* trace=nullptr)
{
    Destination result;
    if(trace)*trace=FindTrace{};
    if(!BackpackItem(item)||!context.body.valid||!EquipmentBody::Finite(hand)
        ||!EquipmentAttachment::Ready(context,Backpack,true))return result;
    const bool fromPack=layout.targets[item]==Backpack;
    float source[12];
    if(trace)trace->stage=1;
    if (!EquipmentAttachment::Pose(layout,item,context,Anchor(item),context.armsEnabled,source)) return result;
    if(trace)trace->stage=2;
    if(fromPack){
        float body[12];
        if(!EquipmentLayout::Pose(layout,item,context.body,Anchor(item),body))return result;
        // The hand at the body mount stores the item there wherever the pack
        // is, unless the hand is nearer the item's own pack mount (a pack
        // held at the hip keeps a press at its mount on the pack).
        const float radius=retainedSlot==0?.145f:.115f;
        const float toBody=DistanceSquared(hand,Translation(body));
        if(trace){trace->stage=3;trace->toBody=std::sqrt(toBody);
            trace->toSource=std::sqrt(DistanceSquared(hand,Translation(source)));trace->radius=radius;}
        if(toBody<=radius*radius&&toBody<DistanceSquared(hand,Translation(source))){
            result.index=0; result.target=Body;
            std::memcpy(result.pose,body,sizeof(body));
        }
        return result;
    }
    float inverse[12];
    if(!NativeVisualReplay::MountInverse(context.backpack,inverse))return result;
    const Point local={
        inverse[0]*hand.x+inverse[1]*hand.y+inverse[2]*hand.z+inverse[3],
        inverse[4]*hand.x+inverse[5]*hand.y+inverse[6]*hand.z+inverse[7],
        inverse[8]*hand.x+inverse[9]*hand.y+inverse[10]*hand.z+inverse[11]};
    // Keep the drop entirely on the outside of the pack and clear of the
    // original wearer mount. A front reach by itself is never a transfer.
    if(local.z>-.04f||local.z<-.47f)return result;
    float best=.135f*.135f;
    const auto* fixed=FittedBackpackPoint(item);
    const auto previous=Translation(layout.backpackMounts[item]);
    const bool alreadyFitted=!fixed&&DistanceSquared(previous,RadioBackpackGeometry::Unassigned)>.001f*.001f;
    constexpr unsigned slotCount=sizeof(Slots)/sizeof(*Slots);
    for(unsigned i=alreadyFitted?slotCount:0;i<slotCount+(alreadyFitted?1u:0u);++i){
        const auto slot=alreadyFitted?previous:EquipmentAttachment::PackSuspensionPoint(item,Slots[i]);
        const bool fitted=EquipmentAttachment::StockPackPose(item,slot)!=nullptr;
        if(fixed&&!fitted)continue;
        if(i>=FirstFittedSlot&&!fitted&&!alreadyFitted)continue;
        if(i<FirstFittedSlot&&fitted)continue;
        const float distance=DistanceSquared(local,slot);
        const bool keep=int(i)==retainedSlot&&distance<=.16f*.16f;
        if((!keep&&distance>=best)||!SlotFree(layout,item,slot)
            ||(journalOnPack&&!fitted&&BackpackJournal::BlocksSlot(slot,Footprint[item])))continue;
        float mount[12],tracking[12];
        EquipmentAttachment::PackLocalPose(item,layout.backpackMounts[item],slot,mount);
        NativeVisualReplay::MountMultiply(context.backpack,mount,tracking);
        // The mask can be returned while the pack is held beside the hip.
        // Resolve overlapping mounts by the hand's distance to the actual
        // pack suspension point and the current body mount.
        if(item==Mask){
            if(DistanceSquared(hand,Translation(source))<=distance)continue;
        }else if(DistanceSquared(Translation(source),Translation(tracking))<=.20f*.20f)continue;
        std::memcpy(result.pose,tracking,sizeof(tracking));
        result.index=int(i); result.target=Backpack; result.fittedSlot=fitted?&Slots[i]:nullptr; best=distance;
        if(keep)break;
    }
    return result;
}

inline bool Place(Layout& layout,unsigned item,const Context& context,const Destination& destination){
    if(!destination.fittedSlot)
        return EquipmentAttachment::Place(layout,item,destination.target,context,destination.pose);
    if(!EquipmentAttachment::Ready(context,Backpack,true))return false;
    const auto slot=*destination.fittedSlot;
    auto& stored=layout.backpackMounts[item];
    stored[3]=slot.x;stored[7]=slot.y;stored[11]=slot.z;
    layout.targets[item]=Backpack;
    return true;
}

class Release {
    int item_=-1, slot_=-1;
    unsigned target_=TargetCount, role_=2, device_=~0u;
    unsigned long long epoch_=0, since_=0;
    bool held_=false;
public:
    void Reset(){*this={};}
    int RetainedSlot(int item,unsigned role,unsigned device,unsigned long long epoch) const {
        return item_==item&&role_==role&&device_==device&&epoch_==epoch?slot_:-1;
    }
    bool Update(int item,unsigned role,unsigned device,unsigned long long epoch,
        bool down,const Destination& destination,unsigned long long now,bool& entered){
        entered=false;
        const bool same=RetainedSlot(item,role,device,epoch)==destination.index
            &&target_==destination.target;
        if(!down){
            const bool commit=held_&&destination&&same&&now-since_>=40;
            Reset();
            return commit;
        }
        held_=true;
        item_=item;role_=role;device_=device;epoch_=epoch;
        if(!same){slot_=destination.index;target_=destination.target;since_=now;entered=bool(destination);}
        return false;
    }
};
}
