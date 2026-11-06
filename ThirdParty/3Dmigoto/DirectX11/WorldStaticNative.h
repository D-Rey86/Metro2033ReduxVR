#pragma once
#include <windows.h>
#include "WorldCollisionNative.h"
#include "WorldStaticContact.h"
#include "WorldStaticResourceAccess.h"

namespace WorldStaticNative {
using namespace WorldStaticContact;
using GeometrySweep=bool(*)(const Vec*,float,const WorldCollisionQuery::Capsule*,const WorldCollisionQuery::Transform*,
    const Triangle*,const WorldCollisionQuery::Transform*,WorldCollisionQuery::Hit*,const unsigned short*,float);
// The cache reader calls only the visual's GetName slot. Snapshot that interface
// with a retained interned name, rather than retaining an engine entity/visual
// past the spatial read lock. The 73B810 call graph and 6A5A0 leaf were measured.
struct NameView {
    const void* const* vtable;void* token;
    static const void* Name(const NameView* self){return &self->token;}
    explicit NameView(void* name):token(name){static const void* table[]={nullptr,reinterpret_cast<const void*>(&Name)};vtable=table;}
};
struct Part {void* mesh=nullptr;Bounds bounds;};
struct Resource {void* name=nullptr;unsigned char* object=nullptr;unsigned used=0,count=0;bool ready=false;Part parts[64];};
struct Candidate {
    void* name=nullptr;float matrix[16]={};Bounds bounds;
    WorldCollisionQuery::Transform pose;float scale[3]={};
    const unsigned char* resource=nullptr;
    const Resource* binding=nullptr;
    Bounds partBounds[64];
};
struct Cache {
    enum {MaximumCandidates=64,MaximumResources=128};
    const unsigned char* game=nullptr;const void* space=nullptr;const void* scene=nullptr;
    GeometrySweep sweep=nullptr;bool attempted=false,supported=false,failed=false;
    unsigned frame=~0u,count=0;Bounds coverage;
    Candidate candidates[MaximumCandidates];Resource resources[MaximumResources];
    static void DropName(void* token){if(token)InterlockedDecrement(reinterpret_cast<volatile LONG*>(static_cast<unsigned char*>(token)+8));}
    void Drop(Resource& r){
        if(r.object&&InterlockedDecrement(reinterpret_cast<volatile LONG*>(r.object+0xc))==0)
            reinterpret_cast<void(*)(void*,void*)>(const_cast<unsigned char*>(game)+0x6b380)(nullptr,r.object);
        DropName(r.name);r=Resource{};
    }
    void ClearCandidates(){for(unsigned i=0;i<count;++i)DropName(candidates[i].name);count=0;}
    void Reset(){ClearCandidates();for(auto& r:resources)Drop(r);space=nullptr;scene=nullptr;coverage=Bounds{};frame=~0u;}
    struct LoadRequest {const unsigned char* game;void* cache;const void* visual;void* loaded;};
    static void Load(void* opaque){
        auto& request=*static_cast<LoadRequest*>(opaque);
        using Lookup=void*(*)(void*,void**,const void*);
        reinterpret_cast<Lookup>(const_cast<unsigned char*>(request.game)+0x73b810)
            (request.cache,&request.loaded,&request.visual);
    }
    bool TryLoad(void* cache,const void* visual,void*& loaded){
        LoadRequest request={game,cache,visual,nullptr};
        const bool complete=WorldStaticResourceAccess::Try(
            reinterpret_cast<CRITICAL_SECTION*>(const_cast<unsigned char*>(game)+0xd04268),
            reinterpret_cast<CRITICAL_SECTION*>(static_cast<unsigned char*>(cache)+0x10),Load,&request);
        loaded=request.loaded;return complete;
    }
    bool Initialize(const unsigned char* image){
        if(attempted)return supported;attempted=true;game=image;
        static const unsigned char querySignature[]={0x48,0x89,0x5c,0x24,8,0x48,0x89,0x74,0x24,0x10};
        static const unsigned char lookupSignature[]={0x48,0x89,0x5c,0x24,0x10,0x48,0x89,0x74,0x24,0x18,0x57,0x41,0x56,0x41,0x57};
        static const unsigned char releaseSignature[]={0x48,0x83,0xec,0x28,0xb9,0xfd,0xff,0xff,0xbf,0x33,0xc0};
        // Exact native archive-lock address and cache-lock receiver from the
        // captured lock cycle; do not use these fields on an unqualified build.
        static const unsigned char archiveLockSignature[]={0x48,0x8d,0x0d,0x59,0x42,0x6c,0};
        static const unsigned char cacheLockSignature[]={0x48,0x83,0xc1,0x10};
        if(!game||memcmp(game+0x8f4d90,querySignature,sizeof(querySignature))
            ||memcmp(game+0x73b810,lookupSignature,sizeof(lookupSignature))
            ||memcmp(game+0x6b380,releaseSignature,sizeof(releaseSignature))
            ||memcmp(game+0x640008,archiveLockSignature,sizeof(archiveLockSignature))
            ||memcmp(game+0x73b829,cacheLockSignature,sizeof(cacheLockSignature))
            ||*reinterpret_cast<const void*const*>(game+0xc1a6d0+8*8)!=game+0x8f4d90)return false;
        const auto common=GetModuleHandleA("PhysX3Common_x64.dll");
        sweep=reinterpret_cast<GeometrySweep>(GetProcAddress(common,"?sweep@PxGeometryQuery@physx@@SA_NAEBVPxVec3@2@MAEBVPxGeometry@2@AEBVPxTransform@2@12AEAUPxSweepHit@2@V?$PxFlags@W4Enum@PxHitFlag@physx@@G@2@M@Z"));
        supported=sweep!=nullptr;return supported;
    }
    static void Collect(void* opaque,const unsigned char* spatial){
        auto self=static_cast<Cache*>(opaque);
        // A spatial interface is not necessarily a CEntity. Require both exact
        // CStatic vtables before reading any CStatic fields.
        __try {
            if(*reinterpret_cast<const void*const*>(spatial)!=self->game+0xac1950)return;
            const auto object=spatial-0x10;
            if(*reinterpret_cast<const void*const*>(object)!=self->game+0xac0be0
                ||*reinterpret_cast<const void*const*>(object+0x110)
                ||(*reinterpret_cast<const unsigned*>(object+0x10c)&0x200))return;
            const auto visual=*reinterpret_cast<const unsigned char*const*>(object+0x100);
            if(!visual||(*reinterpret_cast<const void*const*const*>(visual))[1]!=self->game+0x6a5a0)return;
            void* name=*reinterpret_cast<void*const*>(visual+0x70);if(!name)return;
            Candidate c;memcpy(c.matrix,object+0xc0,sizeof(c.matrix));
            if(!MeshPose(c.matrix,c.pose,c.scale))return;
            if(self->count==MaximumCandidates){self->failed=true;return;}
            InterlockedIncrement(reinterpret_cast<volatile LONG*>(static_cast<unsigned char*>(name)+8));
            c.name=name;self->candidates[self->count++]=c;
        }__except(1){self->failed=true;}
    }
    bool Gather(const WorldCollisionNative::Context& native,unsigned current,const Bounds& requested,float margin){
        if(!Initialize(native.game))return false;
        const auto nextSpace=*reinterpret_cast<const unsigned char*const*>(native.player+0x18);
        if(!nextSpace||*reinterpret_cast<const void*const*>(nextSpace)!=game+0xc1a6d0)return false;
        if(space!=nextSpace||scene!=native.scene.object){Reset();space=nextSpace;scene=native.scene.object;}
        if(frame==current&&coverage.Contains(requested))return !failed;
        // Reuse one nearby-object result for both hands, gun and both eyes. A
        // later role outside the covered region expands it, rather than missing
        // geometry. The margin affects only broadphase/cache reuse, never contact.
        const Bounds region=RefreshBounds(coverage,requested,frame==current,margin);
        ClearCandidates();coverage=region;frame=current;failed=false;
        struct Callback {void* opaque;void(*call)(void*,const unsigned char*);} callback={this,Collect};
        const Vec center=Mul(Add(region.low,region.high),.5f),half=Mul(Sub(region.high,region.low),.5f);
        using Query=bool(*)(const void*,const Callback*,unsigned,unsigned,const Vec*,const Vec*);
        reinterpret_cast<Query>(const_cast<unsigned char*>(game)+0x8f4d90)(space,&callback,0,0,&center,&half);
        if(failed){ClearCandidates();return false;}
        const auto manager=*reinterpret_cast<const unsigned char*const*>(game+0xd02310);
        const auto cache=manager?*reinterpret_cast<void*const*>(manager+0x108):nullptr;if(!cache)return false;
        // All file/cache access and releases occur after the spatial read lock.
        for(unsigned i=0;i<count;++i){auto& c=candidates[i];Resource* slot=nullptr;
            for(auto& r:resources)if(r.name==c.name){slot=&r;break;}
            if(!slot){
                for(auto& r:resources)if(!r.name){slot=&r;break;}
                if(!slot){slot=&resources[0];for(auto& r:resources)if(current-r.used>current-slot->used)slot=&r;Drop(*slot);}
                slot->name=c.name;c.name=nullptr;
            }
            slot->used=current;
            if(!slot->ready){
                NameView view(slot->name);const void* visual=&view;
                void* loaded=nullptr;
                // Busy is not a negative lookup. Keep this pending slot and
                // retry on a later frame; other cached candidates still work.
                if(!TryLoad(cache,visual,loaded))continue;
                slot->object=static_cast<unsigned char*>(loaded);
                if(loaded){
                    const auto object=slot->object;const unsigned parts=*reinterpret_cast<const unsigned short*>(object+0x22);
                    if(parts>*reinterpret_cast<const unsigned short*>(object+0x20)||parts>64){failed=true;return false;}
                    const auto meshes=*reinterpret_cast<const unsigned char*const*const*>(object+0x18);if(parts&&!meshes){failed=true;return false;}
                    slot->count=parts;
                    for(unsigned p=0;p<parts;++p){auto& part=slot->parts[p];const auto mesh=*reinterpret_cast<const unsigned char*const*>(meshes[p]+0x18);
                        if(!mesh){failed=true;return false;}part.mesh=const_cast<unsigned char*>(mesh);
                        // Measured PxTriangleMesh::getLocalBounds copies these
                        // six floats. Cache once, rather than scan vertices.
                        const auto lo=*reinterpret_cast<const Vec*>(mesh+0xc0),hi=*reinterpret_cast<const Vec*>(mesh+0xcc);
                        if(!WorldCollisionQuery::Finite(lo)||!WorldCollisionQuery::Finite(hi)||lo.x>hi.x||lo.y>hi.y||lo.z>hi.z){failed=true;return false;}
                        part.bounds.Include(lo);part.bounds.Include(hi);
                    }
                }
                slot->ready=true;
            }
            slot->used=current;c.resource=slot->object;c.binding=slot;c.bounds=Bounds{};
            for(unsigned p=0;p<slot->count;++p){const auto b=TransformBounds(c.matrix,slot->parts[p].bounds.low,slot->parts[p].bounds.high);
                c.partBounds[p]=b;c.bounds.Include(b.low);c.bounds.Include(b.high);}
            DropName(c.name);c.name=nullptr;
        }
        return true;
    }
    bool GatherGuarded(const WorldCollisionNative::Context& native,unsigned current,const Bounds& requested,float margin){
        __try {return Gather(native,current,requested,margin);}
        __except(1){failed=true;return false;}
    }
    WorldCollisionQuery::Answer Query(const WorldCollisionQuery::Transform& pose,const WorldCollisionQuery::Capsule& capsule,
        Vec direction,float distance,float inflation,WorldCollisionQuery::Hit& hit,bool& blocked,unsigned& used,unsigned limit){
        const Bounds query=SweepBounds(pose,capsule,direction,distance,inflation);unsigned cost=0;
        for(unsigned i=0;i<count;++i){const auto& c=candidates[i];if(!c.resource||!c.bounds.Intersects(query))continue;
            const unsigned parts=c.binding->count;
            for(unsigned part=0;part<parts;++part){
                const auto& p=c.binding->parts[part];if(!c.partBounds[part].Intersects(query))continue;
                Triangle mesh;memcpy(mesh.scale,c.scale,sizeof(mesh.scale));mesh.mesh=p.mesh;
                if(used==limit)return WorldCollisionQuery::Answer(false,false,cost,true);
                ++used;++cost;
                WorldCollisionQuery::Hit candidate;const unsigned short flags=0x287;
                if(!sweep(&direction,distance,&capsule,&pose,&mesh,&c.pose,&candidate,&flags,inflation))continue;
                if(candidate.distance>distance+1.e-3f||!Select(candidate,hit,blocked))return false;
            }
        }
        return WorldCollisionQuery::Answer(true,false,cost);
    }
};
}
