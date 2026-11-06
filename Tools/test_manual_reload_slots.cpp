#include "../ThirdParty/3Dmigoto/DirectX11/ManualReloadNativeProfile.h"
#include <cassert>
#include <cstdio>
int main(){
    using namespace ManualReloadNativeProfile;
    const unsigned slots[]={1,2,16};
    const std::uintptr_t classes[]={0xa454a0,0xa41b90,0xa4ff50,0xa5d970,0xa7dd60};
    for(auto cls:classes){
        const auto first=Find(cls,0);assert(first.Valid());
        for(unsigned kind=0;kind<3;++kind){const auto p=Find(cls,kind);
            assert(p.Valid()&&p.kind==kind&&p.pool==slots[kind]&&p.InventoryOffset()==0x38+8*slots[kind]);
            assert(p.capacity==first.capacity&&p.transfer==first.transfer&&p.input==first.input);
            assert(p.follower==first.follower&&p.visibility==first.visibility&&p.ordinaryAmmo==first.ordinaryAmmo&&p.cycleWhenEmpty==first.cycleWhenEmpty);
        }
        assert(!Find(cls,3).Valid()&&!Find(cls,~0u).Valid()); // Knife/invalid slot cannot own firearm ammo.
    }
    assert(Pool(0)==1&&Pool(1)==2&&Pool(2)==16&&!Pool(3)&&!Pool(~0u));
    for(unsigned kind=0;kind<4;++kind)assert(!Find(0xdeadc0de,kind).Valid());
    puts("Reload profiles follow all three native loadout slots; exact class contracts and knife rejection retained.");
}
