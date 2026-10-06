#include "../ThirdParty/3Dmigoto/DirectX11/LaserAttachmentSpace.h"
#include <cstdio>
#include <algorithm>

// Each row is the measured rendered emitter instance, eye correction, and
// independently captured beam origin from the accepted attachment investigation.
int main(int argc,char** argv) {
    if(argc!=2)return 2;
    FILE* file=nullptr;
    if(fopen_s(&file,argv[1],"rb")||!file)return 2;
    float data[27],maximum=0;unsigned count=0;
    while(fread(data,sizeof(data),1,file)==1){
        float point[3];LaserAttachmentSpace::Emitter(data,point);
        for(unsigned r=0;r<3;++r){
            const float* c=data+12+r*4;
            const float result=c[0]*point[0]+c[1]*point[1]+c[2]*point[2]+c[3];
            const float error=std::fabs(result-data[24+r]);
            if(!std::isfinite(error)||error>.00001f)return 3;
            maximum=std::max(maximum,error);
        }
        ++count;
    }
    fclose(file);
    if(count!=4306)return 4;
    std::printf("PASS: %u measured emitter/beam eye replays; maximum error %.9g\n",count,maximum);
}
