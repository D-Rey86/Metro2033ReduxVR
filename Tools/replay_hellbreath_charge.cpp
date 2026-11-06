#include "../ThirdParty/3Dmigoto/DirectX11/HellbreathCharge.h"
#include <cstdio>
#include <cstdlib>
#include <vector>
#include <cstdint>
#include <algorithm>
static void Require(bool ok,const char* why){if(!ok){std::fprintf(stderr,"FAIL %s\n",why);std::exit(1);}}
static void Read(FILE* f,void* p,size_t bytes){Require(std::fread(p,1,bytes,f)==bytes,"native replay truncated");}
int main(int argc,char**argv){
    Require(argc==2,"native fixture path required");FILE* f=nullptr;Require(!fopen_s(&f,argv[1],"rb")&&f,"native replay opens");
    char tag[8];Read(f,tag,8);Require(!std::memcmp(tag,"HBCHG1\0\0",8),"native replay version");uint32_t palettes=0,rigids=0;Read(f,&palettes,4);Read(f,&rigids,4);Require(palettes&&palettes<2000&&rigids&&rigids<2000,"native replay bounded");
    unsigned checks=0;float worst=0;
    for(unsigned i=0;i<palettes;++i){uint32_t indices=0,count=0;Read(f,&indices,4);Read(f,&count,4);Require(count>=16&&count<=1024,"native palette size");float root[12],rest[12];Read(f,root,48);Read(f,rest,48);std::vector<float> value(count),expected(count);Read(f,value.data(),count*4);Read(f,expected.data(),count*4);const auto original=value;
        Require(HellbreathCharge::Pin(indices,value.data(),count,root,rest),"production palette pin accepts actual native input");const unsigned bones=HellbreathCharge::Bones(indices);
        for(unsigned j=0;j<count;++j){const float error=std::fabs(value[j]-expected[j]);worst=(std::max)(worst,error);Require(error<.00001f,"native palette matches independent double-precision reference");if(j<4||j>=4+bones*12)Require(value[j]==original[j],"foreign palette bytes preserved");++checks;}
    }
    for(unsigned i=0;i<rigids;++i){uint32_t indices=0;float root[12],rest[12],value[12],expected[12],out[12];Read(f,&indices,4);Read(f,root,48);Read(f,rest,48);Read(f,value,48);Read(f,expected,48);Require(HellbreathCharge::Bones(indices)==1&&HellbreathCharge::PinRigid(value,root,rest,out),"production rigid pin accepts exact native component");for(unsigned j=0;j<12;++j){const float error=std::fabs(out[j]-expected[j]);worst=(std::max)(worst,error);Require(error<.00001f,"all native rigid components match independent reference");++checks;}}
    Require(std::fgetc(f)==EOF,"native replay has no trailing data");std::fclose(f);std::printf("PASS native Hellbreath charge replay: %u palettes, %u rigid components, %u values, max error %.9g\n",palettes,rigids,checks,worst);
}
