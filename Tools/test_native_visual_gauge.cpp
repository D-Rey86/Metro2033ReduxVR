#include "../ThirdParty/3Dmigoto/DirectX11/NativeVisualGauge.h"
#include <cstdio>
#include <cstdlib>
#include <limits>
using NativeVisualReplay::TransferGaugeNeedle;
static unsigned checks=0;
static void Check(bool ok){++checks;if(!ok){std::fprintf(stderr,"FAIL %u\n",checks);std::exit(1);}}
int main(int argc,char**argv){
    float identity[12]={1,0,0,0,0,1,0,0,0,0,1,0},palette[964],before[964];
    for(unsigned i=0;i<964;++i)palette[i]=float(i);
    std::memcpy(before,palette,sizeof(palette));
    Check(TransferGaugeNeedle(palette,964,identity,identity,identity));
    for(unsigned i=0;i<964;++i)Check(palette[i]==(i>=52&&i<64?identity[i-52]:before[i]));
    float singular[12]={};std::memcpy(before,palette,sizeof(palette));
    Check(!TransferGaugeNeedle(palette,964,identity,singular,identity));
    Check(!TransferGaugeNeedle(palette,159,identity,identity,identity));
    Check(!TransferGaugeNeedle(nullptr,964,identity,identity,identity));
    float invalid[12];std::memcpy(invalid,identity,sizeof(invalid));
    invalid[0]=std::numeric_limits<float>::quiet_NaN();
    Check(!TransferGaugeNeedle(palette,964,identity,identity,invalid));
    Check(std::memcmp(before,palette,sizeof(palette))==0);
    // General affine (not just orthonormal): shear, nonuniform scale, translation.
    float root[12]={2,.2f,0,8,0,3,.1f,-4,0,0,4,2};
    Check(TransferGaugeNeedle(palette,964,identity,root,root));
    for(unsigned i=0;i<12;++i)Check(std::fabs(palette[52+i]-identity[i])<1e-6f);
    if(argc==2){
        FILE*f=nullptr;Check(fopen_s(&f,argv[1],"rb")==0&&f);
        unsigned count=0;Check(std::fread(&count,4,1,f)==1&&count>0&&count<=320);
        for(unsigned n=0;n<count;++n){
            float fixture[48];Check(std::fread(fixture,sizeof(fixture),1,f)==1);
            std::memcpy(palette,before,sizeof(palette));
            Check(TransferGaugeNeedle(palette,964,fixture,fixture+12,fixture+24));
            for(unsigned i=0;i<964;++i) {
                if(i>=52&&i<64)Check(std::fabs(palette[i]-fixture[36+i-52])<2e-6f);
                else Check(palette[i]==before[i]);
            }
        }
        Check(std::fgetc(f)==EOF);std::fclose(f);
    }
    std::printf("PASS: %u private gauge transfer checks (CPU only).\n",checks);
}
