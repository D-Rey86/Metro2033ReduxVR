#pragma once
#include <cstdint>
namespace MeleeKnife {
struct Identity {
    std::uint64_t player=0,epoch=0,generation=0;
    unsigned recenter=0,devices[2]={~0u,~0u};
    bool operator==(const Identity& b)const{return player==b.player&&epoch==b.epoch&&generation==b.generation
        &&recenter==b.recenter&&devices[0]==b.devices[0]&&devices[1]==b.devices[1];}
};
// Hold grip to retain the knife. Release returns it to its configured mount;
// regular melee does not spend throwing-knife inventory. Interruptions require
// release and a fresh press, including device/player/mount-generation changes.
class Holding {
    Identity identity_;int owner_=-1;bool previous_[2]={true,true},armed_[2]={};
public:
    int Owner()const{return owner_;}
    bool WantsPickup(unsigned h,bool grip)const{return h<2&&owner_<0&&armed_[h]&&grip&&!previous_[h];}
    void Update(bool enabled,const Identity& id,const bool grip[2],const bool usable[2],const bool contact[2]){
        if(!enabled||!(identity_==id)||(owner_>=0&&!usable[owner_])){
            owner_=-1;armed_[0]=armed_[1]=false;identity_=id;
        }else if(owner_>=0){if(!grip[owner_]){owner_=-1;armed_[0]=armed_[1]=false;}}
        else for(unsigned h=0;h<2;++h)if(usable[h]&&contact[h]&&WantsPickup(h,grip[h])){owner_=int(h);break;}
        for(unsigned h=0;h<2;++h){previous_[h]=grip[h];if(!grip[h])armed_[h]=true;}
    }
};
}
