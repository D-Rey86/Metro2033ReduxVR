#pragma once
#include "HandArmFamily.h"
#include <initializer_list>

// NextGen identities are independent of the Legacy geometry allowlist.
// Ranger indices, positions and skin weights match Legacy; its measured
// vertex stream changes byte 15 on 42 vertices and therefore has a new hash.
namespace NextGenHandFamily {
struct Profile {
    HandArmFamily::Kind kind;
    unsigned indices,vertices,rows,leftBones;
    uint64_t geometry,pixelShaders[2];
};
inline const Profile* Get(HandArmFamily::Kind kind) {
    static const Profile normal={HandArmFamily::Kind::Normal,12132,2354,108,18,
        0x2C4CE141EDE7FAC7ull,{0x6F28E47F669B8EFBull,0x01B6069B15E2AE8Bull}};
    static const Profile ranger={HandArmFamily::Kind::Late,17784,3398,138,23,
        0xD122188825C00007ull,{0x838202727809DD54ull,0x838202727809DD54ull}};
    static const Profile armory={HandArmFamily::Kind::Armory,21762,4193,120,20,
        0xC6FF578B96246D37ull,{0xDF7E9CD75C1D1DF0ull,0xDF7E9CD75C1D1DF0ull}};
    if(kind==normal.kind)return &normal;
    if(kind==ranger.kind)return &ranger;
    if(kind==armory.kind)return &armory;
    return nullptr;
}
inline const Profile* Match(unsigned indices,unsigned vertices,unsigned rows) {
    for(const auto kind:{HandArmFamily::Kind::Normal,HandArmFamily::Kind::Late,HandArmFamily::Kind::Armory}) {
        const auto* p=NextGenHandFamily::Get(kind);
        if(p->indices==indices&&p->vertices==vertices&&p->rows==rows)return p;
    }
    return nullptr;
}
}
