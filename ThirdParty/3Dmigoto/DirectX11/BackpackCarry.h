#pragma once
#include <algorithm>
#include "GripInteract.h"
#include "ManualReloadShoulder.h"
#include "NativeVisualMount.h"
#include "RadioBackpackGeometry.h"
#include "RigidTwoHandCarry.h"
#include "WorldContact.h"

namespace BackpackCarry {
using EquipmentBody::Frame;
using EquipmentBody::Point;
using WorldContact::Affine;

constexpr unsigned VertexCount = 4140;
constexpr unsigned IndexCount = 15834;
// The pocket shell faces negative Z in the native pack chart.
constexpr Point Dock{0, -.24f, -.15f};
constexpr Point Placement{0, -.24f, .62f};
constexpr auto TopGrip=RadioBackpackGeometry::TopGrip;
constexpr float HalfDepth=.139f;
constexpr float PresentDepth = .26f; // Just in front of the docked side reach.
constexpr unsigned ReturnMs = 300;

inline bool HandleReach(Point hand, int side, bool supportHand)
{
    if (!EquipmentBody::Finite(hand)) return false;
    if (ManualReloadShoulder::UseWaistPouch && supportHand
        && ManualReloadShoulder::ContainsLocal(hand, side)) return true;
    const bool top = std::fabs(hand.x) <= .105f && hand.y >= -.275f && hand.y <= -.055f
        && hand.z >= -.40f && hand.z <= -.21f;
    // An exterior shoulder strap extends forward of the shoulder. Keep it
    // outside the face-removal sphere and the existing reload/holster capsules.
    const float sameSide = hand.x * side;
    const bool strap = sameSide >= .285f && sameSide <= .46f && hand.y >= -.13f && hand.y <= .10f
        && hand.z >= .035f && hand.z <= .25f
        && hand.x*hand.x + hand.y*hand.y + hand.z*hand.z > .335f*.335f;
    if (!top && !strap) return false;
    const WeaponHolster::Shoulder shoulder;
    hand.x = std::fabs(hand.x);
    return !shoulder.Contains(hand, shoulder.radius);
}

struct Hand {
    const float *pose = nullptr;
    unsigned device = GripInteract::NoDevice;
    bool down = false, empty = false;
    int side = 1;
    const float *palm = nullptr;
    bool deferClaim = false;
};

struct Sample {
    Affine pose{};
    unsigned consumed = 0, entered = 0;
    int owner = -1;
    bool visible = false;
    WorldContact::Vec grips[2]{};
    bool twoHanded = false;
};

class Carry {
    NativeVisualReplay::ControllerAttachment wrist_;
    Affine last_{};
    Affine releaseFrom_{};
    RigidTwoHandCarry::GripPair pair_;
    WeaponHolster::EntryFeedback feedback_[2];
    unsigned long long epoch_ = 0, releaseTime_ = 0, trackingLostAt_ = 0;
    unsigned devices_[2] = {GripInteract::NoDevice, GripInteract::NoDevice};
    int owner_ = -1, returnSide_ = 1;
    bool armed_[2] = {};
    bool returning_ = false, presented_ = false;

    static const float* Palm(const Hand& hand) { return hand.palm ? hand.palm : hand.pose; }

    static Point Position(const float* pose) { return {pose[3], pose[7], pose[11]}; }

    static bool PresentationPose(const Frame& frame, Point grip, Point handle, Affine& pose)
    {
        const Point local = frame.ToLocal(grip);
        // Let the pack hang upright from the palm. In front, turn the
        // pocket side toward the player. Limit the turn by the pack's
        // depth near the body so it cannot flip as it clears a shoulder.
        const float forward = (std::max)(local.z, HalfDepth);
        const float length = std::hypot(local.x, forward);
        const Frame held{grip, (frame.rightX*forward-frame.rightZ*local.x)/length,
            (frame.rightZ*forward+frame.rightX*local.x)/length, frame.epoch, true};
        return held.ItemTransform({-handle.x, -handle.y, -handle.z}, pose.m);
    }

    bool UpdateHeldPose(const Frame& frame, const Hand& hand, unsigned role)
    {
        const auto* palm = Palm(hand);
        if (presented_) return wrist_.Pose(palm, epoch_, last_.m);
        if (!NativeVisualReplay::MountFinite(palm, 12)) return false;
        const Point grip = Position(palm);
        // The objective is on the right page. Hold the existing handle farther
        // to that side so the right support sleeve clears the page.
        const auto handle = role == 0 && hand.side > 0 ? RadioBackpackGeometry::RightSupportGrip : TopGrip;
        if (!PresentationPose(frame, grip, handle, last_)) return false;
        if (frame.ToLocal(grip).z >= PresentDepth) presented_ = wrist_.Begin(palm, last_.m, epoch_);
        return true;
    }

public:
    static bool AtShell(const Affine& pose, const float* hand, float radius=.08f)
    {
        if (!NativeVisualReplay::MountFinite(hand, 12)) return false;
        const auto p = Position(hand);
        // Full envelope of the packed Miller mesh, measured in the model chart.
        const auto& m = pose.m;
        const float x=p.x-m[3], y=p.y-m[7], z=p.z-m[11];
        const float u=x*m[0]+y*m[4]+z*m[8],v=x*m[1]+y*m[5]+z*m[9],w=x*m[2]+y*m[6]+z*m[10];
        const float side=u-(std::min)(.29040527f,(std::max)(u,-.29077148f));
        const float up=v-(std::min)(.11206055f,(std::max)(v,-.47863770f));
        const float depth=w-(std::min)(.02343750f,(std::max)(w,-.41638184f));
        return side*side+up*up+depth*depth<=radius*radius;
    }

private:
    void UpdateSecondGrip(unsigned role, const Hand& hand, Sample& sample,
        unsigned long long now, bool primaryValid)
    {
        const auto palm = Palm(hand);
        if (devices_[role] != GripInteract::NoDevice) {
            if (!hand.down || hand.device != devices_[role] || !NativeVisualReplay::MountFinite(palm,12))
                devices_[role] = GripInteract::NoDevice;
            return;
        }
        const bool available = primaryValid && hand.empty && hand.device != GripInteract::NoDevice
            && hand.device != devices_[1-role];
        const bool within = available && (AtShell(last_,palm)
            || (palm!=hand.pose&&AtShell(last_,hand.pose)));
        if (feedback_[role].Update(within,static_cast<std::uint32_t>(now))) sample.entered |= 1u << role;
        if (hand.down && armed_[role] && within) {
            if(hand.deferClaim)return;
            devices_[role] = hand.device;
        }
        armed_[role] = available && !hand.down;
    }

    Affine ReturnPose(const Frame& frame, Affine dock, float t) const
    {
        // The body chart reverses Z in tracking space. Restore the handedness
        // for rotation interpolation and apply it again to the result.
        Affine start = releaseFrom_;
        for (unsigned i : {2u, 6u, 10u}) { start.m[i] = -start.m[i]; dock.m[i] = -dock.m[i]; }
        Affine result = WorldContact::Interpolate(start, dock, t);
        for (unsigned i : {2u, 6u, 10u}) result.m[i] = -result.m[i];
        auto local = frame.ToLocal({result.m[3], result.m[7], result.m[11]});
        const auto from = frame.ToLocal({start.m[3], start.m[7], start.m[11]});
        local.x += 4.f*t*(1.f-t)*(returnSide_*.44f - .5f*from.x);
        const auto p = frame.ToTracking(local);
        result.m[3] = p.x; result.m[7] = p.y; result.m[11] = p.z;
        return result;
    }

public:
    void Reset() { *this = {}; }

    bool WantsGripPose(unsigned role, const Hand& hand) const
    {
        return devices_[role] != GripInteract::NoDevice || (armed_[role] && hand.empty && hand.down);
    }

    bool PendingSecondGrip(unsigned role,const Hand& hand) const
    {
        // A deferred press remains armed only while touching the bag.
        return hand.deferClaim&&hand.down&&hand.empty&&owner_==int(1-role)&&armed_[role]
            &&devices_[role]==GripInteract::NoDevice;
    }

    void ClaimSecondGrip(unsigned role,const Hand (&hands)[2], Sample& sample)
    {
        devices_[role]=hands[role].device;
        armed_[role]=false;
        const unsigned primary=1-role;
        pair_.Begin(last_,RigidTwoHandCarry::Position(Palm(hands[primary])),RigidTwoHandCarry::Position(Palm(hands[role])));
        if(!presented_)presented_=wrist_.Begin(Palm(hands[primary]),last_.m,epoch_);
        sample.consumed|=1u<<role;
        sample.twoHanded=pair_.Active();
        sample.grips[primary]=pair_.Grip(last_,0);
        sample.grips[role]=pair_.Grip(last_,1);
    }

    Sample Update(const Frame& frame, const Hand (&hands)[2], unsigned long long now)
    {
        Sample result;
        if (!frame.epoch || !frame.ItemTransform(Dock, result.pose.m)) {
            Reset();
            return result;
        }
        if (epoch_ != frame.epoch) { Reset(); epoch_ = frame.epoch; }
        result.visible = true;
        if (owner_ >= 0) {
            const unsigned h = unsigned(owner_);
            const Hand& hand = hands[h];
            const unsigned other = 1-h;
            // Empty-hand admission applies on acquisition. The other hand
            // may acquire gear from the pack while this hand still holds it.
            const Affine previous = last_;
            const bool valid = hand.device == devices_[h] && NativeVisualReplay::MountFinite(Palm(hand),12);
            const bool trackingLost = hand.device == GripInteract::NoDevice;
            if (trackingLost && !trackingLostAt_) trackingLostAt_ = now;
            if (!trackingLost) trackingLostAt_ = 0;
            const bool settling = trackingLost && now - trackingLostAt_ <= 120;
            const bool stillHeld = valid && hand.down && UpdateHeldPose(frame,hand,unsigned(owner_));
            const Affine singleHandPose = last_;
            if (pair_.Active()) last_ = previous;
            UpdateSecondGrip(other,hands[other],result,now,valid || settling);
            const bool twoHeld = stillHeld && devices_[other] != GripInteract::NoDevice;
            if (twoHeld) {
                const auto first=RigidTwoHandCarry::Position(Palm(hand));
                const auto second=RigidTwoHandCarry::Position(Palm(hands[other]));
                if (!pair_.Active()) pair_.Begin(last_,first,second);
                else {
                    last_ = singleHandPose;
                    pair_.Update(last_,first,second);
                }
                if (!presented_) presented_=wrist_.Begin(Palm(hand),last_.m,epoch_);
                result.twoHanded=pair_.Active();
                result.grips[h]=pair_.Grip(last_,0);
                result.grips[other]=pair_.Grip(last_,1);
            } else if (pair_.Active()) {
                if (stillHeld) presented_=wrist_.Begin(Palm(hand),last_.m,epoch_);
                pair_.Reset();
            }
            // Keep the current pack pose when ownership changes. The second
            // wrist takes over from this frame without a snap or yaw reset.
            if (!stillHeld && devices_[other] != GripInteract::NoDevice
                && wrist_.Begin(Palm(hands[other]),last_.m,epoch_)) {
                owner_ = int(other);
                presented_ = true;
                returnSide_ = hands[other].side;
                devices_[h] = GripInteract::NoDevice;
                armed_[h] = false;
                trackingLostAt_ = 0;
            }
            if (stillHeld || owner_ != int(h) || settling) {
                result.owner = owner_;
                for (unsigned role=0;role<2;++role)
                    if (devices_[role] != GripInteract::NoDevice) result.consumed |= 1u << role;
                result.pose = last_;
                return result;
            }
            releaseFrom_ = last_;
            releaseTime_ = now;
            returning_ = true;
            owner_ = -1;
            wrist_.Reset();
            pair_.Reset();
            presented_ = false;
            devices_[0] = devices_[1] = GripInteract::NoDevice;
            armed_[0] = armed_[1] = false;
        }
        if (returning_ && now - releaseTime_ < ReturnMs) {
            const float t = float(now - releaseTime_) / ReturnMs;
            result.pose = ReturnPose(frame, result.pose, t*t*(3.f-2.f*t));
            return result;
        }
        returning_ = false;
        for (unsigned h = 0; h < 2; ++h) {
            const Hand& hand = hands[h];
            const bool valid = hand.empty && hand.device != GripInteract::NoDevice
                && NativeVisualReplay::MountFinite(hand.pose, 12);
            if (!valid) {
                armed_[h] = false;
                feedback_[h].Update(false, static_cast<std::uint32_t>(now));
                continue;
            }
            const auto local = frame.ToLocal({hand.pose[3],hand.pose[7],hand.pose[11]});
            const bool within = HandleReach(local, hand.side, h == 0);
            if (feedback_[h].Update(within, static_cast<std::uint32_t>(now))) result.entered |= 1u << h;
            if (!hand.down) { armed_[h] = true; continue; }
            const bool pressed = armed_[h];
            armed_[h] = false;
            if (!pressed || !within || !UpdateHeldPose(frame,hand,h)) continue;
            owner_ = result.owner = int(h);
            returnSide_ = hand.side;
            devices_[h] = hand.device;
            trackingLostAt_ = 0;
            result.consumed = 1u << h;
            result.pose = last_;
            break;
        }
        return result;
    }
};
}
