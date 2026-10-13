#include "../ThirdParty/3Dmigoto/DirectX11/ControllerMenuAxes.h"
#include <cstdio>
#include <cstdlib>
#include <limits>

static unsigned checks=0;
static void require(bool value,const char* message){
    ++checks;if(!value){std::printf("FAIL %s\n",message);std::exit(1);}
}
int main(){
    using namespace ControllerMenuAxes;
    Types cache;int kinds[5]={2,3,3,1,2};unsigned calls[5]={};bool unavailable=false;
    auto query=[&](unsigned axis,int& kind){++calls[axis];kind=kinds[axis];return axis!=4 || !unavailable;};
    unsigned mask=cache.Resolve(2,100,query);
    require(mask==((1u<<3)|(1u<<4)),"only vector controls qualify");
    float axes[5]={0,1,1,0,0};
    require(Horizontal(axes,mask)==0,"full trigger and grip cannot nudge an offset");
    axes[3]=-.8f;require(Horizontal(axes,mask)==-.8f,"secondary trackpad remains usable");
    axes[4]=.9f;require(Horizontal(axes,mask)==.9f,"largest qualified vector fallback wins");
    axes[0]=-.6f;require(Horizontal(axes,mask)==-.6f,"primary stick stays authoritative");
    axes[0]=.2f;axes[3]=axes[4]=0;require(Horizontal(axes,mask)==.2f,"small primary movement survives");
    axes[0]=std::numeric_limits<float>::quiet_NaN();require(Horizontal(axes,mask)==0,"nonfinite primary is neutral");
    axes[3]=std::numeric_limits<float>::infinity();require(Horizontal(axes,mask)==0,"nonfinite secondary is ignored");
    for(unsigned frame=0;frame<10000;++frame)cache.Resolve(2,200+frame,query);
    require(calls[2]==1&&calls[3]==1&&calls[4]==1,"stable frames do not repeat property queries");
    cache.Invalidate();kinds[2]=2;kinds[3]=3;kinds[4]=0;
    mask=cache.Resolve(2,10300,query);require(mask==(1u<<2),"property invalidation replaces stale type data");
    axes[0]=0;axes[2]=.7f;axes[3]=1;require(Horizontal(axes,mask)==.7f,"axis2 joystick admitted, axis3 scalar rejected");
    unavailable=true;cache.Invalidate();cache.Resolve(2,11000,query);
    const unsigned attempts=calls[4];cache.Resolve(2,11500,query);
    require(calls[4]==attempts,"unavailable metadata uses bounded retry");
    unavailable=false;cache.Resolve(2,12000,query);
    require(calls[4]==attempts+1&&!cache.dirty,"metadata recovers after its retry interval");
    require(calls[2]==3&&calls[3]==3,"partial retry preserves resolved controls");
    mask=cache.Resolve(~0u,13000,query);require(mask==0,"device removal discards old fallback");
    kinds[2]=3;kinds[3]=2;mask=cache.Resolve(4,14000,query);
    require(mask==(1u<<3)&&cache.device==4,"replacement controller resolves its own types");
    require(calls[2]==4&&calls[3]==4&&calls[4]==5,"replacement resolves once per property");
    // The production OpenVR boundary maps UnknownProperty to known None.
    // A driver without optional axes must stay resolved, not retry forever.
    Types absent;unsigned absentQueries=0;
    auto none=[&](unsigned,int& kind){++absentQueries;kind=0;return true;};
    require(absent.Resolve(8,15000,none)==0&&!absent.dirty,"unsupported optional axes resolve as absence");
    for(unsigned frame=0;frame<10000;++frame)absent.Resolve(8,16000+frame,none);
    require(absentQueries==3,"absent optional axes do not cause recurring queries");
    std::printf("PASS %u menu scalar/vector, cache, recovery and role checks; 20000 steady frames\n",checks);
}
