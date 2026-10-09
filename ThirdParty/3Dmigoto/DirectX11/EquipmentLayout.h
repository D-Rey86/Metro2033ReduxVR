#pragma once
#include "EquipmentBodyFrame.h"
#include "NativeVisualMount.h"

// Body-local rigid placements. Controller dragging preserves the pickup offset;
// saving uses the CURRENT torso frame, so head motion cannot corrupt placement.
namespace EquipmentLayout {
enum Item { Charger, Mask, Filter, Syringes, Lighter, Knife, Grenade, StickyGrenade, Incendiary, Count };
constexpr unsigned LegacyCount=5;
inline EquipmentBody::Point Anchor(unsigned i) {
    static const EquipmentBody::Point p[Count]={{.05f,-.50f,.08f},{-.35f,-.70f,0},
        {-.15f,-.25f,.10f},{.12f,-.25f,.10f},{0,-.25f,.10f},
        {-.22f,-.54f,.13f},{.13f,-.54f,.13f},{.235f,-.54f,.13f},{.34f,-.54f,.13f}};
    return p[i];
}
struct Layout {
    float mounts[Count][12];
    Layout(){Reset();}
    void Reset(){
        // Exact body poses used by the accepted build at release closeout. Keep Anchor()
        // as the original mesh/row reference: it defines child spacing, not
        // the default placement. External layout files still override these.
        static const float defaults[Count][12]={
            {0.991981745f, -0.037052758f, -0.120823987f, -0.0836613774f, 0.0362485498f, 0.999303281f, -0.00884709507f, -0.492694139f, 0.121067613f, 0.00439609122f, 0.992634654f, 0.0650728345f},
            {0.621905684f, -0.24311009f, -0.744398952f, -0.28681159f, 0.0385706276f, 0.958945453f, -0.280954659f, -0.687569618f, 0.782140791f, 0.146013692f, 0.605751753f, -0.0346556082f},
            {0.74406606f, 0.379077762f, -0.550148785f, -0.137991473f, -0.427583337f, 0.902911603f, 0.0438507646f, -0.288388491f, 0.513358831f, 0.202606589f, 0.833913743f, 0.0179480836f},
            {0.768522084f, -0.012371351f, 0.639704466f, 0.0821400881f, 0.0127264857f, 0.999910653f, 0.00404921174f, -0.238862157f, -0.639697969f, 0.00502860127f, 0.76861155f, 0.0310539603f},
            {0.990808129f, 0.135264933f, 0.00144211948f, 0.00640174747f, -0.135271549f, 0.990694165f, 0.0150506198f, -0.267351389f, 0.000607341528f, -0.01510722f, 0.999885559f, 0.0590238236f},
            {1,0,0,-.22f,0,1,0,-.54f,0,0,1,.13f},
            {1,0,0,.13f,0,1,0,-.54f,0,0,1,.13f},
            {1,0,0,.235f,0,1,0,-.54f,0,0,1,.13f},
            {1,0,0,.34f,0,1,0,-.54f,0,0,1,.13f}
        };
        std::memcpy(mounts,defaults,sizeof(mounts));
    }
};
inline bool ValidMount(const float m[12]) {
    if(!NativeVisualReplay::MountFinite(m,12))return false;
    // Reject malformed/non-rigid files, including scale and mirrored rotations.
    for(unsigned a=0;a<3;++a)for(unsigned b=0;b<3;++b){
        float dot=0;for(unsigned r=0;r<3;++r)dot+=m[r*4+a]*m[r*4+b];
        if(std::abs(dot-(a==b?1.f:0.f))>.002f)return false;
    }
    const float d=m[0]*(m[5]*m[10]-m[6]*m[9])-m[1]*(m[4]*m[10]-m[6]*m[8])+m[2]*(m[4]*m[9]-m[5]*m[8]);
    return d>.998f&&std::abs(m[3])<=2&&std::abs(m[7])<=2&&std::abs(m[11])<=2;
}
inline bool Pose(const Layout& layout,unsigned id,const EquipmentBody::Frame& body,
    EquipmentBody::Point original,float out[12]) {
    if(id>=Count||!out)return false;
    float frame[12],local[12];if(!body.ItemTransform({},frame))return false;
    const auto anchor=Anchor(id);
    const float offset[12]={1,0,0,original.x-anchor.x,0,1,0,original.y-anchor.y,0,0,1,original.z-anchor.z};
    NativeVisualReplay::MountMultiply(layout.mounts[id],offset,local);
    NativeVisualReplay::MountMultiply(frame,local,out);return true;
}
class Drag {
    NativeVisualReplay::ControllerAttachment attachment_;
    int item_=-1;unsigned long long epoch_=0;
    bool previous_=true,armed_=false;
public:
    int Item()const{return item_;}
    bool WantsPickup(bool grip)const{return grip&&!previous_&&armed_&&item_<0;}
    void Cancel(bool grip){item_=-1;attachment_.Reset();previous_=grip;armed_=false;}
    // Returns true only on a successful second-press placement. The caller
    // persists then; interruption discards the unsaved preview.
    bool Update(bool grip,bool valid,int hit,const EquipmentBody::Frame& body,
        const float controller[12],const Layout& saved,Layout& preview){
        const bool pressed=grip&&!previous_;previous_=grip;
        if(!valid||(item_>=0&&epoch_!=body.epoch)){Cancel(grip);preview=saved;return false;}
        if(!grip)armed_=true;
        if(item_<0){
            preview=saved;
            if(pressed&&armed_&&hit>=0&&hit<Count){float pose[12];
                if(Pose(saved,unsigned(hit),body,Anchor(hit),pose)&&attachment_.Begin(controller,pose,body.epoch)){
                    item_=hit;epoch_=body.epoch;armed_=false;
                }
            }
            return false;
        }
        float pose[12],frame[12],inverse[12],local[12];
        if(!attachment_.Pose(controller,body.epoch,pose)||!body.ItemTransform({},frame)
            ||!NativeVisualReplay::MountInverse(frame,inverse)){Cancel(grip);preview=saved;return false;}
        NativeVisualReplay::MountMultiply(inverse,pose,local);
        if(!ValidMount(local)){Cancel(grip);preview=saved;return false;}
        std::memcpy(preview.mounts[item_],local,sizeof(local));
        if(pressed&&armed_){Cancel(grip);return true;}
        return false;
    }
};
// One placement owner at a time; a second hand cannot steal or save its drag.
class TwoHandDrag {
    Drag hands_[2];
    int owner_=-1;
public:
    int Owner()const{return owner_;}
    bool WantsPickup(unsigned hand,bool grip)const{return owner_<0&&hands_[hand].WantsPickup(grip);}
    void Cancel(const bool grips[2]){for(unsigned h=0;h<2;++h)hands_[h].Cancel(grips[h]);owner_=-1;}
    // Returns the placing hand, or -1. Both hands must re-arm after ownership ends.
    int Update(const bool grips[2],const bool valid[2],const int hits[2],
        const EquipmentBody::Frame& body,const float* const controllers[2],const Layout& saved,Layout& preview){
        if(owner_>=0){const int hand=owner_;
            hands_[1-hand].Cancel(grips[1-hand]);
            const bool placed=hands_[hand].Update(grips[hand],valid[hand],-1,body,controllers[hand],saved,preview);
            if(hands_[hand].Item()<0)Cancel(grips);
            return placed?hand:-1;
        }
        for(unsigned h=0;h<2;++h){
            hands_[h].Update(grips[h],valid[h],hits[h],body,controllers[h],saved,preview);
            if(hands_[h].Item()>=0){owner_=int(h);hands_[1-h].Cancel(grips[1-h]);break;}
        }
        return -1;
    }
};

}
