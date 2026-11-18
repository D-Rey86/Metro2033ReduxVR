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
    auto before=image;
    assert(ReadTarget(b,target)&&target.command==command&&target.execute==b+0x5e00);
    assert(image==before); // Resolution never edits native commands, UI limits or values.
    *reinterpret_cast<unsigned*>(b+0x150)=0x1358000;
    assert(ReadTarget(b,target)&&target.command==command&&target.execute==b+0x5e00);
    *reinterpret_cast<unsigned*>(b+0x150)=0x156f000;
    assert(!ReadTarget(b,target));
    *reinterpret_cast<unsigned*>(b+0x150)=0x13ca000;
    b[0x108]^=1;assert(!ReadTarget(b,target));b[0x108]^=1;
    b[0xc00000]='x';assert(!ReadTarget(b,target));b[0xc00000]='r';
    b[0x5e00]^=1;assert(!ReadTarget(b,target));b[0x5e00]^=1;
    assert(ReadTarget(b,target));
    for(const char* input:{"0","1","2","3","junk"}) {
        assert(std::string(QualityArgument(command,target.command,input))=="1");
        assert(QualityArgument(b,target.command,input)==input); // AF/other integer settings.
    }
    assert(!QualityArgument(command,target.command,nullptr));
    const char* empty="";assert(QualityArgument(command,target.command,empty)==empty);
    std::puts("PASS: native Quality assignment protection, unchanged AF/other commands, queries and executable validation");
}
