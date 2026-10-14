#pragma once
#include "EquipmentBodyFrame.h"
#include <cstdio>
#include <cctype>

// Optional personal fit, in metres in the existing inferred torso frame.
// The native shoulder spacing and controller/hand transforms are untouched.
namespace HandArmFit {
struct Offset { float height=0, depth=0; };
// Dustin's accepted paired fit, 2026-10-14. Shared by both shoulder anchors;
// the existing -3 cm height trim is applied separately by the body adapter.
inline Offset Default() { return {-.111468792f,-.200684905f}; }
inline bool Valid(Offset v) {
    return std::isfinite(v.height)&&std::isfinite(v.depth)
        &&std::abs(v.height)<=.5f&&std::abs(v.depth)<=.5f;
}
inline float Bound(float v) { return v<-.5f?-.5f:v>.5f?.5f:v; }
enum class Event { None, Preview, Placed, Cancelled };
class Drag {
    int owner_=-1;
    bool armed_=false,previous_[2]={};
    unsigned long long epoch_=0;
    EquipmentBody::Pull pull_;
    Offset start_;
public:
    int Owner() const { return owner_; }
    void Cancel() { owner_=-1;armed_=false; }
    Event Update(const bool grips[2],const bool tracked[2],
        const EquipmentBody::Frame& frame,const EquipmentBody::Point hands[2],
        bool usable,Offset saved,Offset& preview) {
        const bool pressed[2]={grips[0]&&!previous_[0],grips[1]&&!previous_[1]};
        previous_[0]=grips[0];previous_[1]=grips[1];
        if(!usable||!frame.valid||!frame.epoch||!Valid(saved)
            ||(owner_>=0&&(!tracked[owner_]||!EquipmentBody::Finite(hands[owner_])||epoch_!=frame.epoch))) {
            const bool held=owner_>=0;Cancel();preview=saved;
            return held?Event::Cancelled:Event::None;
        }
        if(owner_<0) {
            preview=saved;
            if(!grips[0]&&!grips[1])armed_=true;
            if(armed_)for(unsigned hand=0;hand<2;++hand)
                if(pressed[hand]&&tracked[hand]&&EquipmentBody::Finite(hands[hand])) {
                    owner_=int(hand);armed_=false;epoch_=frame.epoch;start_=saved;
                    pull_.Begin(frame,hands[hand]);break;
                }
            if(owner_<0)return Event::None;
        }
        EquipmentBody::Point delta;
        if(!pull_.Delta(frame,hands[owner_],&delta)) {
            Cancel();preview=saved;return Event::Cancelled;
        }
        preview={Bound(start_.height+delta.y),Bound(start_.depth+delta.z)};
        if(!grips[owner_]) { owner_=-1;armed_=false;return Event::Placed; }
        return Event::Preview;
    }
};
inline bool Load(FILE* f,Offset& out) {
    if(!f)return false;
    unsigned version=0;Offset next;
#if defined(_MSC_VER)
    const int fields=fscanf_s(f,"METRO_IK_SHOULDER_FIT %u %f %f",&version,&next.height,&next.depth);
#else
    const int fields=std::fscanf(f,"METRO_IK_SHOULDER_FIT %u %f %f",&version,&next.height,&next.depth);
#endif
    if(fields!=3
        ||version!=1||!Valid(next))return false;
    int c;do { c=std::fgetc(f); }while(c!=EOF&&std::isspace(static_cast<unsigned char>(c)));
    if(c!=EOF||std::ferror(f))return false;
    out=next;return true;
}
inline bool Save(FILE* f,Offset v) {
    return f&&Valid(v)&&std::fprintf(f,"METRO_IK_SHOULDER_FIT 1\n%.9g %.9g\n",v.height,v.depth)>0&&!std::ferror(f);
}
}
