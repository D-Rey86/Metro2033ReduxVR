#pragma once
#include "ReloadPhysicsSession.h"
#include "ReloadDropPenetration.h"
#include "WorldStaticNative.h"

// One native overlap for the combined moving-body region. Cached static meshes
// are shared with C25 where coverage permits. Only the isolated SDK owns clones;
// no native actor is created, moved, awakened, damaged or given a callback.
namespace ReloadDropWorld {
namespace Api=ReloadPhysics331;
namespace Solver=ReloadPhysicsSession;
inline std::uint16_t* Filter(std::uint16_t* result,unsigned,const Api::FilterData* a,
    unsigned,const Api::FilterData* b,std::uint16_t* pairs,const void*,unsigned){
    // 1 = cosmetic magazine, 2 = copied world. Cosmetics pass each other.
    *result=(a->words[0]==1&&b->words[0]==1)?1:0;*pairs=3073;return result;
}
struct Binding {
    const void* actor=nullptr;const void* shape=nullptr;const void* mesh=nullptr;
    WorldCollisionQuery::Transform pose;
    ReloadDropPenetration::Geometry geometry;
    Solver::Actor copy;
    unsigned seen=0;bool moving=false;
};
struct Material {void* original=nullptr;void* copy=nullptr;};
struct Cache {
    std::vector<Binding> bindings;
    std::vector<Material> materials;
    std::vector<void*> sourceMaterials,copiedMaterials;
    std::vector<Api::OverlapHit> hits;
    void Reset(){bindings.clear();materials.clear();sourceMaterials.clear();copiedMaterials.clear();}
    bool Add(Solver::Session& solver,Binding binding,unsigned current,void* fallback){
        for(auto& old:bindings){
            if(old.actor!=binding.actor||old.shape!=binding.shape||old.mesh!=binding.mesh)continue;
            if(binding.mesh&&memcmp(&old.pose,&binding.pose,sizeof(binding.pose)))continue;
            if(memcmp(old.geometry.bytes,binding.geometry.bytes,sizeof(binding.geometry.bytes)))break;
            old.seen=current;
            if(memcmp(&old.pose,&binding.pose,sizeof(binding.pose))){
                if(old.moving){Api::Pose pose;memcpy(&pose,&binding.pose,sizeof(pose));if(!solver.Target(old.copy,pose))return false;old.pose=binding.pose;return true;}
                // Native static geometry can teleport on scripted scene changes.
                // Recreate that clone once; never move a static SDK actor each frame.
                solver.Remove(old.copy);old.copy={};break;
            }
            return true;
        }
        copiedMaterials.clear();
        if(binding.shape){
            auto shape=const_cast<void*>(binding.shape);const unsigned count=Api::MaterialsCount(shape);if(!count)return false;
            sourceMaterials.resize(count);if(Api::Materials(shape,sourceMaterials.data(),count)!=count)return false;
            for(auto source:sourceMaterials){
                void* copied=nullptr;for(const auto& material:materials)if(material.original==source){copied=material.copy;break;}
                if(!copied){const auto p=Api::ReadMaterial(source);copied=solver.CreateMaterial(p.staticFriction,p.dynamicFriction,p.restitution,&p);if(!copied)return false;materials.push_back({source,copied});}
                copiedMaterials.push_back(copied);
            }
        }else{
            // CStatic collision resources have no native PxShape/material array.
            // Preserve their cooked face-table indices; each uses the same
            // cosmetic contact material rather than indexing beyond an array.
            unsigned count=1;const auto triangles=Api::TriangleCount(const_cast<void*>(binding.mesh));
            for(unsigned i=0;i<triangles;++i){const unsigned index=Api::TriangleMaterial(const_cast<void*>(binding.mesh),i);if(index!=65535)count=(std::max)(count,index+1);}
            copiedMaterials.assign(count,fallback);
        }
        Solver::Shape shape;shape.geometry=binding.geometry.bytes;shape.materials=copiedMaterials.data();shape.materialCount=unsigned(copiedMaterials.size());
        shape.contactOffset=.02f;shape.filter.words[0]=2;
        Api::Pose pose;memcpy(&pose,&binding.pose,sizeof(pose));
        binding.copy=binding.moving?solver.CreateKinematic(pose,&shape,1):solver.CreateStatic(pose,&shape,1);
        if(!binding.copy.generation)return false;binding.seen=current;bindings.push_back(binding);return true;
    }
    bool Sync(Solver::Session& solver,const WorldCollisionNative::Context& native,
        WorldStaticNative::Cache& statics,const WorldStaticContact::Bounds& region,unsigned current,void* fallback){
        for(unsigned i=0;i<statics.count;++i){const auto& c=statics.candidates[i];if(!c.resource||!c.bounds.Intersects(region))continue;
            for(unsigned j=0;j<c.binding->count;++j){if(!c.partBounds[j].Intersects(region))continue;
                Binding b;b.mesh=c.binding->parts[j].mesh;b.actor=c.resource;b.pose=c.pose;WorldStaticContact::Triangle mesh;memcpy(mesh.scale,c.scale,sizeof(mesh.scale));mesh.mesh=const_cast<void*>(b.mesh);memcpy(b.geometry.bytes,&mesh,sizeof(mesh));
                if(!Add(solver,b,current,fallback))return false;
            }
        }
        if(hits.empty())hits.resize(1024);
        auto collect=[&](){
            const auto centre=WorldStaticContact::Mul(WorldStaticContact::Add(region.low,region.high),.5f);
            const auto half=WorldStaticContact::Mul(WorldStaticContact::Sub(region.high,region.low),.5f);
            Api::Box box;box.half={half.x,half.y,half.z};Api::Pose pose;pose.p={centre.x,centre.y,centre.z};
            auto filter=native.filter;filter.blade=filter.knifeRig=true;
            WorldCollisionQuery::FilterData data;data.flags|=32;
            for(;;){Api::OverlapBuffer buffer(hits.data(),unsigned(hits.size()));
                using Query=bool(*)(const void*,const void*,const Api::Pose*,Api::OverlapBuffer*,const void*,void*);
                const auto query=Api::Fn<Query>(const_cast<void*>(native.scene.object),88);
                if(reinterpret_cast<const void*>(query)!=native.physics+0x76a60)return false;
                query(native.scene.object,&box,&pose,&buffer,&data,&filter);
                if(filter.faulted||buffer.hasBlock)return false;
                if(buffer.overflow){if(hits.size()>0x3fffffffu)return false;hits.resize(hits.size()*2);continue;}
                for(unsigned i=0;i<buffer.count;++i){WorldCollisionQuery::Hit hit;hit.actor=hits[i].actor;hit.shape=hits[i].shape;
                    const auto surface=ReloadDropPenetration::Read(native,hit,current);if(!surface)return false;
                    Binding b;b.actor=surface->actor;b.shape=surface->shape;b.geometry=surface->geometry;b.pose=surface->pose;b.moving=surface->moving;
                    if(!Add(solver,b,current,fallback))return false;
                }
                return true;
            }
        };
        if(!WorldCollisionNative::Locked(native,collect))return false;
        for(size_t i=0;i<bindings.size();)if(bindings[i].seen!=current||!bindings[i].copy.generation){solver.Remove(bindings[i].copy);bindings[i]=bindings.back();bindings.pop_back();}else ++i;
        return true;
    }
};
}
