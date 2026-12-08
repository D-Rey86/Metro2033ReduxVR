#pragma once
#include "EquipmentBodyFrame.h"
#include "NativeVisualMount.h"
#include "ArmEquipmentDefault.h"
#include "RadioBackpackGeometry.h"
#include "WeaponHolster.h"

// Body-local rigid placements. Controller dragging preserves the pickup offset;
// saving uses the CURRENT torso frame, so head motion cannot corrupt placement.
namespace EquipmentLayout {
enum Item { Charger, Mask, Filter, Syringes, Lighter, Knife, Grenade, StickyGrenade, Incendiary, MeleeKnife, AmmoPouch, Revolver, Count };
constexpr unsigned LegacyCount=5;
constexpr unsigned ThrowableLayoutCount=9;
constexpr unsigned MeleeLayoutCount=10;
enum Target : unsigned { Body,LeftArm,RightArm,Backpack,TargetCount };
constexpr bool BackpackItem(unsigned id) { return id < AmmoPouch; }
constexpr bool GrenadeItem(unsigned id) { return id>=Grenade&&id<=Incendiary; }
inline const EquipmentBody::Point* FittedBackpackPoint(unsigned id) {
    switch (id) {
    case Charger: return &RadioBackpackGeometry::Charger;
    case Mask: return &RadioBackpackGeometry::Mask;
    case Filter: return &RadioBackpackGeometry::Filter;
    case Grenade: return &RadioBackpackGeometry::Grenade;
    case StickyGrenade: return &RadioBackpackGeometry::Sticky;
    case Incendiary: return &RadioBackpackGeometry::Incendiary;
    default: return nullptr;
    }
}
inline EquipmentBody::Point Anchor(unsigned i) {
    constexpr auto hip=WeaponHolster::BodyGrip(WeaponHolster::Mount::Hip);
    static const EquipmentBody::Point p[Count]={{.05f,-.50f,.08f},{-.35f,-.70f,0},
        {-.15f,-.25f,.10f},{.12f,-.25f,.10f},{0,-.25f,.10f},
        {-.22f,-.54f,.13f},{.13f,-.54f,.13f},{.235f,-.54f,.13f},{.34f,-.54f,.13f},{.28f,-.70f,.04f},{-.16f,-.55f,.17f},hip};
    return p[i];
}
inline void MirrorBodyMount(float mount[12]) {
    NativeVisualReplay::ReflectLocalX(mount);
    for(unsigned c=0;c<4;++c)mount[c]=-mount[c];
}
struct Layout {
    float mounts[Count][12];
    float backpackMounts[Count][12];
    unsigned targets[Count]={};
    ArmEquipment::Placement arms[Count];
    Layout(){Reset();}
    void Reset(){
        // Exact body and arm fit saved on December 5. The fitted backpack
        // keeps its own authored mounts. Local files can override the body fit.
        static const float defaults[Count][12]={
            {0.986802936f, 0.160947084f, 0.0177711472f, -0.0476490892f, -0.157837734f, 0.980585515f, -0.116358593f, -0.492185235f, -0.0361541659f, 0.112018101f, 0.993048251f, 0.0304785594f},
            {0.621905684f, -0.24311009f, -0.744398952f, -0.28681159f, 0.0385706276f, 0.958945453f, -0.280954659f, -0.687569618f, 0.782140791f, 0.146013692f, 0.605751753f, -0.0346556082f},
            {0.876204133f, 0.419760376f, -0.236782253f, -0.18628113f, -0.429922462f, 0.902814627f, 0.00957620144f, -0.340395808f, 0.217789724f, 0.0934081003f, 0.971514463f, 0.0130661093f},
            {0.949786186f, -0.00058635138f, 0.31290257f, 0.0291746426f, 0.0504249632f, 0.98721534f, -0.151205674f, -0.295100212f, -0.308813334f, 0.159389749f, 0.937673569f, -0.0126889348f},
            {0.215635017f, 0.0479569137f, -0.975293994f, -0.0505995862f, -0.0813944042f, 0.996200919f, 0.0309907198f, -0.32932353f, 0.973075867f, 0.0726991296f, 0.218718648f, 0.00140107051f},
            {-0.994665802f, 0.0341635831f, -0.0972716361f, -0.00787910074f, 0.0030131042f, 0.952722669f, 0.303822279f, -0.33354187f, 0.103052795f, 0.301913261f, -0.947744429f, 0.0382731147f},
            {0.603036642f, -0.0727919489f, 0.79438585f, 0.0723359883f, 0.104384951f, 0.994465709f, 0.011886403f, -0.52897799f, -0.790854096f, 0.0757542253f, 0.607297897f, 0.0197365731f},
            {0.724377036f, -0.066626437f, 0.686177135f, 0.136031926f, 0.0943511128f, 0.99553436f, -0.0029380396f, -0.526067257f, -0.682917178f, 0.0668702498f, 0.727428794f, 0.00223730505f},
            {0.642680526f, 0.0324956551f, 0.765446365f, 0.00779268891f, 0.0562581494f, 0.994401097f, -0.0894492567f, -0.527762771f, -0.764067888f, 0.100549996f, 0.637253881f, 0.0312353522f},
            {0.91842556f, -0.087455973f, 0.385806113f, 0.229520068f, 0.0759630129f, 0.996096253f, 0.0449668169f, -0.667327762f, -0.388232678f, -0.0119918976f, 0.921483517f, -0.0639148206f},
            {0.713394642f, 0.172885746f, -0.679101467f, -0.151989669f, -0.0882905573f, 0.983541608f, 0.157640427f, -0.569946408f, 0.695177555f, -0.0525021814f, 0.716917515f, -0.0260805488f},
            {0.804329157f, 0.0781560466f, -0.589021146f, 0.245500237f, -0.0886215568f, 0.996002793f, 0.0111396164f, -0.547914267f, 0.587538004f, 0.0432407483f, 0.808042407f, -0.159466147f}
        };
        std::memcpy(mounts,defaults,sizeof(mounts));
        constexpr auto unset=RadioBackpackGeometry::Unassigned;
        const float pack[12]={1,0,0,unset.x,0,1,0,unset.y,0,0,1,unset.z};
        for (auto& mount : backpackMounts) std::memcpy(mount,pack,sizeof(pack));
        for(unsigned i=0;i<Count;++i){targets[i]=Body;arms[i]=ArmEquipment::Placement{};}
        targets[Knife]=LeftArm;arms[Knife]=ArmEquipment::DefaultKnifePlacement();
        arms[Lighter].segment=ArmEquipment::Upper;
        arms[Lighter].local={{0.740172625f, -0.658522666f, -0.135993764f, 0.0483067036f, 0.23915793f, 0.446837038f, -0.862053633f, -0.274414897f, 0.628448486f, 0.605545282f, 0.488227785f, 0.155783907f}};
    }
};
inline void UpgradeStockChestFilter(Layout& layout,const Layout& defaults,bool leftDominant) {
    // Recognize both stock depths, with tolerance for the rigid-transform
    // round trip when the old mount was saved by a chest-to-pack transfer.
    float previous[12]={0.496973991f, 0.284015775f, -0.819969416f, -0.206819087f,
        -0.481086493f, 0.876590133f, 0.0120487213f, -0.304220796f,
        0.72219944f, 0.388488233f, 0.572278738f, -.0819346756f};
    if(leftDominant)MirrorBodyMount(previous);
    auto& filter=layout.mounts[Filter];
    constexpr float roundoff=.00001f;
    if(std::abs(filter[11]-previous[11])>roundoff&&std::abs(filter[11]-.10f)>roundoff)return;
    for(unsigned i=0;i<11;++i)
        if(std::abs(filter[i]-previous[i])>roundoff)return;
    std::memcpy(filter,defaults.mounts[Filter],sizeof(filter));
    if(leftDominant)MirrorBodyMount(filter);
}
inline void ApplyRadioBackpackDefaults(Layout& layout,bool leftDominant=false) {
    const Layout defaults;
    UpgradeStockChestFilter(layout,defaults,leftDominant);
    for(unsigned id=0;id<Count;++id){
        const auto* point=FittedBackpackPoint(id);
        if(!point)continue;
        auto& pose=layout.backpackMounts[id];
        // Older layouts used the unset mount to indicate an item that had
        // never been assigned. Keep established body and arm assignments.
        if(layout.targets[id]==Body&&!std::memcmp(pose,defaults.backpackMounts[id],sizeof(pose)))
            layout.targets[id]=Backpack;
        std::memcpy(pose,defaults.backpackMounts[id],sizeof(pose));
        pose[3]=point->x;pose[7]=point->y;pose[11]=point->z;
        if(id==Filter){pose[0]=-1;pose[10]=-1;}
    }
}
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
