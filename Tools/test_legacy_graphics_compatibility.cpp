#include <cassert>
#include <cstdio>
#include <vector>
#include <string>
#include "../ThirdParty/3Dmigoto/DirectX11/LegacyGraphicsCompatibility.h"
int main() {
    using namespace LegacyGraphicsCompatibility;
    Target target;assert(!ReadTarget(nullptr,target));
    std::vector<unsigned char> image(0x13ca000);
    auto b=image.data(),command=b+0xcf4188,table=b+0xc0b470;
    *reinterpret_cast<unsigned short*>(b)=0x5a4d;
    *reinterpret_cast<unsigned*>(b+0x3c)=0x100;
    *reinterpret_cast<unsigned*>(b+0x100)=0x4550;
    *reinterpret_cast<unsigned short*>(b+0x104)=0x8664;
    *reinterpret_cast<unsigned*>(b+0x108)=0x5411a479;
    *reinterpret_cast<unsigned*>(b+0x150)=0x13ca000;
    *reinterpret_cast<void**>(command)=table;
    *reinterpret_cast<void**>(command+8)=b+0xc00000;
    std::memcpy(b+0xc00000,"r_quality_level",16);
    *reinterpret_cast<void**>(command+0x18)=b+0xd037a8;
    *reinterpret_cast<unsigned*>(command+0x24)=3;
    *reinterpret_cast<void**>(command+0x28)=b+0xcea5a0;
    const unsigned slots[]={1,2,7,8,9},methods[]={0x5e00,0x5e70,0x5dd0,0x5de0,0x5df0};
    for(unsigned i=0;i<5;++i)*reinterpret_cast<void**>(table+slots[i]*8)=b+methods[i];
    const unsigned char setter[]={0x40,0x53,0x48,0x81,0xec,0x30,0x01,0x00,0x00,0x48,0x8b,0xd9,0x48,0x8b,0xca};
    std::memcpy(b+0x5e00,setter,sizeof(setter));
    auto tessellation=b+0xcf4218,silhouette=b+0xcf3ea0,silhouetteTable=b+0xbdb7b0;
    *reinterpret_cast<void**>(tessellation)=table;
    *reinterpret_cast<void**>(tessellation+8)=b+0xbdd788;
    std::memcpy(b+0xbdd788,"r_dx11_tess",12);
    *reinterpret_cast<void**>(tessellation+0x18)=b+0xd037b4;
    *reinterpret_cast<unsigned*>(tessellation+0x24)=1;
    *reinterpret_cast<void**>(silhouette)=silhouetteTable;
    *reinterpret_cast<void**>(silhouetteTable+8)=b+0x5e00;
    *reinterpret_cast<void**>(silhouette+8)=b+0xbdd798;
    std::memcpy(b+0xbdd798,"r_tess_ss",10);
    *reinterpret_cast<void**>(silhouette+0x18)=b+0xcf3ec8;
    *reinterpret_cast<unsigned*>(silhouette+0x24)=2;
    auto before=image;
    assert(ReadTarget(b,target)&&target.quality==command&&target.execute==b+0x5e00);
    assert(target.tessellation==tessellation&&target.silhouetteTessellation==silhouette);
    assert(image==before); // Resolution never edits native commands, UI limits or values.
    *reinterpret_cast<unsigned*>(b+0x150)=0x1358000;
    assert(ReadTarget(b,target)&&target.quality==command&&target.execute==b+0x5e00);
    assert(target.tessellation==tessellation&&target.silhouetteTessellation==silhouette);
    *reinterpret_cast<unsigned*>(b+0x150)=0x156f000;
    assert(!ReadTarget(b,target));
    *reinterpret_cast<unsigned*>(b+0x150)=0x13ca000;
    b[0x108]^=1;assert(!ReadTarget(b,target));b[0x108]^=1;
    b[0xc00000]='x';assert(!ReadTarget(b,target));b[0xc00000]='r';
    b[0x5e00]^=1;assert(!ReadTarget(b,target));b[0x5e00]^=1;
    b[0xbdd798]^=1;assert(ReadTarget(b,target));
    assert(target.quality==command&&!target.tessellation&&!target.silhouetteTessellation);
    const char* requested="0";
    assert(ProtectedArgument(tessellation,target,requested)==requested);
    b[0xbdd798]^=1;
    assert(ReadTarget(b,target));
    for(const char* input:{"0","1","2","3","junk"}) {
        assert(std::string(ProtectedArgument(command,target,input))=="1");
        assert(std::string(ProtectedArgument(tessellation,target,input))=="1");
        assert(std::string(ProtectedArgument(silhouette,target,input))=="2");
        assert(ProtectedArgument(b,target,input)==input); // AF/other integer settings.
    }
    const char* empty="";
    for(auto protectedCommand:{command,tessellation,silhouette}) {
        assert(!ProtectedArgument(protectedCommand,target,nullptr));
        assert(ProtectedArgument(protectedCommand,target,empty)==empty);
    }
    std::puts("PASS: Medium Quality, Very High Tessellation, native queries and unrelated commands");
}
