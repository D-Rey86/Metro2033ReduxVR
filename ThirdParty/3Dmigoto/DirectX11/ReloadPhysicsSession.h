#pragma once
#include <Windows.h>
#include <cmath>
#include <new>
#include <vector>
#include "ReloadPhysics331.h"

// Unconnected solver foundation. The application supplies collision policy,
// material properties, geometry, time step and lifetime. No gameplay defaults
// belong here. The owner must Close from a native callback before Metro releases
// its original physics/foundation, never from DllMain or a static destructor.
// Metro can call its HUD from different native threads. Serialize complete SDK
// calls, including blocking fetchResults; do not assume fixed thread affinity.
namespace ReloadPhysicsSession {
namespace Api=ReloadPhysics331;
// Native exceptions must release the gate under /EHsc too. An ordinary C++
// lock destructor does not provide that guarantee for SEH exceptions.
template<class Callback> inline auto Exclusive(SRWLOCK& gate,Callback& callback)->decltype(callback()){
    AcquireSRWLockExclusive(&gate);
    __try{return callback();}__finally{ReleaseSRWLockExclusive(&gate);}
}

struct Actor {unsigned index=~0u,generation=0;};
struct Shape {const void* geometry=nullptr;Api::Pose local;void* material=nullptr;float contactOffset=0,restOffset=0;Api::FilterData filter;void*const* materials=nullptr;unsigned materialCount=1;};
struct Motion {Api::Pose pose,centreOfMass;Api::Vec inertia,linear,angular;float mass=0;};
class Session {
    struct Slot {void* actor=nullptr;unsigned generation=1;bool dynamic=false,kinematic=false;};
    mutable SRWLOCK guard_=SRWLOCK_INIT;
    void* physics_=nullptr;void* scene_=nullptr;
    Api::Cpu cpu_;
    std::vector<Slot> actors_;
    std::vector<void*> materials_;
    bool ReadyLocked()const{return physics_&&scene_;}
    static bool Finite(Api::Vec v){return std::isfinite(v.x)&&std::isfinite(v.y)&&std::isfinite(v.z);}
    static bool Pose(const Api::Pose& p){
        if(!Finite(p.p))return false;float norm=0;
        for(float q:p.q){if(!std::isfinite(q))return false;norm+=q*q;}
        return std::abs(norm-1)<.001f;
    }
    void* Get(Actor h)const{return h.index<actors_.size()&&actors_[h.index].generation==h.generation?actors_[h.index].actor:nullptr;}
    bool Material(void* p)const{for(auto m:materials_)if(p==m)return true;return false;}
    Actor Own(void* actor,bool dynamic,bool kinematic=false){
        for(unsigned i=0;i<actors_.size();++i)if(!actors_[i].actor){actors_[i].actor=actor;actors_[i].dynamic=dynamic;actors_[i].kinematic=kinematic;return {i,actors_[i].generation};}
        try{actors_.push_back({actor,1,dynamic,kinematic});return {unsigned(actors_.size()-1),1};}
        catch(const std::bad_alloc&){Api::Release(actor);return {};}
    }
    bool Shapes(void* actor,const Shape* shapes,unsigned count){
        if(!shapes||!count)return false;
        for(unsigned i=0;i<count;++i){const auto& s=shapes[i];
            if(!s.geometry||!s.materialCount||s.materialCount>65535||!Pose(s.local)||!std::isfinite(s.contactOffset)
                ||!std::isfinite(s.restOffset)||s.contactOffset<=0||s.restOffset>=s.contactOffset)return false;
            for(unsigned j=0;j<s.materialCount;++j)if(!Material(s.materials?s.materials[j]:s.material))return false;
            auto shape=Api::Shape(actor,s.geometry,s.material,s.materials,s.materialCount);if(!shape)return false;
            Api::LocalPose(shape,s.local);Api::ContactOffset(shape,s.contactOffset);Api::RestOffset(shape,s.restOffset);
            Api::SimulationFilter(shape,s.filter);
        }
        return true;
    }
public:
    Session()=default;
    Session(const Session&)=delete;Session& operator=(const Session&)=delete;
    bool Initialize(void* original,HMODULE originalModule,HMODULE isolatedModule,Api::Vec gravity,Api::FilterShader filter){auto operation=[&]()->bool{
        if(physics_||scene_||!original||!originalModule||!isolatedModule||originalModule==isolatedModule||!Finite(gravity)||!filter)return false;
        using GetPhysics=void*(*)();using Create=void*(*)(unsigned,void*,const Api::Scale*,bool,void*);
        const auto base=reinterpret_cast<const unsigned char*>(originalModule);
        const auto originalGet=reinterpret_cast<GetPhysics>(GetProcAddress(originalModule,"PxGetPhysics"));
        const auto isolatedGet=reinterpret_cast<GetPhysics>(GetProcAddress(isolatedModule,"PxGetPhysics"));
        const auto create=reinterpret_cast<Create>(GetProcAddress(isolatedModule,"PxCreateBasePhysics"));
        if(reinterpret_cast<const void*>(originalGet)!=base+0x57b20||!isolatedGet||!create
            ||Api::V(original)[1]!=base+0x58250||Api::V(original)[2]!=base+0x58d90||Api::V(original)[7]!=base+0x58d80
            ||originalGet()!=original||isolatedGet())return false;
        const auto scale=Api::Tolerances(original);
        physics_=create(0x03030100,Api::Foundation(original),&scale,false,nullptr);
        if(!physics_||physics_==original){physics_=nullptr;return false;}
        const Api::SceneDesc desc(scale,gravity,&cpu_,filter);scene_=Api::Scene(physics_,desc);
        if(!scene_){Clear();return false;}return true;
    };return Exclusive(guard_,operation);}
    bool Ready()const{auto operation=[&]()->bool{return ReadyLocked();};return Exclusive(guard_,operation);}
    void* CreateMaterial(float staticFriction,float dynamicFriction,float restitution,const Api::MaterialProperties* properties=nullptr){auto operation=[&]()->void*{
        if(!ReadyLocked()||!std::isfinite(staticFriction)||!std::isfinite(dynamicFriction)||!std::isfinite(restitution)
            ||staticFriction<0||dynamicFriction<0||restitution<0||restitution>1)return nullptr;
        auto material=Api::Material(physics_,staticFriction,dynamicFriction,restitution);if(!material)return nullptr;
        if(properties){if(properties->flags>3||properties->frictionCombine>3||properties->restitutionCombine>3){Api::Release(material);return nullptr;}Api::MaterialSettings(material,*properties);}
        try{materials_.push_back(material);}catch(const std::bad_alloc&){Api::Release(material);return nullptr;}return material;
    };return Exclusive(guard_,operation);}
    Actor CreateStatic(const Api::Pose& pose,const Shape* shapes,unsigned count){auto operation=[&]()->Actor{
        if(!ReadyLocked()||!Pose(pose))return {};auto actor=Api::Static(physics_,pose);if(!actor)return {};
        if(!Shapes(actor,shapes,count)){Api::Release(actor);return {};}
        const auto handle=Own(actor,false);if(handle.generation)Api::Add(scene_,actor);return handle;
    };return Exclusive(guard_,operation);}
    Actor CreateDynamic(const Motion& motion,const Shape* shapes,unsigned count){auto operation=[&]()->Actor{
        if(!ReadyLocked()||!Pose(motion.pose)||!Pose(motion.centreOfMass)||!Finite(motion.inertia)||!Finite(motion.linear)||!Finite(motion.angular)
            ||!std::isfinite(motion.mass)||motion.mass<=0||motion.inertia.x<=0||motion.inertia.y<=0||motion.inertia.z<=0)return {};
        auto actor=Api::Dynamic(physics_,motion.pose);if(!actor)return {};
        if(!Shapes(actor,shapes,count)){Api::Release(actor);return {};}
        Api::Mass(actor,motion.mass);Api::MassPose(actor,motion.centreOfMass);Api::Inertia(actor,motion.inertia);
        // Preserve the measured release rather than the SDK's default 7 rad/s cap.
        Api::MaximumAngular(actor,std::sqrt(3.402823466e38f)*.5f);Api::Ccd(actor);
        Api::Velocity(actor,motion.linear);Api::Angular(actor,motion.angular);
        const auto handle=Own(actor,true);if(handle.generation)Api::Add(scene_,actor);return handle;
    };return Exclusive(guard_,operation);}
    Actor CreateKinematic(const Api::Pose& pose,const Shape* shapes,unsigned count){auto operation=[&]()->Actor{
        if(!ReadyLocked()||!Pose(pose))return {};auto actor=Api::Dynamic(physics_,pose);if(!actor)return {};
        if(!Shapes(actor,shapes,count)){Api::Release(actor);return {};}
        Api::Kinematic(actor);const auto handle=Own(actor,true,true);if(handle.generation)Api::Add(scene_,actor);return handle;
    };return Exclusive(guard_,operation);}
    bool Remove(Actor handle){auto operation=[&]()->bool{
        if(!ReadyLocked())return false;auto actor=Get(handle);if(!actor)return false;
        Api::Release(actor);auto& slot=actors_[handle.index];slot.actor=nullptr;if(!++slot.generation)++slot.generation;return true;
    };return Exclusive(guard_,operation);}
    bool Read(Actor handle,Api::Pose& pose)const{auto operation=[&]()->bool{if(!ReadyLocked())return false;auto actor=Get(handle);if(!actor)return false;pose=Api::GlobalPose(actor);return true;};return Exclusive(guard_,operation);}
    bool Move(Actor handle,const Api::Pose& pose){auto operation=[&]()->bool{if(!ReadyLocked()||!Pose(pose))return false;auto actor=Get(handle);if(!actor||!actors_[handle.index].dynamic)return false;Api::GlobalPose(actor,pose);return true;};return Exclusive(guard_,operation);}
    bool Target(Actor handle,const Api::Pose& pose){auto operation=[&]()->bool{if(!ReadyLocked()||!Pose(pose))return false;auto actor=Get(handle);if(!actor||!actors_[handle.index].kinematic)return false;Api::Target(actor,pose);return true;};return Exclusive(guard_,operation);}
    bool Sleeping(Actor handle,bool& sleeping)const{auto operation=[&]()->bool{if(!ReadyLocked())return false;auto actor=Get(handle);if(!actor||!actors_[handle.index].dynamic)return false;sleeping=Api::Sleeping(actor);return true;};return Exclusive(guard_,operation);}
    bool Velocity(Actor handle,Api::Vec& linear,Api::Vec& angular)const{auto operation=[&]()->bool{if(!ReadyLocked())return false;auto actor=Get(handle);if(!actor||!actors_[handle.index].dynamic)return false;linear=Api::Velocity(actor);angular=Api::Angular(actor);return true;};return Exclusive(guard_,operation);}
    bool Step(float dt){auto operation=[&]()->bool{return ReadyLocked()&&std::isfinite(dt)&&dt>0&&Api::Step(scene_,dt);};return Exclusive(guard_,operation);}
    bool Close(){auto operation=[&]()->bool{return Clear();};return Exclusive(guard_,operation);}
private:
    bool Clear(){
        // Scene release only removes actors; release every actor explicitly.
        // Shape destruction releases borrowed mesh references before SDK teardown.
        for(auto& slot:actors_){Api::Release(slot.actor);slot.actor=nullptr;if(!++slot.generation)++slot.generation;}
        Api::Release(scene_,1);scene_=nullptr;
        for(auto material:materials_)Api::Release(material);materials_.clear();
        const bool empty=!physics_||Api::ShapeCount(physics_)==0;
        Api::Release(physics_,1);physics_=nullptr;return empty;
    }
};
}
