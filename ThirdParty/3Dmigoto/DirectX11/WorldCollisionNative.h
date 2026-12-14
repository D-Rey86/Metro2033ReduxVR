#pragma once
#include <windows.h>
#include "WeaponCollisionGeometry.h"
#include "WorldCollisionRig.h"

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
inline const void* ControllerReference(const void* owner){
    if(!owner)return nullptr;
    __try {
        // The native CCT base constructor stores the actor's managed reference
        // at +80. Both live non-local humanoids and the local player round-trip
        // through actor+4F8 -> wrapper+8 to this exact controller. Ordinary
        // rigid props have a different concrete type and never enter this read.
        const auto c=static_cast<const unsigned char*>(owner);
        const auto reference=*reinterpret_cast<const unsigned char* const*>(c+0x80);if(!reference)return nullptr;
        const auto object=*reinterpret_cast<const unsigned char* const*>(reference);if(!object)return nullptr;
        const auto actor=object-0xa0;
        const auto wrapper=*reinterpret_cast<const unsigned char* const*>(actor+0x4f8);
        return wrapper&&*reinterpret_cast<const void* const*>(wrapper+8)==owner?reference:nullptr;
    }__except(1){return nullptr;}
}
inline bool CharacterHostility(const void* playerReference,const void* otherReference){
    if(!playerReference||!otherReference||playerReference==otherReference)return false;
    __try {
        const auto player=*static_cast<const unsigned char*const*>(playerReference);
        const auto other=*static_cast<const unsigned char*const*>(otherReference);
        // The native hostility predicate reads friend_type at actor+321 after
        // resolving the target actor. The managed references point to actor+A0.
        return player&&other&&WorldCollisionQuery::HostileFactions(player[0x281],other[0x281]);
    }__except(1){return false;}
}
inline std::uintptr_t MaximumUserAddress(){
    static const auto maximum=[] {
        SYSTEM_INFO system{};
        GetNativeSystemInfo(&system);
        return reinterpret_cast<std::uintptr_t>(system.lpMaximumApplicationAddress);
    }();
    return maximum;
}
inline bool CharacterReference(const void* reference,const void* controllerType){
    if(!reference||!controllerType)return false;
    __try {
        const auto object=*static_cast<const unsigned char*const*>(reference);if(!object)return false;
        const auto actor=object-0xa0;
        const auto game=static_cast<const unsigned char*>(controllerType)-0xbfde30;
        if(*reinterpret_cast<const void*const*>(actor)==game+0xa102c0)return false;
        const auto wrapper=*reinterpret_cast<const unsigned char*const*>(actor+0x4f8);
        // Ordinary props can store a flag at the actor's controller slot.
        // Windows does not map the lowest 64 KiB into user processes.
        const auto address=reinterpret_cast<std::uintptr_t>(wrapper);
        if(address<0x10000||address>MaximumUserAddress()||address%alignof(void*))return false;
        const auto controller=*reinterpret_cast<const unsigned char*const*>(wrapper+8);
        return controller&&*reinterpret_cast<const void*const*>(controller)==controllerType
            &&*reinterpret_cast<const void*const*>(controller+0x80)==reference;
    }__except(1){return false;}
}
template<std::size_t N>
inline bool ModelPrefix(const unsigned char* name,const char (&prefix)[N]){
    return name&&*reinterpret_cast<const std::uint32_t*>(name+0xc)>=N-1
        &&!std::memcmp(name+0x14,prefix,N-1);
}
inline bool DeadHuman(const void* reference,const void* bodyType){
    if(!reference||!bodyType)return false;
    __try {
        const auto game=static_cast<const unsigned char*>(bodyType)-0xbfe8a0;
        const auto payload=*static_cast<const unsigned char*const*>(reference);
        if(!payload||*reinterpret_cast<const void*const*>(payload)!=reference)return false;
        const auto actor=payload-0xa0;
        const auto type=*reinterpret_cast<const void*const*>(actor);
        const bool npc=type==game+0xa2a220;
        if(!npc&&type!=game+0xa102c0)return false;
        if(npc){
            const auto health=*reinterpret_cast<const float*>(actor+0x308);
            if(!std::isfinite(health)||health>0)return false;
        }
        const auto visual=*reinterpret_cast<const unsigned char*const*>(actor+0x100);
        if(!visual||*reinterpret_cast<const void*const*>(visual)!=game+0xc0c310)return false;
        const auto name=*reinterpret_cast<const unsigned char*const*>(visual+0x70);
        if(npc)return ModelPrefix(name,"dynamic\\human\\");
        // Authored bodies use the ordinary entity vtable and have no actor
        // life state. Their dedicated model families identify the corpse.
        return ModelPrefix(name,"dynamic\\human\\chr_corpse\\")
            ||ModelPrefix(name,"dynamic\\objects\\body_parts\\act34_skeleton")
            ||ModelPrefix(name,"dynamic\\objects\\body_parts\\skeleton_cloth");
    }__except(1){return false;}
}
inline bool SupportsDeadHumans(const unsigned char* game){
    static const unsigned char healthSignature[]={0xf3,0x41,0x0f,0x10,0x18,0x0f,0x28,0xd3,
        0xf3,0x0f,0x5c,0x52,0x14,0xf3,0x41,0x0f,0x11,0x10};
    return *reinterpret_cast<const void*const*>(game+0xa2a220+0xf8)==game+0x277290
        &&*reinterpret_cast<const void*const*>(game+0xa102c0+0xf8)==game+0x233090
        &&!std::memcmp(game+0x233940,healthSignature,sizeof(healthSignature));
}
struct Context {
    const unsigned char* game=nullptr;const unsigned char* physics=nullptr;
    const unsigned char* player=nullptr;void* controller=nullptr;void* capsule=nullptr;
    WorldCollisionQuery::Scene scene;WorldCollisionQuery::Filter filter;
};
// Call under the same SEH guard as the other native HUD reads.
inline const unsigned char* BoundLocalPlayer(const unsigned char* root,const unsigned char*& reference){
    const auto holder=root?*reinterpret_cast<const unsigned char* const*>(root+0x38):nullptr;
    reference=holder?*reinterpret_cast<const unsigned char* const*>(holder+0xa0):nullptr;
    const auto actor=reference?*reinterpret_cast<const unsigned char* const*>(reference):nullptr;
    if(!actor)return nullptr;
    const auto player=actor-0xa0;
    return *reinterpret_cast<const unsigned char* const*>(player+0xa0)==reference
        &&*reinterpret_cast<const void* const*>(reference)==player+0xa0?player:nullptr;
}
inline bool ReadWeaponContext(Context& out,const unsigned char* game){
    if(!game)return false;
    __try {
        static const unsigned char signature[]={0x48,0x89,0x5c,0x24,0x20,0x55,0x48,0x83,0xec,0x40};
        if(std::memcmp(game+0x1fcaa0,signature,sizeof(signature)))return false;
        const unsigned char* reference=nullptr;
        const auto player=BoundLocalPlayer(*reinterpret_cast<const unsigned char* const*>(game+0xd01ea8),reference);
        if(!player)return false;
        out={};out.game=game;out.player=player;return true;
    }__except(1){return false;}
}
inline bool Read(Context& out,const unsigned char* game,const unsigned char* physics){
    if(!game||!physics)return false;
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
        const unsigned char* actorReference=nullptr;
        const auto p=BoundLocalPlayer(root,actorReference);if(!p)return false;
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
        value.filter.controllerReference=ControllerReference;
        value.filter.playerReference=actorReference;value.filter.bodyVtable=game+0xbfe8a0;
        value.filter.bodyReference=BodyReference;
        value.filter.characterReference=CharacterReference;
        // The level loader reads the connected level name from this field.
        // Depository's baked mesh can wedge the gun out in open space. Keep
        // the other collision owners, independent hands and native game
        // physics active, and limit the exception to this connected level.
        static const unsigned char levelNameRead[]={
            0x48,0x8b,0x05,0x64,0xe7,0x5e,0x00,0x48,0x8b,0x80,0x30,0x01,0x00,0x00
        };
        if(!std::memcmp(game+0x71373d,levelNameRead,sizeof(levelNameRead))){
            const auto level=*reinterpret_cast<const unsigned char*const*>(root+0x130);
            static constexpr char depository[]="2033\\l26_depository";
            if(level&&*reinterpret_cast<const std::uint32_t*>(level+0xc)==sizeof(depository)-1
                &&!std::memcmp(level+0x14,depository,sizeof(depository)-1))
                value.filter.ignoredGunLevelGeometry=game+0xbfbfd0;
        }
        if(SupportsDeadHumans(game))value.filter.deadHuman=DeadHuman;
        static const unsigned char hostilitySignature[]={
            0x0f,0xb6,0x88,0x21,0x03,0,0,0x0f,0xb6,0x83,0x21,0x03,0,0,
            0x84,0xc9,0x74,0x1c,0x84,0xc0,0x74,0x18,0x80,0xf9,0x05,0x74,0x08,
            0x3c,0x05,0x74,0x04,0x3a,0xc8,0x74,0x0b
        };
        if(!std::memcmp(game+0x235ac4,hostilitySignature,sizeof(hostilitySignature)))
            value.filter.characterHostility=CharacterHostility;
        // This owner callback binds the shape user data and assigns group 10
        // (group 5 for trigger shapes) in the supported native restrictor.
        const auto restrictorType=reinterpret_cast<const void* const*>(game+0xbfafa0);
        static const unsigned char restrictorSignature[]={0x40,0x53,0x48,0x83,0xec,0x40,0x48,0x8b,0x02};
        if(restrictorType[6]==game+0x731760
            &&!std::memcmp(game+0x731760,restrictorSignature,sizeof(restrictorSignature)))
            value.filter.restrictorVtable=restrictorType;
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
inline bool BindHud(const Context& context,const WeaponCollisionGeometry::Catalogue& catalogue,
    const unsigned char* hud,const unsigned char* owner,ModelBinding& cache,
    const Affine* nativeView,Vec& low,Vec& high,const std::uint32_t* excludedBones=nullptr,const float* overrideSkin=nullptr,unsigned overrideBones=0){
    __try {
        const auto game=context.game;
        const auto table=hud?*reinterpret_cast<const void* const* const*>(hud):nullptr;
        if(!table||!owner||table[3]!=game+0x26a140
            ||*reinterpret_cast<const void* const*>(hud+0x110)!=owner+8)return false;
        const auto ref=*reinterpret_cast<const unsigned char* const*>(hud+8);if(!ref)return false;
        const auto model=*reinterpret_cast<const unsigned char* const*>(ref);if(!model)return false;
        if((*reinterpret_cast<const void* const* const*>(model))[1]!=game+0xb6270)return false;
        const auto resource=*reinterpret_cast<const unsigned char* const*>(model+8);if(!resource)return false;
        if((*reinterpret_cast<const void* const* const*>(resource))[8]!=game+0x77b730)return false;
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
        if(!nativeView)return true;
        const unsigned bones=resource[0x89];
        if(overrideSkin&&bones!=overrideBones)return false;
        const auto skin=*reinterpret_cast<const float* const*>(resource+0x50);if(!skin)return false;
        const auto visible=reinterpret_cast<const std::uint32_t*>(resource+0x10);
        std::uint32_t selected[4];if(excludedBones)for(unsigned i=0;i<4;++i)selected[i]=visible[i]&~excludedBones[i];
        Affine world;const auto matrix=reinterpret_cast<const float*>(hud+0x80);
        for(unsigned r=0;r<3;++r)for(unsigned c=0;c<4;++c)world.m[r*4+c]=matrix[c*4+r];
        const auto parent=Product(*nativeView,world);
        return WeaponCollisionGeometry::Bounds(*cache.asset,overrideSkin?overrideSkin:skin+12,bones,overrideSkin?12u:36u,excludedBones?selected:visible,parent,low,high,&cache.visibility);
    }__except(1){cache=ModelBinding{};return false;}
}
struct AttachmentSkin {const void* hud=nullptr;float skin[12]={};};
struct GunBinding {
    ModelBinding models[17];std::uintptr_t identity=0;
};
inline bool BindGun(const Context& context,const WeaponCollisionGeometry::Catalogue& catalogue,
    const unsigned char* hud,const Affine* nativeView,GunBinding& cache,Vec& minimum,Vec& maximum,
    const void* excludedAttachment=nullptr,const std::uint32_t* excludedRootBones=nullptr,const float* overrideRootSkin=nullptr,unsigned overrideRootBones=0,
    const AttachmentSkin* attachmentSkins=nullptr,unsigned attachmentCount=0){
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
        const auto weapon=item-0x430;
        // The native Flamethrower has its own item method. Admit that method
        // only with the measured Flamethrower weapon class.
        const bool flame=can==game+0x1ce894&&*reinterpret_cast<const void* const*>(weapon)==game+0xa6f4b0;
        if(can!=game+0x1ce8c0&&can!=game+0x1d659c&&!flame)return false;
        if(!BindHud(context,catalogue,hud,weapon,cache.models[0],nativeView,minimum,maximum,excludedRootBones,overrideRootSkin,overrideRootBones))return false;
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
            mix(member);mix(child);
            if(!child){
                // Reload geometry reads this same slot. An earlier model can
                // have a visible child at a now HUD-less attachment index.
                if(cache.models[i+1].hud)cache.models[i+1]=ModelBinding{};
                continue;
            }
            const float* overrideChild=nullptr;
            for(unsigned j=0;j<attachmentCount;++j)if(child==attachmentSkins[j].hud){overrideChild=attachmentSkins[j].skin;break;}
            Vec low,high;if(!BindHud(context,catalogue,child,member,cache.models[i+1],nativeView,low,high,nullptr,overrideChild,overrideChild?1u:0u))return false;
            mix(cache.models[i+1].resource);
            if(!nativeView||child==excludedAttachment)continue;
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
