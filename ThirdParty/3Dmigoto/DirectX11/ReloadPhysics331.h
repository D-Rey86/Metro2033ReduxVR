#pragma once
#include <cstdint>
#include <cstring>
#include <cstddef>
// Narrow, measured x64 3.3.1 consumer ABI. No third-party SDK headers.
// Every called vtable slot was checked against compiled interface wrappers and
// the installed Legacy library. This interface is not a generic PhysX binding.
namespace ReloadPhysics331 {
struct Vec{float x=0,y=0,z=0;};
struct Pose{float q[4]={0,0,0,1};Vec p;};
struct Scale{float length=1,mass=1000,speed=10;};
struct Box{unsigned type=3;Vec half;};
struct FilterData{unsigned words[4]={};};
using Table=void* const*;
inline Table V(void* object){return *static_cast<Table*>(object);}
template<class F>inline F Fn(void* o,unsigned slot){return reinterpret_cast<F>(V(o)[slot]);}
struct Cpu {
 const void*const* table;
 static void Submit(Cpu*,void* task){Fn<void(*)(void*)>(task,1)(task);Fn<void(*)(void*)>(task,6)(task);}
 static unsigned Count(const Cpu*){return 0;}
 static void Destroy(Cpu*){}
 Cpu(){static const void* methods[]={reinterpret_cast<const void*>(&Submit),reinterpret_cast<const void*>(&Count),reinterpret_cast<const void*>(&Destroy)};table=methods;}
};
using FilterShader=std::uint16_t*(*)(std::uint16_t*,unsigned,const FilterData*,unsigned,const FilterData*,std::uint16_t*,const void*,unsigned);
struct alignas(8) SceneDesc {
 unsigned char bytes[256]={};
 template<class T>void Put(unsigned offset,T value){std::memcpy(bytes+offset,&value,sizeof(value));}
 SceneDesc(Scale scale,Vec gravity,Cpu* cpu,FilterShader filter){
  Put(0,gravity);Put(56,filter);Put(120,.01f*scale.length);Put(128,.025f*scale.length);Put(132,.2f*scale.speed);Put(136,.04f*scale.length);
  Put(140,std::uint16_t(4));Put(144,cpu);Put(168,2u);Put(172,2u);Put(176,100u);Put(192,32u);Put(200,65536u);Put(204,8192u);Put(208,1u);Put(216,.4f);
  const float maximum=3.402823466e38f/4;for(unsigned i=0;i<3;++i){Put(220+i*4,-maximum);Put(232+i*4,maximum);}Put(244,scale);
 }
};
inline unsigned ShapeCount(void* physics){return Fn<unsigned(*)(void*)>(physics,31)(physics);}
inline void Release(void* o,unsigned slot=0){if(o)Fn<void(*)(void*)>(o,slot)(o);}
inline void* Foundation(void* p){return Fn<void*(*)(void*)>(p,2)(p);}
inline Scale Tolerances(void* p){return *Fn<const Scale*(*)(void*)>(p,7)(p);}
inline void* Scene(void* p,const SceneDesc& d){return Fn<void*(*)(void*,const void*)>(p,22)(p,&d);}
inline void* Static(void* p,const Pose& pose){return Fn<void*(*)(void*,const Pose*)>(p,25)(p,&pose);}
inline void* Dynamic(void* p,const Pose& pose){return Fn<void*(*)(void*,const Pose*)>(p,26)(p,&pose);}
inline void* Material(void* p,float staticFriction,float dynamicFriction,float restitution){return Fn<void*(*)(void*,float,float,float)>(p,35)(p,staticFriction,dynamicFriction,restitution);}
inline void* Shape(void* actor,const void* geometry,void* material,void*const* materials=nullptr,unsigned count=1){const std::uint8_t flags=3;return Fn<void*(*)(void*,const void*,void*const*,std::uint16_t,const std::uint8_t*)>(actor,22)(actor,geometry,materials?materials:&material,std::uint16_t(count),&flags);}
struct MaterialProperties {float staticFriction=0,dynamicFriction=0,restitution=0;std::uint16_t flags=0;unsigned frictionCombine=0,restitutionCombine=0;};
inline MaterialProperties ReadMaterial(void* material){MaterialProperties p;p.dynamicFriction=Fn<float(*)(void*)>(material,7)(material);p.staticFriction=Fn<float(*)(void*)>(material,9)(material);p.restitution=Fn<float(*)(void*)>(material,11)(material);Fn<std::uint16_t*(*)(void*,std::uint16_t*)>(material,14)(material,&p.flags);p.frictionCombine=Fn<unsigned(*)(void*)>(material,16)(material);p.restitutionCombine=Fn<unsigned(*)(void*)>(material,18)(material);return p;}
inline void MaterialSettings(void* material,const MaterialProperties& p){Fn<void(*)(void*,const std::uint16_t*)>(material,13)(material,&p.flags);Fn<void(*)(void*,unsigned)>(material,15)(material,p.frictionCombine);Fn<void(*)(void*,unsigned)>(material,17)(material,p.restitutionCombine);}
inline unsigned MaterialsCount(void* shape){return Fn<std::uint16_t(*)(void*)>(shape,24)(shape);}
inline unsigned Materials(void* shape,void** out,unsigned count){return Fn<unsigned(*)(void*,void**,unsigned,unsigned)>(shape,25)(shape,out,count,0);}
inline unsigned TriangleCount(void* mesh){return Fn<unsigned(*)(void*)>(mesh,7)(mesh);}
inline unsigned TriangleMaterial(void* mesh,unsigned triangle){return Fn<std::uint16_t(*)(void*,unsigned)>(mesh,11)(mesh,triangle);}
inline void LocalPose(void* shape,const Pose& pose){Fn<void(*)(void*,const Pose*)>(shape,16)(shape,&pose);}
inline void GlobalPose(void* actor,const Pose& pose){Fn<void(*)(void*,const Pose*,bool)>(actor,21)(actor,&pose,true);}
inline Pose GlobalPose(void* actor){Pose result;Fn<Pose*(*)(void*,Pose*)>(actor,20)(actor,&result);return result;}
inline void MassPose(void* body,const Pose& pose){Fn<void(*)(void*,const Pose*)>(body,29)(body,&pose);}
inline void Mass(void* body,float value){Fn<void(*)(void*,float)>(body,31)(body,value);}
inline void Inertia(void* body,Vec v){Fn<void(*)(void*,const Vec*)>(body,34)(body,&v);}
inline void Velocity(void* body,Vec v){Fn<void(*)(void*,const Vec*,bool)>(body,38)(body,&v,true);}
inline void Angular(void* body,Vec v){Fn<void(*)(void*,const Vec*,bool)>(body,40)(body,&v,true);}
inline Vec Velocity(void* body){Vec v;Fn<Vec*(*)(void*,Vec*)>(body,37)(body,&v);return v;}
inline Vec Angular(void* body){Vec v;Fn<Vec*(*)(void*,Vec*)>(body,39)(body,&v);return v;}
inline void Ccd(void* body,bool enabled=true){Fn<void(*)(void*,unsigned,bool)>(body,47)(body,4,enabled);}
inline void Kinematic(void* body){Fn<void(*)(void*,unsigned,bool)>(body,47)(body,1,true);}
inline void Target(void* body,const Pose& pose){Fn<void(*)(void*,const Pose*)>(body,55)(body,&pose);}
inline void SimulationFilter(void* shape,const FilterData& data){Fn<void(*)(void*,const FilterData*)>(shape,18)(shape,&data);}
inline void MaximumAngular(void* body,float speed){Fn<void(*)(void*,float)>(body,61)(body,speed);}
inline bool Sleeping(void* body){return Fn<bool(*)(void*)>(body,63)(body);}
inline void ContactOffset(void* shape,float distance){Fn<void(*)(void*,float)>(shape,27)(shape,distance);}
inline void RestOffset(void* shape,float distance){Fn<void(*)(void*,float)>(shape,29)(shape,distance);}
inline void Add(void* scene,void* actor){Fn<void(*)(void*,void*)>(scene,10)(scene,actor);}
inline bool Step(void* scene,float dt){Fn<void(*)(void*,float,void*,void*,unsigned,bool)>(scene,54)(scene,dt,nullptr,nullptr,0,true);unsigned error=0;return Fn<bool(*)(void*,bool,unsigned*)>(scene,58)(scene,true,&error)&&!error;}
struct OverlapHit{void* actor=nullptr;void* shape=nullptr;unsigned face=~0u,padding=0,tail[2]={};};
struct OverlapBuffer {
 const void*const* table;OverlapHit block;bool hasBlock=false;unsigned char padding[7]={};OverlapHit* touches;unsigned capacity,count=0;bool overflow=false;
 static bool Touches(OverlapBuffer* self,const OverlapHit*,unsigned n){self->overflow=n>=self->capacity;return false;}
 static void End(OverlapBuffer*){}
 OverlapBuffer(OverlapHit* hits,unsigned maximum):touches(hits),capacity(maximum){static const void* methods[]={reinterpret_cast<const void*>(&Touches),reinterpret_cast<const void*>(&End),reinterpret_cast<const void*>(&End)};table=methods;}
};
static_assert(sizeof(Pose)==28&&sizeof(Box)==16&&sizeof(SceneDesc)==256&&sizeof(OverlapHit)==32,"Target input ABI changed");
static_assert(offsetof(OverlapBuffer,touches)==48&&offsetof(OverlapBuffer,count)==60,"Target overlap ABI changed");
}
