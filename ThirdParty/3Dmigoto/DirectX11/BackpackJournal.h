#pragma once
#include "BackpackCarry.h"
#include <algorithm>

namespace BackpackJournal {
constexpr unsigned VertexCount = 1281;
constexpr unsigned IndexCount = 2940;
// The folded native journal measures .296 x .227 x .023 m.
constexpr auto Center=RadioBackpackGeometry::Journal;
constexpr EquipmentBody::Point HalfSize{.148f, .114f, .012f};
constexpr float PitchCos=.882947593f, PitchSin=.469471563f;

inline void Mount(const float pack[12], float out[12])
{
    const float local[12] = {1,0,0,Center.x, 0,1,0,Center.y, 0,0,1,Center.z};
    NativeVisualReplay::MountMultiply(pack, local, out);
}

inline EquipmentBody::Point PackPoint(const float inversePack[12], const float hand[12])
{
    float local[3];
    for (unsigned row = 0; row < 3; ++row) {
        const float* m = inversePack + row*4;
        local[row] = m[0]*hand[3] + m[1]*hand[7] + m[2]*hand[11] + m[3];
    }
    return {local[0],local[1],local[2]};
}

inline EquipmentBody::Point PageDistance(EquipmentBody::Point local)
{
    const float dy=local.y-Center.y,dz=local.z-Center.z;
    return {std::fabs(local.x-Center.x)-HalfSize.x,
        std::fabs(PitchCos*dy+PitchSin*dz)-HalfSize.y,
        std::fabs(-PitchSin*dy+PitchCos*dz)-HalfSize.z};
}

inline float SurfaceDistance(EquipmentBody::Point d)
{
    const float x=(std::max)(0.f,d.x), y=(std::max)(0.f,d.y), z=(std::max)(0.f,d.z);
    return std::sqrt(x*x+y*y+z*z)+(std::min)(0.f,(std::max)(d.x,(std::max)(d.y,d.z)));
}

inline float CylinderDistance(float radius, float axis)
{
    const float x=(std::max)(0.f,radius),y=(std::max)(0.f,axis);
    return std::sqrt(x*x+y*y)+(std::min)(0.f,(std::max)(radius,axis));
}

inline float FilterDistance(EquipmentBody::Point local)
{
    const auto& m=RadioBackpackGeometry::FilterPose;
    const auto center=RadioBackpackGeometry::Filter;
    const EquipmentBody::Point d{local.x-center.x,local.y-center.y,local.z-center.z};
    const float x=m[0]*d.x+m[4]*d.y+m[8]*d.z;
    const float y=m[1]*d.x+m[5]*d.y+m[9]*d.z;
    const float z=m[2]*d.x+m[6]*d.y+m[10]*d.z;
    const float radius=std::sqrt(x*x+y*y);
    // The canister's full-width rim ends before the central threaded neck.
    // Measure against the body plus neck, independent of the padded grab box.
    const float cap=(std::max)(-.022f-z,z-.049f);
    const float distance=CylinderDistance(radius-RadioBackpackGeometry::FilterRadius,cap);
    const float neckCap=std::fabs(z)-RadioBackpackGeometry::FilterHalfDepth;
    const float neck=CylinderDistance(radius-.0278f,neckCap);
    return (std::min)(distance,neck);
}

inline bool OnFilterBeforePage(const float inversePack[12], const float palm[12])
{
    if (!NativeVisualReplay::MountFinite(palm,12)) return true;
    const auto local=PackPoint(inversePack,palm);
    return FilterDistance(local)<=SurfaceDistance(PageDistance(local));
}

inline bool DirectFilterContact(const float inversePack[12], const float palm[12])
{
    if (!NativeVisualReplay::MountFinite(palm,12)) return false;
    const auto local=PackPoint(inversePack,palm);
    const float filter=FilterDistance(local);
    // A 15 mm contact band accommodates the closing fingers around the rim.
    return filter<=.015f && filter<=SurfaceDistance(PageDistance(local));
}

inline bool Touch(const float inversePack[12], const float hand[12], bool pageOnly = false)
{
    if (!NativeVisualReplay::MountFinite(hand, 12)) return false;
    constexpr float reach = .075f;
    const auto distance=PageDistance(PackPoint(inversePack,hand));
    if (pageOnly)
        return distance.x<=0 && distance.y<=0 && distance.z<=reach;
    return SurfaceDistance(distance)<=reach;
}

inline bool BlocksSlot(EquipmentBody::Point slot, float radius)
{
    const float x = (std::max)(0.f, std::fabs(slot.x-Center.x)-HalfSize.x);
    const float y = (std::max)(0.f, std::fabs(slot.y-Center.y)-PitchCos*HalfSize.y-PitchSin*HalfSize.z);
    return x*x+y*y < radius*radius;
}

class Hold {
    NativeVisualReplay::ControllerAttachment attachment_;
    unsigned device_ = GripInteract::NoDevice;
    unsigned long long epoch_ = 0;
    int owner_ = -1;
    bool armed_[2] = {};

public:
    int Owner() const { return owner_; }
    bool WantsPress(unsigned role) const { return owner_ < 0 && armed_[role]; }
    void Reset() { *this = {}; }
    bool Pose(const float palm[12], unsigned long long epoch, float out[12]) const
    {
        return owner_ >= 0 && attachment_.Pose(palm, epoch, out);
    }

    bool Update(unsigned long long epoch, const BackpackCarry::Sample& pack,
        const BackpackCarry::Hand (&hands)[2], bool canGrab)
    {
        if (owner_ >= 0) {
            const auto& hand = hands[owner_];
            if (!epoch || epoch != epoch_ || hand.device != device_ || !hand.pose || !hand.down) Reset();
            return false;
        }
        float inverse[12];
        const bool reachable = canGrab && epoch && pack.owner >= 0
            && NativeVisualReplay::MountInverse(pack.pose.m, inverse);
        for (int role = 0; role < 2; ++role) {
            const auto& hand = hands[role];
            const bool eligible = reachable && !(pack.consumed & (1u<<role)) && hand.empty
                && hand.device != GripInteract::NoDevice;
            const bool pressed = hand.down && armed_[role];
            armed_[role] = eligible && !hand.down;
            if (!eligible || !pressed || !hand.palm
                || !(Touch(inverse, hand.palm) || Touch(inverse, hand.pose, true))) continue;
            float journal[12];
            Mount(pack.pose.m, journal);
            if (!attachment_.Begin(hand.palm, journal, epoch)) continue;
            owner_ = role;
            device_ = hand.device;
            epoch_ = epoch;
            return true;
        }
        return false;
    }
};
}
