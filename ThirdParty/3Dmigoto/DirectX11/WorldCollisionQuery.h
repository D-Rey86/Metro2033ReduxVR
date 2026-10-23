#pragma once
#include <cstddef>
#include <cstdint>
#include <cmath>
#include <limits>

// The supported x64 PhysX 3.3.1 consumer ABI, independently checked against
// Metro's calls and live guarded sweep/initial-overlap controls. This is not
// an assumed newer SDK layout. The engine owns the scene and every actor.
namespace WorldCollisionQuery {
struct Vec { float x=0,y=0,z=0; };
struct Transform { float q[4]={0,0,0,1}; Vec p; };
struct Capsule { std::int32_t type=2; float radius=0,halfHeight=0; };
struct FilterData { std::uint32_t words[4]={}; std::uint16_t flags=7; std::uint8_t client=0,pad=0; };
struct Hit {
    void* actor=nullptr; void* shape=nullptr;
    std::uint32_t face=~0u,basePadding=0;
    std::uint16_t flags=0,padding=0;
    Vec position,normal;
    float distance=(std::numeric_limits<float>::max)();
    std::uint32_t tailPadding[2]={};
};
struct Buffer {
    const void* const* vtable;
    Hit block;
    bool hasBlock=false;
    std::uint8_t padding[7]={};
    Hit* touches=nullptr;
    std::uint32_t capacity=0,count=0;
    static bool Touches(Buffer*,const Hit*,std::uint32_t) { return false; }
    static void Finalize(Buffer*) {}
    Buffer() : vtable(Table()) {}
private:
    static const void* const* Table() {
        static const void* table[]={reinterpret_cast<const void*>(&Touches),
            reinterpret_cast<const void*>(&Finalize),reinterpret_cast<const void*>(&Finalize)};
        return table;
    }
};
static_assert(sizeof(void*)==8,"The measured scene-query ABI is x64 only");
static_assert(sizeof(Transform)==28&&sizeof(Capsule)==12&&sizeof(FilterData)==20,"Query inputs changed");
static_assert(sizeof(Hit)==64&&offsetof(Hit,flags)==24&&offsetof(Hit,position)==28
    &&offsetof(Hit,normal)==40&&offsetof(Hit,distance)==52,"Query hit ABI changed");
static_assert(sizeof(Buffer)==96&&offsetof(Buffer,block)==8&&offsetof(Buffer,hasBlock)==0x48
    &&offsetof(Buffer,touches)==0x50&&offsetof(Buffer,count)==0x5c,"Query callback ABI changed");

using ShapeFlags = std::uint8_t* (*)(const void*,std::uint8_t*);
using ShapeFilter = FilterData* (*)(const void*,FilterData*);
using CharacterOwner = bool (*)(const void*);
using BodyReferenceFn = const void* (*)(const void*,const void*);
using CharacterReferenceFn = bool (*)(const void*,const void*);
struct Filter {
    const void* const* vtable;
    void* controller=nullptr;
    void* playerShape=nullptr;
    const void* controllerVtable=nullptr;
    ShapeFlags shapeFlags=nullptr;
    ShapeFilter shapeFilter=nullptr;
    CharacterOwner characterOwner=nullptr;
    const void* playerReference=nullptr;
    const void* bodyVtable=nullptr;
    BodyReferenceFn bodyReference=nullptr;
    CharacterReferenceFn characterReference=nullptr;
    bool blade=false,knifeRig=false,faulted=false;
    Filter() : vtable(Table()) {}
    static int Pre(Filter* self,const void*,const void* shape,const void*,std::uint16_t*) {
        if(!shape||!self->shapeFlags||!self->shapeFilter){self->faulted=true;return 0;}
        const auto table=*static_cast<const void* const* const*>(shape);
        if(!table||table[33]!=reinterpret_cast<const void*>(self->shapeFlags)
            ||table[19]!=reinterpret_cast<const void*>(self->shapeFilter)){
            self->faulted=true;return 0;
        }
        std::uint8_t flags=0;
        if(self->shapeFlags(shape,&flags)!=&flags){self->faulted=true;return 0;}
        // Query-only shapes include Metro trigger volumes. Physical solids,
        // including dynamic/kinematic props, retain their own simulation flag.
        if(!(flags&1)||(flags&4))return 0;
        const void* owner=*reinterpret_cast<const void* const*>(static_cast<const std::uint8_t*>(shape)+16);
        if(shape==self->playerShape||(self->controller&&owner==self->controller))return 0;
        // Native animated body parts have separate shapes/userData from the
        // character controller. Exclude only the concrete body-part type whose
        // managed actor reference is the current local player's reference.
        const auto body=self->bodyReference?self->bodyReference(owner,self->bodyVtable):nullptr;
        if(body&&body==self->playerReference)return 0;
        // The complete knife-holding rig must pass NPCs: a hand/grip blocker
        // otherwise holds back the shared parent and prevents blade entry.
        // Free hands and guns retain ordinary character collision.
        // A concrete body-part type alone does not identify a character: its
        // managed actor must round-trip to a native character controller.
        if((self->blade||self->knifeRig)&&body&&self->characterReference
            &&self->characterReference(body,self->controllerVtable))return 0;
        if((self->blade||self->knifeRig)&&owner&&self->controllerVtable){
            FilterData data;
            if(self->shapeFilter(shape,&data)!=&data){self->faulted=true;return 0;}
            // Metro's category-6 physical controller owns its shape through
            // userData. Require its concrete engine type as well as the group;
            // ordinary dynamic props must never become an NPC exception.
            if((data.words[0]&31)==6&&*static_cast<const void* const*>(owner)==self->controllerVtable
                &&self->characterOwner&&self->characterOwner(owner))return 0;
        }
        return 2; // Closest blocking solid; no touch collection or actor mutation.
    }
    static int Post(Filter*,const void*,const Hit*) { return 2; }
    static void Destroy(Filter*) {}
private:
    static const void* const* Table() {
        static const void* table[]={reinterpret_cast<const void*>(&Pre),
            reinterpret_cast<const void*>(&Post),reinterpret_cast<const void*>(&Destroy)};
        return table;
    }
};
using Sweep = bool (*)(const void*,const Capsule*,const Transform*,const Vec*,float,
    Buffer*,const std::uint16_t*,const FilterData*,Filter*,const void*,float);
using Lock = void (*)(const void*,const char*,unsigned);
using Unlock = void (*)(const void*);
struct Scene {
    const void* object=nullptr;
    Sweep sweep=nullptr;
    Lock lock=nullptr;
    Unlock unlock=nullptr;
    bool Valid() const {
        if(!object||!sweep||!lock||!unlock)return false;
        const auto table=*static_cast<const void* const* const*>(object);
        return table&&table[87]==reinterpret_cast<const void*>(sweep)
            &&table[97]==reinterpret_cast<const void*>(lock)&&table[98]==reinterpret_cast<const void*>(unlock);
    }
};
struct ReadScope {
    const Scene& scene;
    explicit ReadScope(const Scene& value) : scene(value) { scene.lock(scene.object,nullptr,0); }
    ~ReadScope() { scene.unlock(scene.object); }
    ReadScope(const ReadScope&)=delete;
    ReadScope& operator=(const ReadScope&)=delete;
};
inline bool Finite(Vec a) { return std::isfinite(a.x)&&std::isfinite(a.y)&&std::isfinite(a.z); }
struct Answer {
    bool valid,ambiguousOverlap;
    unsigned cost;bool budgetLimited;
    Answer(bool ok=false,bool ambiguous=false,unsigned queries=1,bool exhausted=false)
        :valid(ok),ambiguousOverlap(ambiguous),cost(queries),budgetLimited(exhausted){}
    operator bool()const{return valid;}
};
// The caller already holds one read lock for the entire solve. No allocation,
// logging, runtime lookup, cache search or repeated lock per proxy/query.
inline Answer Query(const Scene& scene,Filter& filter,const Capsule& capsule,
    const Transform& pose,Vec direction,float distance,float inflation,Hit& hit,bool& blocked,unsigned budget=1) {
    blocked=false;
    const float length=direction.x*direction.x+direction.y*direction.y+direction.z*direction.z;
    if(!budget||!Finite(pose.p)||!Finite(direction)||!std::isfinite(length)||std::fabs(length-1)>1.e-3f
        ||!std::isfinite(distance)||distance<0||!std::isfinite(inflation)||inflation<0
        ||capsule.type!=2||!std::isfinite(capsule.radius)||capsule.radius<=0
        ||!std::isfinite(capsule.halfHeight)||capsule.halfHeight<0)return false;
    float norm=0;for(float x:pose.q){if(!std::isfinite(x))return false;norm+=x*x;}
    if(std::fabs(norm-1)>1.e-3f)return false;
    Buffer buffer;
    // MTD requests signed penetration/normal for starting overlaps. Never set
    // ASSUME_NO_INITIAL_OVERLAP: hands can start inside a moving prop or wall.
    const std::uint16_t flags=0x207;
    const FilterData data;
    filter.faulted=false;
    scene.sweep(scene.object,&capsule,&pose,&direction,distance,&buffer,&flags,&data,&filter,nullptr,inflation);
    if(filter.faulted||buffer.count||buffer.touches||buffer.capacity)return false;
    if(!buffer.hasBlock)return true;
    hit=buffer.block;
    const float normal=hit.normal.x*hit.normal.x+hit.normal.y*hit.normal.y+hit.normal.z*hit.normal.z;
    if(!hit.actor||!hit.shape||!std::isfinite(hit.distance))return false;
    // This runtime returns a signed depth but a NaN normal for coincident
    // capsule axes. Keep that distinguishable from a native/ABI failure.
    if(!Finite(hit.normal))return Answer(false,hit.distance<0&&distance==0&&inflation==0
        &&std::isnan(hit.normal.x)&&std::isnan(hit.normal.y)&&std::isnan(hit.normal.z));
    if(std::fabs(normal-1)>1.e-2f||hit.distance>distance+1.e-3f)return false;
    blocked=true;
    // Metro's one-sided world meshes can report an initial overlap with zero
    // depth and the fallback -sweepDirection normal even with MTD requested.
    // That is not a usable surface normal: it can block every withdrawal.
    // Retry only that uninflated overlap, using the same scene/filter/pose.
    // Both-sided MTD supplies a measured escape; ordinary sweeps stay unchanged.
    const float opposing=hit.normal.x*direction.x+hit.normal.y*direction.y+hit.normal.z*direction.z;
    if(budget>1&&distance==0&&inflation==0&&hit.distance==0&&opposing<-.99999f){
        Buffer retry;const std::uint16_t recoveryFlags=0x287;
        filter.faulted=false;
        scene.sweep(scene.object,&capsule,&pose,&direction,0,&retry,&recoveryFlags,&data,&filter,nullptr,0);
        if(filter.faulted||retry.count||retry.touches||retry.capacity)return Answer(false,false,2);
        if(retry.hasBlock){
            const auto& recovered=retry.block;
            const float recoveredNorm=recovered.normal.x*recovered.normal.x+recovered.normal.y*recovered.normal.y+recovered.normal.z*recovered.normal.z;
            if(!recovered.actor||!recovered.shape||!std::isfinite(recovered.distance)
                ||!Finite(recovered.normal)||std::fabs(recoveredNorm-1)>1.e-2f||recovered.distance>1.e-3f)
                return Answer(false,false,2);
            // An unavailable MTD keeps the original conservative contact.
            if(recovered.distance<0)hit=recovered;
        }
        return Answer(true,false,2);
    }
    return true;
}
}
