#include "../ThirdParty/3Dmigoto/DirectX11/NativeVisualGauge.h"
#include <cstdio>
#include <cstdlib>
using NativeVisualReplay::TransferChargerBody;
static unsigned checks=0;
static void Check(bool ok){++checks;if(!ok){std::fprintf(stderr,"FAIL %u\n",checks);std::exit(1);}}
int main(int argc,char**argv){
    float palette[964]={},live[160]={},before[964];
    for(unsigned b=0;b<13;++b)for(unsigned r=0;r<3;++r)palette[4+b*12+r*4+r]=live[4+b*12+r*4+r]=1;
    std::memcpy(before,palette,sizeof(palette));
    Check(TransferChargerBody(palette,964,live,160));Check(!std::memcmp(before,palette,sizeof(palette)));
    live[148]=0;Check(!TransferChargerBody(palette,964,live,160));Check(!std::memcmp(before,palette,sizeof(palette)));
    live[148]=1;live[4]=std::numeric_limits<float>::infinity();
    Check(!TransferChargerBody(palette,964,live,160));Check(!std::memcmp(before,palette,sizeof(palette)));
    Check(!TransferChargerBody(palette,159,live,160));Check(!TransferChargerBody(palette,964,live,159));
    if(argc==2){
        FILE*f=nullptr;Check(fopen_s(&f,argv[1],"rb")==0&&f);
        unsigned count=0;Check(std::fread(&count,4,1,f)==1&&count>0&&count<=320);
        for(unsigned n=0;n<count;++n){
            float fixture[480];Check(std::fread(fixture,sizeof(fixture),1,f)==1);
            for(unsigned k=0;k<964;++k)palette[k]=float(k);
            std::memcpy(palette,fixture,160*sizeof(float));std::memcpy(before,palette,sizeof(palette));
            Check(TransferChargerBody(palette,964,fixture+160,160));
            for(unsigned k=0;k<964;++k){
                if(k>=4&&k<148)Check(std::fabs(palette[k]-fixture[320+k])<2e-6f);
                else Check(palette[k]==before[k]);
            }
        }
        Check(std::fgetc(f)==EOF);std::fclose(f);
    }
    std::printf("PASS: %u body pose transfer checks; no game rendering.\n",checks);
}
