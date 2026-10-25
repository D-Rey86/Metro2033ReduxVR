// Metro's capsule/triangle sweep extrudes only one cap. On a back face it
// misses that cap, and its positive alignment bias can reject short hits.
// Orient a stack copy toward this sweep, only for our both-sided queries.
// Never change the mesh, the capsule, query distance, or ordinary game queries.
namespace WorldCollisionMesh {
using Sweep=bool(*)(unsigned,const float*,const float*,const float*,float,
    const unsigned*,unsigned short*,float*,float*,float*,unsigned*,
    const unsigned short*,bool,const void*);
static Sweep original=nullptr;
static __declspec(thread) bool active=false;
struct Scope {
    bool previous;
    Scope():previous(active){active=true;}
    ~Scope(){active=previous;}
};
#if defined(METRO_NEXTGEN_EXPERIMENTAL)
using ConvexSweep=bool(*)(const void*,const WorldCollisionQuery::Transform*,const float*,
    const WorldContact::Vec*,float,WorldCollisionQuery::Hit*,const unsigned short*,float);
using Penetration=bool(*)(WorldContact::Vec*,float*,const void*,const WorldCollisionQuery::Transform*,
    const void*,const WorldCollisionQuery::Transform*);
static ConvexSweep originalConvex=nullptr;
static ConvexSweep originalBox=nullptr;
static Penetration convexPenetration=nullptr;
static __declspec(thread) NextGenConvexContact::Query* convexQuery=nullptr;
static void RefineInitialHit(unsigned type,bool result,const void* geometry,
    const WorldCollisionQuery::Transform* pose,const float* capsule,WorldCollisionQuery::Hit* hit,
    const unsigned short* flags,float inflation){
    auto* query=convexQuery;
    if(result&&active&&query&&flags&&(*flags&0x200)&&hit&&hit->distance==0&&inflation==0
        &&geometry&&*static_cast<const unsigned*>(geometry)==type&&pose&&capsule
        &&capsule[6]==query->capsule.radius){
        auto penetration=[&](WorldContact::Vec& normal,float& depth){
            return convexPenetration(&normal,&depth,&query->capsule,&query->pose,geometry,pose);
        };
        query->Refine(*hit,penetration);
    }
}
static bool SweepConvex(const void* geometry,const WorldCollisionQuery::Transform* pose,const float* capsule,
    const WorldContact::Vec* direction,float distance,WorldCollisionQuery::Hit* hit,const unsigned short* flags,float inflation){
    const bool result=originalConvex(geometry,pose,capsule,direction,distance,hit,flags,inflation);
    RefineInitialHit(4,result,geometry,pose,capsule,hit,flags,inflation);return result;
}
static bool SweepBox(const void* geometry,const WorldCollisionQuery::Transform* pose,const float* capsule,
    const WorldContact::Vec* direction,float distance,WorldCollisionQuery::Hit* hit,const unsigned short* flags,float inflation){
    const bool result=originalBox(geometry,pose,capsule,direction,distance,hit,flags,inflation);
    RefineInitialHit(3,result,geometry,pose,capsule,hit,flags,inflation);return result;
}
static WorldCollisionQuery::Answer QueryNextGen(const WorldCollisionQuery::Scene& scene,WorldCollisionQuery::Filter& filter,
    const WorldCollisionQuery::Capsule& capsule,const WorldCollisionQuery::Transform& pose,WorldContact::Vec direction,
    float distance,float inflation,WorldCollisionQuery::Hit& hit,bool& blocked,unsigned budget){
    NextGenConvexContact::Query query(capsule,pose,budget);
    auto* previous=convexQuery;convexQuery=&query;
    // The enclosing native adapter catches access faults. /EHsc does not
    // unwind C++ guards for SEH: clear this stack pointer explicitly on faults.
    __try {
        return query.Complete(WorldCollisionQuery::Query(scene,filter,capsule,pose,direction,distance,inflation,hit,blocked,budget));
    }__finally {convexQuery=previous;}
}
#endif
static bool SweepTriangle(unsigned count,const float* triangle,const float* capsule,
    const float* direction,float distance,const unsigned* cached,unsigned short* outFlags,
    float* hitDistance,float* normal,float* position,unsigned* index,
    const unsigned short* flags,bool both,const void* cullBox){
    alignas(16) float oriented[12];
    if(active&&count==1){
        const WorldContact::Vec a={triangle[3]-triangle[0],triangle[4]-triangle[1],triangle[5]-triangle[2]};
        const WorldContact::Vec b={triangle[6]-triangle[0],triangle[7]-triangle[1],triangle[8]-triangle[2]};
        const WorldContact::Vec n={a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};
        if(n.x*direction[0]+n.y*direction[1]+n.z*direction[2]>0){
            for(unsigned i=0;i<3;++i){oriented[i]=triangle[i];oriented[3+i]=triangle[6+i];oriented[6+i]=triangle[3+i];}
            oriented[9]=oriented[10]=oriented[11]=0;triangle=oriented;
        }
    }
    return original(count,triangle,capsule,direction,distance,cached,outFlags,
        hitDistance,normal,position,index,flags,both,cullBox);
}
static bool Install(){
    auto common=reinterpret_cast<unsigned char*>(GetModuleHandleA("PhysX3Common_x64.dll"));
    if(!common)return false;
    unsigned offset=0x41ce0,stamp=0x5374c05c,size=0x1db000;
#if defined(METRO_NEXTGEN_EXPERIMENTAL)
    if(NativeGameBuild::ExperimentalNextGen()){
        if(!NextGenPhysicsBuild::Supported())return false;
        offset=0x37790;stamp=0x69510a8f;size=0x17d000;
    }
#endif
    static const unsigned char signature[]={0x4c,0x89,0x44,0x24,0x18,0x48,0x89,0x54,0x24,0x10,
        0x89,0x4c,0x24,0x08,0x55,0x57,0x41,0x55,0x41,0x56,0x41,0x57};
    __try {
        const auto dos=reinterpret_cast<const IMAGE_DOS_HEADER*>(common);
        const auto pe=reinterpret_cast<const IMAGE_NT_HEADERS64*>(common+dos->e_lfanew);
        if(dos->e_magic!=IMAGE_DOS_SIGNATURE||pe->Signature!=IMAGE_NT_SIGNATURE
            ||pe->FileHeader.TimeDateStamp!=stamp||pe->OptionalHeader.SizeOfImage!=size
            ||memcmp(common+offset,signature,offset==0x41ce0?sizeof(signature):14))return false;
    }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
#if defined(METRO_NEXTGEN_EXPERIMENTAL)
    if(offset==0x37790){
        static const unsigned char convexSignature[]={0x48,0x8b,0xc4,0x55,0x53,0x56,0x57,0x41,0x55,0x41,0x56,0x41,0x57};
        static const unsigned char boxSignature[]={0x48,0x8b,0xc4,0x48,0x89,0x58,0x20,0x55,0x56,0x57,0x48,0x8d,0xa8,0x28,0xfe,0xff,0xff};
        if(memcmp(common+0x138a20,convexSignature,sizeof(convexSignature))
            ||memcmp(common+0x13e5d0,boxSignature,sizeof(boxSignature))
            ||*reinterpret_cast<const void*const*>(common+0x16e710+3*sizeof(void*))!=common+0x13e5d0
            ||*reinterpret_cast<const void*const*>(common+0x16e710+4*sizeof(void*))!=common+0x138a20
            ||GetProcAddress(reinterpret_cast<HMODULE>(common),"?computePenetration@PxGeometryQuery@physx@@SA_NAEAVPxVec3@2@AEAMAEBVPxGeometry@2@AEBVPxTransform@2@23@Z")
                !=reinterpret_cast<FARPROC>(common+0x115700))return false;
        convexPenetration=reinterpret_cast<Penetration>(common+0x115700);
        SIZE_T id=0;
        if(cHookMgr.Hook(&id,reinterpret_cast<void**>(&original),common+offset,SweepTriangle))return false;
        SIZE_T convexId=0;
        if(cHookMgr.Hook(&convexId,reinterpret_cast<void**>(&originalConvex),common+0x138a20,SweepConvex)){
            cHookMgr.Unhook(id);original=nullptr;return false;
        }
        SIZE_T boxId=0;
        if(cHookMgr.Hook(&boxId,reinterpret_cast<void**>(&originalBox),common+0x13e5d0,SweepBox)){
            cHookMgr.Unhook(convexId);originalConvex=nullptr;
            cHookMgr.Unhook(id);original=nullptr;return false;
        }
        return true;
    }
#endif
    SIZE_T id=0;
    return !cHookMgr.Hook(&id,reinterpret_cast<void**>(&original),common+offset,SweepTriangle);
}
}
