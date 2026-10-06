#define NOMINMAX
#include <Windows.h>
#include <cstdio>
#include <cstdlib>
#include <limits>
#include <vector>
#include "../ThirdParty/3Dmigoto/DirectX11/FilterTime.h"
static const BYTE*const sGasMaskDamageModule=reinterpret_cast<const BYTE*>(0x10000000);
#include "../ThirdParty/3Dmigoto/DirectX11/FilterTimeRead.inl"
static unsigned checks=0;
static void check(bool value){++checks;if(!value){printf("FAIL %u\n",checks);exit(1);}}
int main(int argc,char**argv){
    check(FilterTime::Seconds(828,98.804878f,300)==927);
    check(FilterTime::Seconds(.49f,.49f,300)==0);
    check(FilterTime::Seconds(.5f,.5f,300)==2);
    check(FilterTime::Seconds(828,99,0)==828);
    check(FilterTime::Seconds(-1,99,300)==-1);
    check(FilterTime::Seconds(std::numeric_limits<float>::quiet_NaN(),99,300)==-1);
    check(FilterTime::Seconds(828,std::numeric_limits<float>::infinity(),300)==-1);
    check(ReadFilterInventorySeconds(nullptr)==-1);
    check(ReadFilterInventorySeconds((void*)1)==-1);
    alignas(8) BYTE player[0xC00]={},equipment[0x100]={},reserve[0x260]={},mask[0x40]={};
    const BYTE*eVT[0x200/8]={},*rVT[0x480/8]={},*mVT[0x440/8]={};
    *(BYTE**)(player+0xB70)=equipment;*(const BYTE***)(equipment)=eVT;
    *(unsigned*)(equipment+0xE8)=1;eVT[0xC8/8]=sGasMaskDamageModule+0x4F70D0;
    eVT[0x180/8]=sGasMaskDamageModule+0x4F8BA0;
    *(BYTE**)(equipment+0x78)=reserve;*(BYTE**)(equipment+0x58)=mask;
    *(const BYTE***)(reserve)=rVT;*(const BYTE***)(mask)=mVT;
    reserve[0xAA]=8;rVT[0x200/8]=sGasMaskDamageModule+0x1EA334;
    rVT[0x470/8]=mVT[0x430/8]=sGasMaskDamageModule+0x1D6440;
    *(float*)(reserve+0x250)=828;*(float*)(mask+0x1C)=98.804878f;*(float*)(mask+0x24)=300;
    check(ReadFilterInventorySeconds(player)==927);
    *(unsigned*)(equipment+0xE8)=0;check(ReadFilterInventorySeconds(player)==-1);
    *(unsigned*)(equipment+0xE8)=1;reserve[0xAA]=7;check(ReadFilterInventorySeconds(player)==-1);
    reserve[0xAA]=8;rVT[0x200/8]=nullptr;check(ReadFilterInventorySeconds(player)==-1);
    std::vector<uint8_t> pixels(1024*1024*4,123),original=pixels;
    if(argc==3){FILE*f=nullptr;fopen_s(&f,argv[1],"rb");check(f!=nullptr);
        check(fread(pixels.data(),1,pixels.size(),f)==pixels.size());fclose(f);original=pixels;}
    FilterTime::Paint(pixels.data(),927);
    bool isolated=true,alpha=true;
    for(unsigned y=0;y<1024;++y)for(unsigned x=0;x<1024;++x){const unsigned i=(y*1024+x)*4;
        alpha&=pixels[i+3]==original[i+3];
        if(x<FilterTime::Left||x>=FilterTime::Left+FilterTime::Width||y<FilterTime::Top||y>=FilterTime::Top+FilterTime::Height)
            for(unsigned k=0;k<4;++k)isolated&=pixels[i+k]==original[i+k];
    }
    check(isolated);check(alpha);
    if(argc==3){FILE*f=nullptr;fopen_s(&f,argv[2],"wb");check(f!=nullptr);
        check(fwrite(pixels.data(),1,pixels.size(),f)==pixels.size());fclose(f);}
    auto old=pixels;FilterTime::Paint(pixels.data(),927);check(old==pixels);
    FilterTime::Paint(pixels.data(),0);check(old!=pixels);
    FilterTime::Paint(pixels.data(),-1);old=pixels;
    FilterTime::Paint(pixels.data(),6000);check(old==pixels);
    printf("PASS %u filter time checks\n",checks);
}
