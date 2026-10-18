#pragma once
#include "HandFingerPose.h"
#include "NativeVisualMount.h"

// A rigid object attached to a deforming arm. Its position follows the same
// stretched bone as the sleeve; the object itself never inherits sleeve scale.
// Both segments and the controller must describe one completed pose sample.
namespace ArmEquipment {
using HandFingerPose::Affine;
enum SegmentId : unsigned { Upper, Forearm, SegmentCount };
struct Segment {
    Affine rigid={},deformed={};
    float start[3]={},end[3]={};
};
struct Frame {
    Segment segments[SegmentCount];
    unsigned frame=~0u,recenter=0;
    unsigned long long epoch=0,reference=0,generation=0;
};
struct Placement { unsigned segment=Forearm;Affine local=HandFingerPose::Identity(); };
inline bool Valid(const Placement& p){
    if(p.segment>=SegmentCount||!HandFingerPose::Rigid(p.local))return false;
    for(unsigned r=0;r<3;++r)if(std::fabs(p.local.m[r*4+3])>.8f)return false;
    return true;
}
inline bool Valid(const Segment& s){
    if(!HandFingerPose::Rigid(s.rigid)||!HandFingerPose::Finite(s.deformed)
        ||!NativeVisualReplay::MountFinite(s.start,3)||!NativeVisualReplay::MountFinite(s.end,3))return false;
    float inverse[12];return NativeVisualReplay::MountInverse(s.deformed.m,inverse);
}
inline bool Pose(const Frame& frame,const Placement& p,Affine& out){
    if(!Valid(p)||!Valid(frame.segments[p.segment]))return false;
    const auto& s=frame.segments[p.segment];
    auto staged=HandFingerPose::Multiply(s.rigid,p.local);
    for(unsigned r=0;r<3;++r)staged.m[r*4+3]=s.deformed.m[r*4]*p.local.m[3]
        +s.deformed.m[r*4+1]*p.local.m[7]+s.deformed.m[r*4+2]*p.local.m[11]+s.deformed.m[r*4+3];
    if(!HandFingerPose::Rigid(staged))return false;
    out=staged;return true;
}
inline bool Relative(const Frame& frame,unsigned segment,const Affine& pose,Placement& out){
    if(segment>=SegmentCount||!HandFingerPose::Rigid(pose)||!Valid(frame.segments[segment]))return false;
    const auto& s=frame.segments[segment];Affine inverse;float positionInverse[12];
    if(!NativeVisualReplay::MountInverse(s.rigid.m,inverse.m)
        ||!NativeVisualReplay::MountInverse(s.deformed.m,positionInverse))return false;
    Placement staged;staged.segment=segment;staged.local=HandFingerPose::Multiply(inverse,pose);
    for(unsigned r=0;r<3;++r)staged.local.m[r*4+3]=positionInverse[r*4]*pose.m[3]
        +positionInverse[r*4+1]*pose.m[7]+positionInverse[r*4+2]*pose.m[11]+positionInverse[r*4+3];
    if(!Valid(staged))return false;
    out=staged;return true;
}
inline int NearestSegment(const Frame& frame,const Affine& pose){
    if(!HandFingerPose::Rigid(pose))return -1;
    int best=-1;double nearest=1e30;
    for(unsigned i=0;i<SegmentCount;++i){
        const auto& s=frame.segments[i];if(!Valid(s))return -1;
        double length=0,dot=0,delta[3],axis[3];
        for(unsigned r=0;r<3;++r){delta[r]=double(pose.m[r*4+3])-s.start[r];axis[r]=double(s.end[r])-s.start[r];length+=axis[r]*axis[r];dot+=delta[r]*axis[r];}
        if(length<1e-10)return -1;
        double t=dot/length;if(t<0)t=0;if(t>1)t=1;double distance=0;
        for(unsigned r=0;r<3;++r){const double d=delta[r]-t*axis[r];distance+=d*d;}
        if(distance<nearest){nearest=distance;best=int(i);}
    }
    return best;
}
enum class DragEvent { None,Acquired,Placed,Cancelled };
class Drag {
    NativeVisualReplay::ControllerAttachment attachment_;
    bool previous_[2]={true,true},armed_[2]={false,false};
    int owner_=-1;
    unsigned recenter_=0;unsigned long long epoch_=0,reference_=0,generation_=0;
public:
    int Owner()const{return owner_;}
    void Cancel(const bool grips[2]){
        owner_=-1;attachment_.Reset();
        for(unsigned h=0;h<2;++h){previous_[h]=grips[h];armed_[h]=false;}
    }
    DragEvent Update(const bool grips[2],const bool tracked[2],const bool hit[2],
        bool usable,const Frame& frame,const float* const controllers[2],
        const Placement& saved,Placement& preview){
        bool pressed[2];for(unsigned h=0;h<2;++h){pressed[h]=grips[h]&&!previous_[h];previous_[h]=grips[h];if(!grips[h])armed_[h]=true;}
        const bool interrupted=owner_>=0&&(!tracked[owner_]||epoch_!=frame.epoch||recenter_!=frame.recenter
            ||reference_!=frame.reference||generation_!=frame.generation);
        if(!usable||!frame.epoch||!frame.reference||!frame.generation||interrupted){
            const bool active=owner_>=0;Cancel(grips);preview=saved;return active?DragEvent::Cancelled:DragEvent::None;
        }
        if(owner_<0){
            preview=saved;
            for(unsigned h=0;h<2;++h)if(pressed[h]&&armed_[h]&&tracked[h]&&hit[h]){
                Affine pose;
                if(!Pose(frame,saved,pose)||!attachment_.Begin(controllers[h],pose.m,frame.epoch))return DragEvent::None;
                owner_=int(h);epoch_=frame.epoch;recenter_=frame.recenter;reference_=frame.reference;generation_=frame.generation;armed_[h]=false;
                return DragEvent::Acquired;
            }
            return DragEvent::None;
        }
        const unsigned hand=unsigned(owner_);Affine pose;Placement staged;
        if(!attachment_.Pose(controllers[hand],frame.epoch,pose.m)){Cancel(grips);preview=saved;return DragEvent::Cancelled;}
        const int segment=NearestSegment(frame,pose);
        if(segment<0||!Relative(frame,unsigned(segment),pose,staged)){Cancel(grips);preview=saved;return DragEvent::Cancelled;}
        preview=staged;
        if(pressed[hand]&&armed_[hand]){Cancel(grips);return DragEvent::Placed;}
        return DragEvent::None;
    }
};
}
