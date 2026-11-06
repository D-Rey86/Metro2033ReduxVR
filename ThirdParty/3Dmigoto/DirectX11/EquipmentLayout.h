#pragma once
#include "EquipmentBodyFrame.h"
#include "NativeVisualMount.h"
#include "ArmEquipmentDefault.h"

// Body-local rigid placements. Controller dragging preserves the pickup offset;
// saving uses the CURRENT torso frame, so head motion cannot corrupt placement.
namespace EquipmentLayout {
enum Item { Charger, Mask, Filter, Syringes, Lighter, Knife, Grenade, StickyGrenade, Incendiary, MeleeKnife, AmmoPouch, Count };
constexpr unsigned LegacyCount=5;
constexpr unsigned ThrowableLayoutCount=9;
constexpr unsigned MeleeLayoutCount=10;
enum Target : unsigned { Body,LeftArm,RightArm,TargetCount };
inline EquipmentBody::Point Anchor(unsigned i) {
    static const EquipmentBody::Point p[Count]={{.05f,-.50f,.08f},{-.35f,-.70f,0},
        {-.15f,-.25f,.10f},{.12f,-.25f,.10f},{0,-.25f,.10f},
        {-.22f,-.54f,.13f},{.13f,-.54f,.13f},{.235f,-.54f,.13f},{.34f,-.54f,.13f},{.28f,-.70f,.04f},{-.16f,-.55f,.17f}};
    return p[i];
}
struct Layout {
    float mounts[Count][12];
    unsigned targets[Count]={};
    ArmEquipment::Placement arms[Count];
    Layout(){Reset();}
    void Reset(){
        // Exact saved body/arm layout at the October 21 release closeout.
        // The version-3 save predates melee; retain its accepted default.
        // External files remain optional user overrides.
        static const float defaults[Count][12]={
            {0.986802936f, 0.160947084f, 0.0177711472f, -0.0476490892f, -0.157837734f, 0.980585515f, -0.116358593f, -0.492185235f, -0.0361541659f, 0.112018101f, 0.993048251f, 0.0304785594f},
            {0.621905684f, -0.24311009f, -0.744398952f, -0.28681159f, 0.0385706276f, 0.958945453f, -0.280954659f, -0.687569618f, 0.782140791f, 0.146013692f, 0.605751753f, -0.0346556082f},
            {0.496973991f, 0.284015775f, -0.819969416f, -0.206819087f, -0.481086493f, 0.876590133f, 0.0120487213f, -0.304220796f, 0.72219944f, 0.388488233f, 0.572278738f, -0.0819346756f},
            {0.723008752f, 0.0815065354f, 0.686015427f, 0.036931783f, 0.0225479603f, 0.989702463f, -0.141350552f, -0.265682936f, -0.690471828f, 0.117664114f, 0.713726461f, -0.00325632095f},
            {0.215635017f, 0.0479569137f, -0.975293994f, -0.0505995862f, -0.0813944042f, 0.996200919f, 0.0309907198f, -0.32932353f, 0.973075867f, 0.0726991296f, 0.218718648f, 0.00140107051f},
            {-0.994665802f, 0.0341635831f, -0.0972716361f, -0.00787910074f, 0.0030131042f, 0.952722669f, 0.303822279f, -0.33354187f, 0.103052795f, 0.301913261f, -0.947744429f, 0.0382731147f},
            {0.80919987f, -0.0473700091f, 0.58562094f, 0.0891078562f, 0.111298829f, 0.991055846f, -0.073623836f, -0.517622948f, -0.576895237f, 0.124755941f, 0.807234406f, -0.0218412932f},
            {0.76555413f, 0.0102203395f, 0.643290699f, 0.156519219f, 0.0949541032f, 0.987129092f, -0.128682762f, -0.530346274f, -0.636326313f, 0.159596965f, 0.754730225f, -0.0608616471f},
            {0.461380452f, -0.0202969611f, 0.886971414f, 0.198976323f, 0.193989038f, 0.977855325f, -0.078529954f, -0.519004405f, -0.865736306f, 0.208294436f, 0.455100536f, -0.120942354f},
            {1,0,0,.28f,0,1,0,-.70f,0,0,1,.04f},
            {1,0,0,-.16f,0,1,0,-.55f,0,0,1,.17f}
        };
        std::memcpy(mounts,defaults,sizeof(mounts));
        for(unsigned i=0;i<Count;++i){targets[i]=Body;arms[i]=ArmEquipment::Placement{};}
        targets[Knife]=LeftArm;arms[Knife]=ArmEquipment::DefaultKnifePlacement();
        // Preserve the saved lighter mount chart even while its target is Body.
        arms[Lighter].segment=ArmEquipment::Upper;
        arms[Lighter].local={{0.740172625f,-0.658522666f,-0.135993764f,0.0483067036f,0.23915793f,0.446837038f,-0.862053633f,-0.274414897f,0.628448486f,0.605545282f,0.488227785f,0.155783907f}};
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
