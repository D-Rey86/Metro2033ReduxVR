#pragma once
#include <cstdint>

// Qualified Legacy vtables and the active native loadout slot. Gun class does
// not determine its slot: Metro can equip a firearm in any of its three slots.
// Reuse the accepted pneumatic adapter's exact kind-to-item-pool mapping.
namespace ManualReloadNativeProfile {
struct Profile {
    unsigned kind=0,pool=0,capacity=0;
    std::uintptr_t transfer=0;
    bool cycleWhenEmpty=true;
    std::uintptr_t input=0x2e6230,follower=0x2e7300,visibility=0x2e72d0;
    bool ordinaryAmmo=false;
    bool Valid()const{return pool&&capacity&&transfer;}
    bool AcceptsCapacity(unsigned actual)const{return actual==capacity||(transfer==0x2f54f0&&actual==45);}
    unsigned InventoryOffset()const{return 0x38+8*pool;}
};
inline unsigned Pool(unsigned kind){return kind==0?1u:kind==1?2u:kind==2?16u:0u;}
inline Profile Find(std::uintptr_t tableRva,unsigned kind){
    const unsigned pool=Pool(kind);if(!pool)return {};
    switch(tableRva){
    case 0xa454a0:return {kind,pool,30,0x2f54f0,true};
    case 0xa41b90:return {kind,pool,30,0x2e62c0,true};
    case 0xa4ff50:return {kind,pool,20,0x2f6850,true,0x2e6230,0x2e7300,0x2f6900,false};
    case 0xa5d970:return {kind,pool,40,0x2f9680,false};
    case 0xa81990:return {kind,pool,15,0x304c70,false,0x304c50,0x305190,0x2c4220,true};
    case 0xa6f4b0:return {kind,pool,200,0x2e01d0,false,0x2e3a70,0x1ea620,0x1d5104,true};
    case 0xa67ec0:return {kind,pool,8,0x2cf5d0,false,0x2cb9b0,0x1d5104,0x2cfb90,true};
    case 0xa64450:return {kind,pool,15,0x2ce640,true,0x2cb9b0,0x2c4060,0x2c4220,true};
    case 0xa7dd60:return {kind,pool,20,0x302700,true,0x3024d0,0x1d5104,0x302fc0,true};
    default:return {};
    }
}
}
