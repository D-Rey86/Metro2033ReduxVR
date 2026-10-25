#pragma once
#include "WeaponCollisionGeometry.h"
#include "WorldCollisionRig.h"
#include "NextGenPhysicsBuild.h"

// Target-specific reads stay here. The pure solver/rig code never retains or
// dereferences engine objects. All offsets are supported-executable contracts.
namespace WorldCollisionNative {
using namespace WorldContact;
inline const void* BodyReference(const void* owner,const void* type){
    if(!owner||!type)return nullptr;
    __try {
        const auto p=static_cast<const unsigned char*>(owner);
        if(*reinterpret_cast<const void*const*>(p)!=type)return nullptr;
        return *reinterpret_cast<const void*const*>(p+0x20);
    }__except(1){return nullptr;}
}
inline bool Character(const void* owner){
    if(!owner)return false;
    __try {
        // The native CCT base constructor stores the actor's managed reference
        // at +80. Both live non-local humanoids and the local player round-trip
        // through actor+4F8 -> wrapper+8 to this exact controller. Ordinary
        // rigid props have a different concrete type and never enter this read.
        const auto c=static_cast<const unsigned char*>(owner);
        const auto reference=*reinterpret_cast<const unsigned char* const*>(c+0x80);if(!reference)return false;
        const auto object=*reinterpret_cast<const unsigned char* const*>(reference);if(!object)return false;
        const auto actor=object-0xa0;
        const auto wrapper=*reinterpret_cast<const unsigned char* const*>(actor+0x4f8);
        return wrapper&&*reinterpret_cast<const void* const*>(wrapper+8)==owner;
    }__except(1){return false;}
}
inline bool CharacterReference(const void* reference,const void* controllerType){
    if(!reference||!controllerType)return false;
    __try {
        const auto object=*static_cast<const unsigned char*const*>(reference);if(!object)return false;
        const auto wrapper=*reinterpret_cast<const unsigned char*const*>(object-0xa0+0x4f8);if(!wrapper)return false;
        const auto controller=*reinterpret_cast<const unsigned char*const*>(wrapper+8);
        return controller&&*reinterpret_cast<const void*const*>(controller)==controllerType
            &&*reinterpret_cast<const void*const*>(controller+0x80)==reference;
    }__except(1){return false;}
}
struct Context {
    const unsigned char* game=nullptr;const unsigned char* physics=nullptr;
    const unsigned char* player=nullptr;void* controller=nullptr;void* capsule=nullptr;
    WorldCollisionQuery::Scene scene;WorldCollisionQuery::Filter filter;
#if defined(METRO_NEXTGEN_EXPERIMENTAL)
    bool nextGen=false;
#endif
};
#if defined(METRO_NEXTGEN_EXPERIMENTAL)
inline bool ReadNextGen(Context& out,const unsigned char* game,const unsigned char* physics){
    if(!NextGenPhysicsBuild::Supported())return false;
    __try {
        // The camera weak reference, CCT ownership, scene and shape interfaces
        // were traced independently of Legacy. +E0 is a rigid actor, not a shape.
        static const unsigned char capsuleScene[]={0x4c,0x89,0x81,0xf8,0,0,0};
        static const unsigned char readScene[]={0x48,0x8b,0x93,0xf8,0,0,0};
        static const unsigned char bodyType[]={0x48,0x8d,0x41,0xf8,0xc3};
        if(std::memcmp(game+0x8e3130,capsuleScene,sizeof(capsuleScene))
            ||std::memcmp(game+0x8e34a8,readScene,sizeof(readScene))
            ||std::memcmp(game+0x9eca0,bodyType,sizeof(bodyType))
            ||*reinterpret_cast<const void*const*>(game+0xe49f60+3*sizeof(void*))!=game+0x9eca0)return false;
        const auto root=*reinterpret_cast<const unsigned char*const*>(game+0xfbd820);if(!root)return false;
        const auto holder=*reinterpret_cast<const unsigned char*const*>(root+0x38);if(!holder)return false;
        const auto ref=*reinterpret_cast<const unsigned char*const*>(holder+0xa0);if(!ref)return false;
        const auto object=*reinterpret_cast<const unsigned char*const*>(ref);if(!object)return false;
        const auto player=object-0xa0;
        if(*reinterpret_cast<const void*const*>(player+0xa0)!=ref)return false;
        const auto wrapper=*reinterpret_cast<const unsigned char*const*>(player+0x4f8);if(!wrapper)return false;
        auto controller=*reinterpret_cast<unsigned char*const*>(wrapper+8);if(!controller)return false;
        if(*reinterpret_cast<const void*const*>(controller)!=game+0xe49448
            ||*reinterpret_cast<const void*const*>(controller+0x80)!=ref)return false;
        auto capsule=*reinterpret_cast<unsigned char*const*>(controller+0xc8);if(!capsule)return false;
        if(*reinterpret_cast<const void*const*>(capsule)!=game+0xe5cbe0)return false;
        const auto actor=*reinterpret_cast<const unsigned char*const*>(capsule+0xe0);if(!actor)return false;
        if(*reinterpret_cast<const void*const*>(actor)!=physics+0x1cb860
            ||*reinterpret_cast<const unsigned short*>(actor+0x30)!=1)return false;
        auto shape=*reinterpret_cast<void*const*>(actor+0x28);if(!shape)return false;
        if(*reinterpret_cast<const void*const*>(shape)!=physics+0x1ce540
            ||*reinterpret_cast<const void*const*>(static_cast<const unsigned char*>(shape)+16)!=controller)return false;
        Context value;value.game=game;value.physics=physics;value.player=player;value.nextGen=true;
        value.controller=controller;value.capsule=capsule;
        value.scene.object=*reinterpret_cast<void*const*>(capsule+0xf8);
        value.scene.sweep=reinterpret_cast<WorldCollisionQuery::Sweep>(const_cast<unsigned char*>(physics)+0x54030);
        value.scene.lock=reinterpret_cast<WorldCollisionQuery::Lock>(const_cast<unsigned char*>(physics)+0x4aba0);
        value.scene.unlock=reinterpret_cast<WorldCollisionQuery::Unlock>(const_cast<unsigned char*>(physics)+0x4ac20);
        if(!value.scene.Valid())return false;
        value.filter.controller=controller;value.filter.playerShape=shape;
        value.filter.controllerVtable=game+0xe49448;value.filter.playerReference=ref;
        value.filter.shapeFlags=reinterpret_cast<WorldCollisionQuery::ShapeFlags>(const_cast<unsigned char*>(physics)+0x5cb10);
        value.filter.shapeFilter=reinterpret_cast<WorldCollisionQuery::ShapeFilter>(const_cast<unsigned char*>(physics)+0x5bd90);
        value.filter.bodyVtable=game+0xe49f60;value.filter.bodyReference=BodyReference;
        value.filter.characterOwner=Character;value.filter.characterReference=CharacterReference;
        out=value;return true;
    }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
#endif
inline bool Read(Context& out,const unsigned char* game,const unsigned char* physics){
    if(!game||!physics)return false;
#if defined(METRO_NEXTGEN_EXPERIMENTAL)
    if(NativeGameBuild::ExperimentalNextGen())return ReadNextGen(out,game,physics);
#endif
    __try {
        static const unsigned char rootSignature[]={0x48,0x89,0x5c,0x24,0x20,0x55,0x48,0x83,0xec,0x40};
        static const unsigned char capsuleSignature[]={0x4c,0x89,0x81,0xf8,0,0,0};
        static const unsigned char sceneSignature[]={0x48,0x8b,0x93,0xf8,0,0,0};
        static const unsigned char bodyTypeSignature[]={0x48,0x8d,0x41,0xf8,0xc3};
        if(std::memcmp(game+0x1fcaa0,rootSignature,sizeof(rootSignature))
            ||std::memcmp(game+0x89d408,capsuleSignature,sizeof(capsuleSignature))
            ||std::memcmp(game+0x89d7d9,sceneSignature,sizeof(sceneSignature))
            ||std::memcmp(game+0x800c0,bodyTypeSignature,sizeof(bodyTypeSignature))
            ||*reinterpret_cast<const void*const*>(game+0xbfe8a0+3*sizeof(void*))!=game+0x800c0)return false;
        const auto root=*reinterpret_cast<const unsigned char* const*>(game+0xd01ea8);if(!root)return false;
        const auto holder=*reinterpret_cast<const unsigned char* const*>(root+0x38);if(!holder)return false;
        const auto reference=*reinterpret_cast<const unsigned char* const*>(holder+0xa0);if(!reference)return false;
        const auto player=*reinterpret_cast<const unsigned char* const*>(reference);if(!player)return false;
        const auto p=player-0xa0;
        const auto actorReference=*reinterpret_cast<const unsigned char*const*>(p+0xa0);
        if(!actorReference||actorReference!=reference
            ||*reinterpret_cast<const void*const*>(actorReference)!=p+0xa0)return false;
        const auto wrapper=*reinterpret_cast<const unsigned char* const*>(p+0x4f8);if(!wrapper)return false;
        auto controller=*reinterpret_cast<unsigned char* const*>(wrapper+8);if(!controller)return false;
        if(*reinterpret_cast<const void* const*>(controller)!=game+0xbfde30)return false;
        auto capsule=*reinterpret_cast<unsigned char* const*>(controller+0xc8);if(!capsule)return false;
        Context value;value.game=game;value.physics=physics;value.player=p;value.controller=controller;value.capsule=capsule;
        value.scene.object=*reinterpret_cast<void* const*>(capsule+0xf8);
        value.scene.sweep=reinterpret_cast<WorldCollisionQuery::Sweep>(const_cast<unsigned char*>(physics)+0x764d0);
        value.scene.lock=reinterpret_cast<WorldCollisionQuery::Lock>(const_cast<unsigned char*>(physics)+0x69370);
        value.scene.unlock=reinterpret_cast<WorldCollisionQuery::Unlock>(const_cast<unsigned char*>(physics)+0x693f0);
        if(!value.scene.Valid())return false;
        value.filter.controller=controller;value.filter.playerShape=*reinterpret_cast<void* const*>(capsule+0xe0);
        value.filter.controllerVtable=game+0xbfde30;
        value.filter.shapeFlags=reinterpret_cast<WorldCollisionQuery::ShapeFlags>(const_cast<unsigned char*>(physics)+0x7f8a0);
        value.filter.shapeFilter=reinterpret_cast<WorldCollisionQuery::ShapeFilter>(const_cast<unsigned char*>(physics)+0x7ece0);
        value.filter.characterOwner=Character;
        value.filter.playerReference=actorReference;value.filter.bodyVtable=game+0xbfe8a0;
        value.filter.bodyReference=BodyReference;
        value.filter.characterReference=CharacterReference;
        out=value;return true;
    }__except(1){return false;}
}
struct ModelBinding {
    const void* hud=nullptr;const void* model=nullptr;const void* resource=nullptr;const void* visual=nullptr;
    const WeaponCollisionGeometry::Asset* asset=nullptr;
    WeaponCollisionGeometry::Visibility visibility;
};
// Native first-person rendering consumes +80. +C0 is an additional native
// adjustment and is intentionally not a source for visible collision bounds.
inline bool HudBounds(const Context& context,const WeaponCollisionGeometry::Catalogue& catalogue,
    const unsigned char* hud,const unsigned char* owner,ModelBinding& cache,
    const Affine& nativeView,Vec& low,Vec& high){
    __try {
        const auto game=context.game;
#if defined(METRO_NEXTGEN_EXPERIMENTAL)
        if(context.nextGen){
            // NextGen inserts a third matrix at +100. The constructor and
            // component binding move the owner/callback block by +40.
            if(!hud||!owner||(*reinterpret_cast<const void*const*const*>(hud))[3]!=game+0x253da0
                ||*reinterpret_cast<const void*const*>(hud+0x150)!=owner+8)return false;
            const auto component=*reinterpret_cast<const unsigned char*const*>(hud+0x158);
            if((component!=owner+0x5b0&&component!=owner+0x4f0)
                ||*reinterpret_cast<const void*const*>(component+8)!=hud)return false;
        }else
#endif
        if(!hud||!owner||(*reinterpret_cast<const void* const* const*>(hud))[3]!=game+0x26a140
            ||*reinterpret_cast<const void* const*>(hud+0x110)!=owner+8)return false;
        const auto ref=*reinterpret_cast<const unsigned char* const*>(hud+8);if(!ref)return false;
        const auto model=*reinterpret_cast<const unsigned char* const*>(ref);if(!model)return false;
#if defined(METRO_NEXTGEN_EXPERIMENTAL)
        const auto modelMethod=game+(context.nextGen?0xcece0:0xb6270);
        const auto resourceMethod=game+(context.nextGen?0x7b66a0:0x77b730);
#else
        const auto modelMethod=game+0xb6270,resourceMethod=game+0x77b730;
#endif
        if((*reinterpret_cast<const void* const* const*>(model))[1]!=modelMethod)return false;
        const auto resource=*reinterpret_cast<const unsigned char* const*>(model+8);if(!resource)return false;
        if((*reinterpret_cast<const void* const* const*>(resource))[8]!=resourceMethod)return false;
        const auto visual=*reinterpret_cast<const unsigned char* const*>(resource+0x40);if(!visual)return false;
        if(cache.hud!=hud||cache.model!=model||cache.resource!=resource||cache.visual!=visual){
            ModelBinding next;next.hud=hud;next.model=model;next.resource=resource;next.visual=visual;
            const auto token=*reinterpret_cast<const unsigned char* const*>(visual+0x10);if(!token)return false;
            char name[WeaponCollisionGeometry::NameBytes]={};bool terminated=false;
            for(unsigned i=0;i<sizeof(name);++i){unsigned char ch=token[0x14+i];
                if(!ch){terminated=true;break;}if(ch<32||ch>126)return false;
                name[i]=ch=='\\'?'/':char(ch>='A'&&ch<='Z'?ch-'A'+'a':ch);
            }
            if(!terminated)return false;next.asset=catalogue.Find(name);cache=next;
        }
        if(!cache.asset)return false;
        const unsigned bones=resource[0x89];
        const auto skin=*reinterpret_cast<const float* const*>(resource+0x50);if(!skin)return false;
        const auto visible=reinterpret_cast<const std::uint32_t*>(resource+0x10);
        Affine world;const auto matrix=reinterpret_cast<const float*>(hud+0x80);
        for(unsigned r=0;r<3;++r)for(unsigned c=0;c<4;++c)world.m[r*4+c]=matrix[c*4+r];
        const auto parent=Product(nativeView,world);
        return WeaponCollisionGeometry::Bounds(*cache.asset,skin+12,bones,36,visible,parent,low,high,&cache.visibility);
    }__except(1){cache=ModelBinding{};return false;}
}
struct GunBinding {
    ModelBinding models[17];std::uintptr_t identity=0;
#if defined(METRO_NEXTGEN_EXPERIMENTAL)
    const void* weaponReference=nullptr;
#endif
};
#if defined(METRO_NEXTGEN_EXPERIMENTAL)
inline bool GunBoundsNextGen(const Context& context,const WeaponCollisionGeometry::Catalogue& catalogue,
    const Affine& nativeView,GunBinding& cache,Vec& minimum,Vec& maximum){
    __try {
        const auto game=context.game;
        const auto equipment=*reinterpret_cast<const unsigned char*const*>(context.player+0xb70);
        if(!equipment||*reinterpret_cast<const void*const*>(equipment)!=game+0xb2d218
            ||*reinterpret_cast<const unsigned*>(equipment+0xe8)!=1
            ||(*reinterpret_cast<const void*const*const*>(equipment))[0xc8/8]!=game+0x4e3b80)return false;
        const unsigned slot=*reinterpret_cast<const unsigned short*>(equipment+0x6a0);if(!slot||slot>3)return false;
        const unsigned kind=*reinterpret_cast<const unsigned short*>(equipment+(slot-1)*0x1e0+0x100);if(kind>3)return false;
        static const unsigned types[]={1,2,16,6};
        const auto item=*reinterpret_cast<const unsigned char*const*>(equipment+0x38+8*types[kind]);
        if(!item||item[0xaa]!=types[kind])return false;
        // The item constructor receives the complete object's managed anchor.
        // Its getter is an exact -430 adjustor, independent of gun subclass.
        static const unsigned char adjust[]={0x48,0x81,0xe9,0x30,0x04,0,0};
        const auto method=(*reinterpret_cast<const unsigned char*const*const*>(item))[2];
        if(std::memcmp(method,adjust,sizeof(adjust)))return false;
        const auto weapon=item-0x430;
        const auto reference=*reinterpret_cast<const unsigned char*const*>(weapon+0xa0);
        if(!reference||*reinterpret_cast<const void*const*>(item+0x98)!=reference
            ||*reinterpret_cast<const void*const*>(reference)!=weapon+0xa0)return false;
        const auto component=weapon+0x5b0;
        if((*reinterpret_cast<const void*const*const*>(component))[0x80/8]!=game+0x1c2a24)return false;
        const auto hud=*reinterpret_cast<const unsigned char*const*>(component+8);
        if(!HudBounds(context,catalogue,hud,weapon,cache.models[0],nativeView,minimum,maximum))return false;
        const unsigned count=*reinterpret_cast<const unsigned short*>(weapon+0xb92);
        const unsigned capacity=*reinterpret_cast<const unsigned short*>(weapon+0xb90);
        if(count>16||count>capacity)return false;
        const auto attachments=*reinterpret_cast<const unsigned char*const*const*>(weapon+0xb88);
        if(count&&!attachments)return false;
        std::uint64_t identity=14695981039346656037ull;
        const auto mix=[&](const void* p){identity^=reinterpret_cast<std::uintptr_t>(p);identity*=1099511628211ull;};
        mix(weapon);mix(hud);mix(cache.models[0].resource);
        for(unsigned i=0;i<count;++i){const auto member=attachments[i];if(!member)return false;
            const auto child=*reinterpret_cast<const unsigned char*const*>(member+0x4f8);
            mix(member);mix(child);if(!child)continue;
            Vec low,high;if(!HudBounds(context,catalogue,child,member,cache.models[i+1],nativeView,low,high))return false;
            mix(cache.models[i+1].resource);
            minimum={(std::min)(minimum.x,low.x),(std::min)(minimum.y,low.y),(std::min)(minimum.z,low.z)};
            maximum={(std::max)(maximum.x,high.x),(std::max)(maximum.y,high.y),(std::max)(maximum.z,high.z)};
        }
        cache.identity=std::uintptr_t(identity);cache.weaponReference=reference;return true;
    }__except(1){cache=GunBinding{};return false;}
}
#endif
inline bool GunBounds(const Context& context,const WeaponCollisionGeometry::Catalogue& catalogue,
    const unsigned char* hud,const Affine& nativeView,GunBinding& cache,Vec& minimum,Vec& maximum){
#if defined(METRO_NEXTGEN_EXPERIMENTAL)
    if(context.nextGen)return GunBoundsNextGen(context,catalogue,nativeView,cache,minimum,maximum);
#endif
    __try {
        const auto game=context.game;
        const auto equipment=*reinterpret_cast<const unsigned char* const*>(context.player+0xb70);
        if(!equipment||*reinterpret_cast<const unsigned*>(equipment+0xe8)!=1
            ||(*reinterpret_cast<const void* const* const*>(equipment))[0xc8/8]!=game+0x4f70d0)return false;
        const unsigned slot=*reinterpret_cast<const unsigned short*>(equipment+0x6a0);if(!slot||slot>3)return false;
        const unsigned kind=*reinterpret_cast<const unsigned short*>(equipment+(slot-1)*0x1e0+0x100);if(kind>3)return false;
        static const unsigned types[]={1,2,16,6};
        const auto item=*reinterpret_cast<const unsigned char* const*>(equipment+0x38+8*types[kind]);
        if(!item||item[0xaa]!=types[kind])return false;
        const auto can=(*reinterpret_cast<const void* const* const*>(item))[0x2b0/8];
        if(can!=game+0x1ce8c0&&can!=game+0x1d659c)return false;
        const auto weapon=item-0x430;
        if(!HudBounds(context,catalogue,hud,weapon,cache.models[0],nativeView,minimum,maximum))return false;
        const unsigned count=*reinterpret_cast<const unsigned short*>(weapon+0xb82);
        const unsigned capacity=*reinterpret_cast<const unsigned short*>(weapon+0xb80);
        if(count>16||count>capacity)return false;
        const auto attachments=*reinterpret_cast<const unsigned char* const* const*>(weapon+0xb78);
        if(count&&!attachments)return false;
        std::uint64_t identity=14695981039346656037ull;
        const auto mix=[&](const void* p){identity^=reinterpret_cast<std::uintptr_t>(p);identity*=1099511628211ull;};
        mix(weapon);mix(hud);mix(cache.models[0].resource);
        for(unsigned i=0;i<count;++i){const auto member=attachments[i];if(!member)return false;
            const auto child=*reinterpret_cast<const unsigned char* const*>(member+0x4f8);
            // An attachment without a native HUD has no first-person geometry.
            mix(member);mix(child);if(!child)continue;
            Vec low,high;if(!HudBounds(context,catalogue,child,member,cache.models[i+1],nativeView,low,high))return false;
            mix(cache.models[i+1].resource);
            minimum={(std::min)(minimum.x,low.x),(std::min)(minimum.y,low.y),(std::min)(minimum.z,low.z)};
            maximum={(std::max)(maximum.x,high.x),(std::max)(maximum.y,high.y),(std::max)(maximum.z,high.z)};
        }
        cache.identity=std::uintptr_t(identity);return true;
    }__except(1){cache=GunBinding{};return false;}
}
// Always release a successfully acquired native read lock, including an SEH
// fault in guarded engine memory/callbacks. Keep C++ objects in SolveUnlocked
// so this __finally wrapper has no destructor-unwind ambiguity under /EHsc.
template<class Callback> inline bool Locked(const Context& context,Callback& callback){
    bool held=false,result=false;
    __try {
        __try {context.scene.lock(context.scene.object,nullptr,0);held=true;result=callback();}
        __finally {if(held)context.scene.unlock(context.scene.object);}
    }__except(1){result=false;}
    return result;
}
}
