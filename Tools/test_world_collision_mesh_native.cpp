// Explicit native fixture test: pass the supported game's PhysX3Common DLL.
// Runs in this test process, never injects into or launches the game.
#define NOMINMAX
#include <windows.h>
#include <cstdio>
#include <cstdlib>
#include "../ThirdParty/3Dmigoto/DirectX11/WorldContact.h"
#include "../ThirdParty/3Dmigoto/ThirdPartyLibs/Nektra-lib/NktHookLib.h"
static CNktHookLib cHookMgr;
#include "../ThirdParty/3Dmigoto/DirectX11/WorldCollisionMesh.inl"
static void Require(bool value,const char* message){if(!value){std::fprintf(stderr,"FAIL: %s\n",message);std::exit(1);}}
struct Answer {bool blocked;float distance;};
static Answer Cast(WorldCollisionMesh::Sweep sweep,const float* triangle,const float* capsule,float distance){
    alignas(16) float direction[4]={1,0,0,0},normal[4]={},position[4]={};
    unsigned index=~0u;unsigned short flags=0x287,outFlags=0;float hit=0;
    const bool result=sweep(1,triangle,capsule,direction,distance,nullptr,&outFlags,
        &hit,normal,position,&index,&flags,true,nullptr);
    return {result,hit};
}
int main(int argc,char** argv){
    Require(argc==2,"supply the supported PhysX3Common DLL path");
    auto module=reinterpret_cast<unsigned char*>(LoadLibraryA(argv[1]));Require(module!=nullptr,"load native library");
    auto sweep=reinterpret_cast<WorldCollisionMesh::Sweep>(module+0x41ce0);
    alignas(16) float triangle[12]={429.731781f,2.95779228f,12.0340872f,
        429.776489f,.957792461f,14.0294352f,429.731781f,.957792699f,12.0340872f};
    alignas(16) float capsule[8]={429.451263f,1.60843241f,13.6734352f,
        429.637299f,2.01432753f,12.9534321f,.114725292f};
    float originalTriangle[12];std::memcpy(originalTriangle,triangle,sizeof(triangle));
    const auto baseline=Cast(sweep,triangle,capsule,.000579833984f);
    Require(!baseline.blocked,"captured native back-face miss reproduced");
    Require(WorldCollisionMesh::Install(),"supported signature and hook install");
    Require(!Cast(sweep,triangle,capsule,.000579833984f).blocked,"unscoped game sweep unchanged");
    {
        WorldCollisionMesh::Scope scope;
        const auto corrected=Cast(sweep,triangle,capsule,.000579833984f);
        Require(corrected.blocked&&corrected.distance>.00030f&&corrected.distance<.00038f,
            "captured face contact found at measured plane distance");
        Require(!Cast(sweep,triangle,capsule,.0001f).blocked,"contact beyond requested travel is excluded");
        {WorldCollisionMesh::Scope nested;Require(WorldCollisionMesh::active,"nested scope active");}
        Require(WorldCollisionMesh::active,"nested scope restores outer scope");
        for(unsigned i=0;i<3;++i)std::swap(triangle[3+i],triangle[6+i]);
        const auto front=Cast(sweep,triangle,capsule,.000579833984f);
        Require(front.blocked&&std::fabs(front.distance-corrected.distance)<1.e-6f,"front and back winding agree");
        for(unsigned i=0;i<3;++i)std::swap(triangle[3+i],triangle[6+i]);
    }
    Require(!WorldCollisionMesh::active&&!Cast(sweep,triangle,capsule,.000579833984f).blocked,
        "scope restores native game behavior");
    Require(!std::memcmp(triangle,originalTriangle,sizeof(triangle)),"source geometry unchanged");
    cHookMgr.UnhookAll();std::puts("PASS: native capsule mesh scope, winding, contact distance and range");return 0;
}
