#pragma once
#include "ReloadMagazineDrop.h"
#include "WorldCollisionNative.h"

// Exact read-only gravity getter; no custom sweep/contact solver.
namespace ReloadDropQuery {
using namespace WorldContact;
inline bool Gravity(const WorldCollisionNative::Context& native,Vec& out){
    const auto table=*static_cast<const void*const*const*>(native.scene.object);
    const auto code=native.physics+0x662b0;
    const unsigned char signature[]={0xf6,0x81,0xd8,0x14,0,0,1,0x74};
    if(table[62]!=code||std::memcmp(code,signature,sizeof(signature)))return false;
    // This exact read-only getter selects pending gravity or the scene store.
    // x64's 12-byte aggregate return uses the measured hidden result pointer.
    using Get=Vec*(*)(const void*,Vec*);
    return reinterpret_cast<Get>(const_cast<void*>(table[62]))(native.scene.object,&out)==&out
        &&WorldCollisionQuery::Finite(out)&&Length(out)<1000;
}
}
