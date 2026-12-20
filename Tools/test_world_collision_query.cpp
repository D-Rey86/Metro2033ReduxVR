#include "../ThirdParty/3Dmigoto/DirectX11/WorldCollisionQuery.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
using namespace WorldCollisionQuery;
static unsigned checks=0;
static void Require(bool value,const char* text){++checks;if(!value){std::fprintf(stderr,"FAIL: %s\n",text);std::exit(1);}}
struct Shape {const void* const* table;std::uint64_t base=0;const void* owner=nullptr;std::uint8_t flags=3;FilterData data;};
static std::uint8_t* Flags(const void* object,std::uint8_t* out){*out=static_cast<const Shape*>(object)->flags;return out;}
static FilterData* Data(const void* object,FilterData* out){*out=static_cast<const Shape*>(object)->data;return out;}
struct ActorReference {const void* controllerType;bool character;std::uint8_t faction=0;bool dead=false;};
struct Controller {const void* const* table;const ActorReference* reference=nullptr;};
static const void* ControllerReference(const void* owner){return static_cast<const Controller*>(owner)->reference;}
struct Body {const void* const* table;const void* reference;};
static const void* BodyReference(const void* owner,const void* type){
    const auto* body=static_cast<const Body*>(owner);
    return body&&body->table==type?body->reference:nullptr;
}
static const void* manipulationReference=nullptr;
static bool Manipulation(const void* reference,unsigned role){return reference==manipulationReference&&role==0;}
static bool CharacterReference(const void* reference,const void* type){
    const auto* actor=static_cast<const ActorReference*>(reference);
    return actor&&actor->character&&actor->controllerType==type;
}
static bool CharacterHostility(const void* player,const void* other){
    return player&&other&&HostileFactions(static_cast<const ActorReference*>(player)->faction,
        static_cast<const ActorReference*>(other)->faction);
}
static bool DeadHuman(const void* reference,const void*){
    return static_cast<const ActorReference*>(reference)->dead;
}
static unsigned sweepCalls=0,lockCalls=0,unlockCalls=0;
static bool bad=false;
static bool nanNormal=false;
static bool zeroFallback=false,retryMissing=false;
static int expectedType=2;
static bool NativeSweep(const void*,const void* geometry,const Transform*,const Vec* direction,float,
    Buffer* buffer,const std::uint16_t* flags,const FilterData* filter,Filter*,const void* cache,float){
    ++sweepCalls;Require(*flags==0x287&&filter->flags==7&&!cache,"query ABI flags and parameters");
    Require(*static_cast<const std::int32_t*>(geometry)==expectedType,"native geometry type is forwarded");
    if(expectedType==3)Require(static_cast<const Box*>(geometry)->half.z==.47f,"native box depth is forwarded");
    buffer->hasBlock=true;buffer->block.actor=buffer;buffer->block.shape=buffer;
    buffer->block.distance=bad?2.f:-.02f;buffer->block.normal={0,1,0};
    if(zeroFallback){
        buffer->block.distance=*flags==0x287?-.495141804f:0;
        buffer->block.normal=*flags==0x287?Vec{0,0,1}:Vec{-direction->x,-direction->y,-direction->z};
        if(*flags==0x287&&retryMissing)buffer->hasBlock=false;
    }
    if(nanNormal){const float n=std::numeric_limits<float>::quiet_NaN();buffer->block.normal={n,n,n};}
    using Final=void(*)(Buffer*);reinterpret_cast<Final>(const_cast<void*>(buffer->vtable[1]))(buffer);
    return true;
}
static void NativeLock(const void*,const char* file,unsigned line){Require(!file&&!line,"native read lock args");++lockCalls;}
static void NativeUnlock(const void*){++unlockCalls;}
static int castCase;
static bool CastSurface(const void*,const Vec* start,const Vec* dir,float distance,Buffer* result,
    const std::uint16_t* flags,const FilterData* data,Filter* filter,const void* cache) {
    Require(*flags==7 && data->flags==7 && !cache && start->x==1 && dir->z==1 && distance==10,"surface query arguments");
    result->block.actor=result->block.shape=result;
    result->block.distance=castCase==1 ? 11.f : 4.f;
    result->hasBlock=castCase!=2;
    filter->faulted=castCase==3;
    return true;
}
int main(){
    const void* shapeTable[34]={};shapeTable[19]=reinterpret_cast<void*>(&Data);shapeTable[33]=reinterpret_cast<void*>(&Flags);
    const void* controllerTable[1]={};
    ActorReference playerReference{controllerTable,true,2},npcReference{controllerTable,true,2};
    Controller player{controllerTable,&playerReference},npc{controllerTable,&npcReference},prop{shapeTable};
    Shape shape{shapeTable};Filter filter;filter.shapeFlags=Flags;filter.shapeFilter=Data;filter.controller=&player;filter.controllerVtable=controllerTable;filter.controllerReference=ControllerReference;
    std::uint16_t flags=7;
    Require(Filter::Pre(&filter,nullptr,&shape,nullptr,&flags)==2,"solid blocks");
    const void* levelGeometryTable[1]={};
    Controller bakedLevelGeometry{levelGeometryTable};
    shape.owner=&bakedLevelGeometry;
    filter.gunRig=true;
    Require(Filter::Pre(&filter,nullptr,&shape,nullptr,&flags)==2,"baked mesh blocks outside the affected level");
    filter.ignoredGunLevelGeometry=levelGeometryTable;
    Require(Filter::Pre(&filter,nullptr,&shape,nullptr,&flags)==0,"selected baked level mesh does not block the gun");
    shape.owner=&prop;
    Require(Filter::Pre(&filter,nullptr,&shape,nullptr,&flags)==2,"placed props keep gun collision in the affected level");
    shape.owner=&bakedLevelGeometry;
    filter.gunRig=false;
    Require(Filter::Pre(&filter,nullptr,&shape,nullptr,&flags)==2,"the baked level mesh still blocks a free hand");
    filter.ignoredGunLevelGeometry=nullptr;
    shape.owner=nullptr;
    shape.flags=6;Require(Filter::Pre(&filter,nullptr,&shape,nullptr,&flags)==0,"trigger excluded");
    shape.flags=2;Require(Filter::Pre(&filter,nullptr,&shape,nullptr,&flags)==0,"query-only shape excluded");
    shape.flags=3;shape.owner=&player;Require(Filter::Pre(&filter,nullptr,&shape,nullptr,&flags)==0,"player excluded by native ownership");
    const void* restrictorTable[1]={};Controller restrictor{restrictorTable};
    filter.restrictorVtable=restrictorTable;shape.owner=&restrictor;shape.data.words[0]=0x8a;
    Require(Filter::Pre(&filter,nullptr,&shape,nullptr,&flags)==0,"solid movement restrictor does not block tracked hands or guns");
    shape.owner=&prop;
    Require(Filter::Pre(&filter,nullptr,&shape,nullptr,&flags)==2,"ordinary geometry with matching filter bits still blocks");
    shape.owner=&restrictor;shape.data.words[0]=0x0a;
    Require(Filter::Pre(&filter,nullptr,&shape,nullptr,&flags)==2,"restrictor exception requires its verified shape flags");
    shape.owner=&npc;shape.data.words[0]=70;
    Require(Filter::Pre(&filter,nullptr,&shape,nullptr,&flags)==2,"NPC blocks ordinary hand or gun");
    filter.eyeHeight=true;
    Require(Filter::Pre(&filter,nullptr,&shape,nullptr,&flags)==0,"height ignores NPC controller");
    shape.owner=&prop;
    Require(Filter::Pre(&filter,nullptr,&shape,nullptr,&flags)==2,"height retains solid props");
    shape.owner=&npc;filter.eyeHeight=false;
    filter.blade=true;Require(Filter::Pre(&filter,nullptr,&shape,nullptr,&flags)==0,"blade NPC exception");
    filter.blade=false;filter.knifeRig=true;
    Require(Filter::Pre(&filter,nullptr,&shape,nullptr,&flags)==0,"knife-holding hand and grip pass NPC controller");
    shape.owner=&prop;Require(Filter::Pre(&filter,nullptr,&shape,nullptr,&flags)==2,"knife rig still collides with category-6 props");
    shape.owner=&npc;filter.knifeRig=false;filter.blade=true;
    npc.reference=nullptr;Require(Filter::Pre(&filter,nullptr,&shape,nullptr,&flags)==2,"native actor ownership is also required");npc.reference=&npcReference;
    shape.owner=&prop;Require(Filter::Pre(&filter,nullptr,&shape,nullptr,&flags)==2,"group alone cannot exempt prop");
    const void* bodyTable[1]={};
    filter.playerReference=&playerReference;filter.bodyVtable=bodyTable;filter.bodyReference=BodyReference;
    Body body{bodyTable,&playerReference};shape.owner=&body;shape.data.words[0]=4;
    Require(Filter::Pre(&filter,nullptr,&shape,nullptr,&flags)==0,"local animated body cannot block the blade");
    filter.blade=false;Require(Filter::Pre(&filter,nullptr,&shape,nullptr,&flags)==0,"local animated body cannot trap a hand or gun");
    body.reference=&npcReference;Require(Filter::Pre(&filter,nullptr,&shape,nullptr,&flags)==2,"nonlocal body collision is preserved");
    filter.eyeHeight=true;
    Require(Filter::Pre(&filter,nullptr,&shape,nullptr,&flags)==2,"height keeps unidentified bodies solid");
    filter.characterReference=CharacterReference;
    Require(Filter::Pre(&filter,nullptr,&shape,nullptr,&flags)==0,"height ignores verified NPC limbs");
    filter.eyeHeight=false;
    filter.blade=true;Require(Filter::Pre(&filter,nullptr,&shape,nullptr,&flags)==0,"blade passes verified NPC animated body parts");
    filter.blade=false;Require(Filter::Pre(&filter,nullptr,&shape,nullptr,&flags)==2,"hands and guns still collide with NPC body parts");
    filter.deadHuman=DeadHuman;
    npcReference.dead=true;
    Require(Filter::Pre(&filter,nullptr,&shape,nullptr,&flags)==0,"dead human body parts are excluded from hand contact");
    shape.owner=&npc;shape.data.words[0]=6;
    Require(Filter::Pre(&filter,nullptr,&shape,nullptr,&flags)==0,"dead human controller is excluded");
    npcReference.dead=false;
    Require(Filter::Pre(&filter,nullptr,&shape,nullptr,&flags)==2,"living human controller still blocks");
    shape.owner=&body;shape.data.words[0]=4;
    Require(Filter::Pre(&filter,nullptr,&shape,nullptr,&flags)==2,"living human body parts still block");
    filter.deadHuman=nullptr;
    filter.knifeRig=true;
    Require(Filter::Pre(&filter,nullptr,&shape,nullptr,&flags)==0,"knife-holding hand and grip pass verified NPC body parts");
    npcReference.character=false;
    Require(Filter::Pre(&filter,nullptr,&shape,nullptr,&flags)==2,"knife rig retains animated-prop collision");
    npcReference.character=true;filter.knifeRig=false;
    filter.blade=true;npcReference.character=false;
    Require(Filter::Pre(&filter,nullptr,&shape,nullptr,&flags)==2,"non-character animated props block the blade");npcReference.character=true;
    npcReference.controllerType=shapeTable;
    Require(Filter::Pre(&filter,nullptr,&shape,nullptr,&flags)==2,"NPC body exception requires the concrete character controller");npcReference.controllerType=controllerTable;
    body.reference=&playerReference;body.table=shapeTable;
    Require(Filter::Pre(&filter,nullptr,&shape,nullptr,&flags)==2,"local reference alone cannot exempt an unknown shape owner");
    filter.blade=false;filter.knifeRig=false;
    body.table=bodyTable;body.reference=&npcReference;
    filter.characterHostility=CharacterHostility;
    filter.gunRig=true;
    Require(Filter::Pre(&filter,nullptr,&shape,nullptr,&flags)==2,"allied body parts still block the gun");
    npcReference.faction=1;
    Require(Filter::Pre(&filter,nullptr,&shape,nullptr,&flags)==0,"hostile animated body parts do not block the gun");
    filter.gunRig=false;
    Require(Filter::Pre(&filter,nullptr,&shape,nullptr,&flags)==2,"hostile animated body parts still block free hands");
    filter.gunRig=true;shape.owner=&npc;shape.data.words[0]=6;
    Require(Filter::Pre(&filter,nullptr,&shape,nullptr,&flags)==0,"hostile character capsule does not block the gun");
    npcReference.faction=0;
    Require(Filter::Pre(&filter,nullptr,&shape,nullptr,&flags)==2,"neutral character capsule still blocks the gun");
    npcReference.faction=5;
    Require(Filter::Pre(&filter,nullptr,&shape,nullptr,&flags)==0,"always-hostile faction does not block the gun");
    filter.characterHostility=nullptr;
    Require(Filter::Pre(&filter,nullptr,&shape,nullptr,&flags)==2,"an unverified hostility predicate preserves collision");
    shape.owner=&prop;
    Require(Filter::Pre(&filter,nullptr,&shape,nullptr,&flags)==2,"a non-character category-6 prop still blocks the gun");
    filter.gunRig=false;shape.owner=&body;npcReference.faction=2;
    ActorReference turretReference{nullptr,false};body.table=static_cast<const void* const*>(filter.bodyVtable);body.reference=&turretReference;
    manipulationReference=&turretReference;filter.manipulation=Manipulation;filter.manipulationRole=0;
    Require(Filter::Pre(&filter,nullptr,&shape,nullptr,&flags)==0,"qualified handle contact excludes only the manipulated native body");
    filter.manipulationRole=2;
    Require(Filter::Pre(&filter,nullptr,&shape,nullptr,&flags)==2,"gun rig cannot inherit a hand manipulation exception");
    filter.manipulationRole=0;body.reference=&npcReference;
    Require(Filter::Pre(&filter,nullptr,&shape,nullptr,&flags)==2,"nearby NPC keeps collision while a turret handle is manipulated");
    body.reference=&turretReference;filter.manipulation=nullptr;
    Require(Filter::Pre(&filter,nullptr,&shape,nullptr,&flags)==2,"releasing manipulation restores the turret body blocker");
    filter.playerReference=nullptr;filter.bodyReference=nullptr;filter.blade=true;
    shape.owner=&npc;shape.data.words[0]=0;Require(Filter::Pre(&filter,nullptr,&shape,nullptr,&flags)==2,"controller-shaped owner alone cannot exempt prop");
    filter.playerShape=&shape;Require(Filter::Pre(&filter,nullptr,&shape,nullptr,&flags)==0,"explicit player shape excluded");filter.playerShape=nullptr;
    const void* unknown[34]={};shape.table=unknown;
    Require(Filter::Pre(&filter,nullptr,&shape,nullptr,&flags)==0&&filter.faulted,"unknown ABI invalidates query");shape.table=shapeTable;
    const void* sceneTable[99]={};sceneTable[87]=reinterpret_cast<void*>(&NativeSweep);sceneTable[97]=reinterpret_cast<void*>(&NativeLock);sceneTable[98]=reinterpret_cast<void*>(&NativeUnlock);
    struct Object {const void* const* table;} object{sceneTable};
    Scene scene;scene.object=&object;scene.sweep=NativeSweep;scene.lock=NativeLock;scene.unlock=NativeUnlock;
    Require(scene.Valid(),"supported scene table");
    Capsule capsule;capsule.radius=.04f;Transform pose;Hit hit;bool blocked=false;
    {ReadScope scope(scene);
        Require(Query(scene,filter,capsule,pose,{0,-1,0},0,0,hit,blocked)&&blocked&&hit.distance==-.02f,"zero-distance signed overlap survives ABI");
        bad=true;Require(!Query(scene,filter,capsule,pose,{0,-1,0},1,0,hit,blocked),"out-of-range result rejected");bad=false;
        nanNormal=true;const auto ambiguous=Query(scene,filter,capsule,pose,{0,-1,0},0,0,hit,blocked);
        Require(!ambiguous&&ambiguous.ambiguousOverlap,"coincident signed MTD is distinguished without accepting its NaN normal");
        Require(!Query(scene,filter,capsule,pose,{0,-1,0},1,0,hit,blocked).ambiguousOverlap,"ordinary invalid sweep cannot invoke overlap recovery");nanNormal=false;
        zeroFallback=true;auto calls=sweepCalls;
        auto recovered=Query(scene,filter,capsule,pose,{1,0,0},0,0,hit,blocked,2);
        Require(recovered&&blocked&&recovered.cost==1&&sweepCalls==calls+1&&hit.distance==-.495141804f&&hit.normal.z==1,"both-sided overlap returns measured MTD with one query");
        calls=sweepCalls;recovered=Query(scene,filter,capsule,pose,{1,0,0},0,0,hit,blocked,1);
        Require(recovered&&blocked&&recovered.cost==1&&sweepCalls==calls+1,"one remaining query suffices for measured overlap");
        retryMissing=true;calls=sweepCalls;recovered=Query(scene,filter,capsule,pose,{1,0,0},0,0,hit,blocked,2);
        Require(recovered&&!blocked&&recovered.cost==1&&sweepCalls==calls+1,"clear both-sided query does not repeat the same query");retryMissing=false;zeroFallback=false;
        calls=sweepCalls;recovered=Query(scene,filter,capsule,pose,{1,0,0},0,0,hit,blocked,2);
        Require(recovered&&blocked&&recovered.cost==1&&sweepCalls==calls+1&&hit.distance==-.02f,"defined signed overlaps do not add a query or change normal");
        Box box;box.half={.08f,.12f,.47f};expectedType=3;calls=sweepCalls;
        Require(Query(scene,filter,box,pose,{0,-1,0},0,0,hit,blocked)&&blocked&&sweepCalls==calls+1,
            "box uses the same guarded native sweep");
        box.half.z=0;Require(!Query(scene,filter,box,pose,{0,-1,0},0,0,hit,blocked)&&sweepCalls==calls+1,
            "a degenerate box avoids a native call");
        expectedType=2;
        const auto before=sweepCalls;
        Require(!Query(scene,filter,capsule,pose,{0,-2,0},1,0,hit,blocked)&&sweepCalls==before,"invalid direction avoids native call");
        pose.q[3]=2;Require(!Query(scene,filter,capsule,pose,{0,-1,0},1,0,hit,blocked)&&sweepCalls==before,"invalid orientation avoids native call");
    }
    Require(lockCalls==1&&unlockCalls==1,"one lock covers multiple queries");
    float depth=0;
    auto sample=[&](){return FirstSurface(scene,CastSurface,filter,{1,0,0},{0,0,1},10,depth);};
    Require(!sample()&&lockCalls==1,"unrecognized scene query is skipped");
    sceneTable[86]=reinterpret_cast<void*>(&CastSurface);
    Require(sample()&&depth==4,"first surface depth");
    for(castCase=1;castCase<=3;++castCase)Require(!sample(),"discard out of range, absent and invalid hits");
    Require(!FirstSurface(scene,CastSurface,filter,{1,0,0},{0,0,2},10,depth),"reject non-unit surface ray");
    Require(lockCalls==5&&unlockCalls==5,"one read lock per valid request");
    // Independent raw-byte fixture for the observed x64 callback offsets.
    Buffer buffer;unsigned char bytes[96]={};
    const float position[]={11,12,13},normal[]={0,0,1},distance=-.125f;
    std::memcpy(bytes+36,position,12);std::memcpy(bytes+48,normal,12);std::memcpy(bytes+60,&distance,4);bytes[72]=1;
    std::memcpy(&buffer,bytes,sizeof(bytes));
    Require(buffer.hasBlock&&buffer.block.position.y==12&&buffer.block.normal.z==1&&buffer.block.distance==-.125f,"measured byte fixture decodes correctly");
    std::printf("PASS: native world query %u checks\n",checks);return 0;
}
