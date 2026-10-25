#pragma once
#if defined(METRO_NEXTGEN_EXPERIMENTAL)
#include "WorldStaticNative.h"

// Separately measured Next-Gen native interfaces. Legacy retains its original
// reader; value storage, geometry maths and bounded cache queries are shared.
namespace NextGenStaticNative {
using namespace WorldStaticContact;
using WorldStaticNative::Resource;
using WorldStaticNative::Candidate;
using WorldStaticNative::NameView;
using GeometrySweep=WorldStaticNative::GeometrySweep;
struct Cache : WorldStaticNative::Cache {
    const unsigned char* common=nullptr;
    void Drop(Resource& r){
        if(r.object&&InterlockedDecrement(reinterpret_cast<volatile LONG*>(r.object+0xc))==0)
            reinterpret_cast<void(*)(void*,void*)>(const_cast<unsigned char*>(game)+0x8bcf0)(nullptr,r.object);
        DropName(r.name);r=Resource{};
    }
    void Reset(){ClearCandidates();for(auto& r:resources)Drop(r);space=nullptr;scene=nullptr;coverage=Bounds{};frame=~0u;}
    bool Initialize(const unsigned char* image){
        if(attempted)return supported;attempted=true;game=image;if(!NextGenPhysicsBuild::Supported())return false;
        static const unsigned char querySignature[]={0x48,0x89,0x5c,0x24,0x8,0x48,0x89,0x6c,0x24,0x10,0x48,0x89,0x74,0x24,0x18,0x48,0x89,0x7c,0x24,0x20};
        static const unsigned char lookupSignature[]={0x48,0x89,0x5c,0x24,0x10,0x48,0x89,0x6c,0x24,0x18,0x48,0x89,0x74,0x24,0x20,0x57,0x41,0x56,0x41,0x57};
        static const unsigned char releaseSignature[]={0x48,0x83,0xec,0x28,0xb9,0xfd,0xff,0xff,0xbf,0x33,0xc0};
        if(!game||memcmp(game+0x946180,querySignature,sizeof(querySignature))
            ||memcmp(game+0x7714f0,lookupSignature,sizeof(lookupSignature))
            ||memcmp(game+0x8bcf0,releaseSignature,sizeof(releaseSignature))
            ||*reinterpret_cast<const void*const*>(game+0xe61e60+8*8)!=game+0x946180)return false;
        common=reinterpret_cast<const unsigned char*>(GetModuleHandleA("PhysX3Common_x64.dll"));
        sweep=reinterpret_cast<GeometrySweep>(GetProcAddress(reinterpret_cast<HMODULE>(const_cast<unsigned char*>(common)),"?sweep@PxGeometryQuery@physx@@SA_NAEBVPxVec3@2@MAEBVPxGeometry@2@AEBVPxTransform@2@12AEAUPxSweepHit@2@V?$PxFlags@W4Enum@PxHitFlag@physx@@G@2@M@Z"));
        supported=sweep!=nullptr;return supported;
    }
    static bool Collect(void* opaque,const unsigned char* spatial){
        auto self=static_cast<Cache*>(opaque);
        // A spatial interface is not necessarily a CEntity. Require both exact
        // CStatic vtables before reading any CStatic fields.
        __try {
            if(*reinterpret_cast<const void*const*>(spatial)!=self->game+0xe2db90)return true;
            const auto object=spatial-0x10;
            if(*reinterpret_cast<const void*const*>(object)!=self->game+0xb16420
                ||*reinterpret_cast<const void*const*>(object+0x110)
                ||(*reinterpret_cast<const unsigned*>(object+0x10c)&0x200))return true;
            const auto visual=*reinterpret_cast<const unsigned char*const*>(object+0x100);
            if(!visual||(*reinterpret_cast<const void*const*const*>(visual))[1]!=self->game+0x8afb0)return true;
            void* name=*reinterpret_cast<void*const*>(visual+0x70);if(!name)return true;
            Candidate c;memcpy(c.matrix,object+0xc0,sizeof(c.matrix));
            if(!MeshPose(c.matrix,c.pose,c.scale))return true;
            if(self->count==MaximumCandidates){self->failed=true;return false;}
            InterlockedIncrement(reinterpret_cast<volatile LONG*>(static_cast<unsigned char*>(name)+8));
            c.name=name;self->candidates[self->count++]=c;
        }__except(1){self->failed=true;}return !self->failed;
    }
    bool Gather(const WorldCollisionNative::Context& native,unsigned current,const Bounds& requested,float margin){
        if(!Initialize(native.game))return false;
        const auto nextSpace=*reinterpret_cast<const unsigned char*const*>(native.player+0x18);
        if(!nextSpace||*reinterpret_cast<const void*const*>(nextSpace)!=game+0xe61e60)return false;
        if(space!=nextSpace||scene!=native.scene.object){Reset();space=nextSpace;scene=native.scene.object;}
        if(frame==current&&coverage.Contains(requested))return !failed;
        // Reuse one nearby-object result for both hands, gun and both eyes. A
        // later role outside the covered region expands it, rather than missing
        // geometry. The margin affects only broadphase/cache reuse, never contact.
        const Bounds region=RefreshBounds(coverage,requested,frame==current,margin);
        ClearCandidates();coverage=region;frame=current;failed=false;
        struct Callback {void* opaque;bool(*call)(void*,const unsigned char*);} callback={this,Collect};
        const Vec center=Mul(Add(region.low,region.high),.5f),half=Mul(Sub(region.high,region.low),.5f);
        using Query=bool(*)(const void*,const Callback*,unsigned,unsigned,const Vec*,const Vec*);
        reinterpret_cast<Query>(const_cast<unsigned char*>(game)+0x946180)(space,&callback,0,0,&center,&half);
        if(failed){ClearCandidates();return false;}
        const auto manager=*reinterpret_cast<const unsigned char*const*>(game+0xfbd8a0);
        const auto cache=manager?*reinterpret_cast<void*const*>(manager+0x108):nullptr;if(!cache)return false;
        // All file/cache access and releases occur after the spatial read lock.
        for(unsigned i=0;i<count;++i){auto& c=candidates[i];Resource* slot=nullptr;
            for(auto& r:resources)if(r.name==c.name){slot=&r;break;}
            if(!slot){
                for(auto& r:resources)if(!r.name){slot=&r;break;}
                if(!slot){slot=&resources[0];for(auto& r:resources)if(current-r.used>current-slot->used)slot=&r;Drop(*slot);}
                slot->name=c.name;c.name=nullptr;NameView view(slot->name);const void* visual=&view;
                using Lookup=void*(*)(void*,void**,const void*);
                void* loaded=nullptr;
                reinterpret_cast<Lookup>(const_cast<unsigned char*>(game)+0x7714f0)(cache,&loaded,&visual);
                slot->object=static_cast<unsigned char*>(loaded);
                if(loaded){
                    const auto object=slot->object;const unsigned parts=*reinterpret_cast<const unsigned short*>(object+0x22);
                    if(parts>*reinterpret_cast<const unsigned short*>(object+0x20)||parts>64){failed=true;return false;}
                    const auto meshes=*reinterpret_cast<const unsigned char*const*const*>(object+0x18);if(parts&&!meshes){failed=true;return false;}
                    slot->count=parts;
                    for(unsigned p=0;p<parts;++p){auto& part=slot->parts[p];const auto mesh=*reinterpret_cast<const unsigned char*const*>(meshes[p]+0x18);
                        if(!mesh){failed=true;return false;}part.mesh=const_cast<unsigned char*>(mesh);
                        // This admitted native getter supplies local bounds once
                        // per binding, without scanning vertices or triangles.
                        const auto methods=*reinterpret_cast<const void*const*const*>(mesh);
                        if(methods!=reinterpret_cast<const void*const*>(common+0x147c60)||methods[12]!=common+0x32970){failed=true;return false;}
                        struct NativeBounds {Vec low,high;} bounds;
                        using BoundsGetter=NativeBounds*(*)(const void*,NativeBounds*);
                        if(reinterpret_cast<BoundsGetter>(const_cast<void*>(methods[12]))(mesh,&bounds)!=&bounds){failed=true;return false;}
                        const auto lo=bounds.low,hi=bounds.high;
                        if(!WorldCollisionQuery::Finite(lo)||!WorldCollisionQuery::Finite(hi)||lo.x>hi.x||lo.y>hi.y||lo.z>hi.z){failed=true;return false;}
                        part.bounds.Include(lo);part.bounds.Include(hi);
                    }
                }
                slot->ready=true;
            }
            if(!slot->ready){failed=true;return false;}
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
};
}
#endif
