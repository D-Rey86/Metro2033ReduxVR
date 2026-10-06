#include "../ThirdParty/3Dmigoto/DirectX11/PneumaticAttachmentSpace.h"
#include <cstdio>
#include <limits>

int main(int argc,char** argv) {
    if(argc!=2)return 2;
    FILE* file=nullptr;
    if(fopen_s(&file,argv[1],"rb")||!file)return 2;
    float data[60],out[12];unsigned count=0;float maximum=0;
    while(fread(data,sizeof(data),1,file)==1){
        if(!PneumaticAttachmentSpace::Pin(data,data+12,data+24,data+36,out))return 3;
        for(unsigned i=0;i<12;++i){
            const float error=std::fabs(out[i]-data[48+i]);
            if(error>maximum)maximum=error;
            if(error>.00015f)return 4;
        }
        ++count;
    }
    fclose(file);
    if(count==0)return 5;
    // Singular/nonfinite input cannot partially corrupt a native instance.
    const float identity[12]={1,0,0,0,0,1,0,0,0,0,1,0};
    float invalid[12]={};for(float& v:out)v=42;
    if(PneumaticAttachmentSpace::Pin(identity,invalid,identity,identity,out))return 6;
    for(float v:out)if(v!=42)return 7;
    invalid[0]=std::numeric_limits<float>::quiet_NaN();
    if(PneumaticAttachmentSpace::Pin(identity,identity,identity,invalid,out))return 8;
    for(float v:out)if(v!=42)return 9;
    std::printf("PASS: %u measured Tikhar/Helsing attachment replays; maximum error %.9g\n",count,maximum);
}
