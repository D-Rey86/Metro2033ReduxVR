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
    SIZE_T id=0;
    return !cHookMgr.Hook(&id,reinterpret_cast<void**>(&original),common+offset,SweepTriangle);
}
}
