#include "../ThirdParty/3Dmigoto/DirectX11/NativeEquipmentCamera.h"
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <limits>
using NativeVisualReplay::EquipmentCamera;
static void Require(bool ok,const char*why){if(!ok){fprintf(stderr,"FAIL: %s\n",why);exit(1);}}
struct Record {
    unsigned magic,kind,frame,phase,main,bytes;
    uint64_t ms,source,bound,rt[3],ps;
    float viewport[6],raw[88],left[88],right[88],projection[16],correction[12],view[12];
};
static_assert(sizeof(Record)==1320,"Diagnostic layout changed");
static float Gap(const unsigned char*a,const float*b){
    float v[88];memcpy(v,a,sizeof(v));float gap=0;
    for(unsigned i=24;i<40;++i)gap=(std::max)(gap,std::fabs(v[i]-b[i]));
    return gap;
}
int main(int argc,char**argv){
    EquipmentCamera c;float native[88]={},left[88]={},right[88]={},ps[88]={};
    float correction[12]={1,0,0,0,0,1,0,0,0,0,1,0};native[0]=native[5]=native[10]=1;
    left[24]=.75f;right[24]=1.25f;ps[0]=7;
    Require(!c.Matches(1,2,&c),"uninitialized cache");
    float worldToSubmitted[12];Require(!c.WorldToSubmitted(worldToSubmitted),"uninitialized world transform");
    left[0]=left[5]=left[10]=1;left[3]=-170;left[7]=-30;left[11]=-20;
    Require(c.Capture(1,2,&c,true,native,sizeof(native),left,right,ps,correction),"normal camera");
    native[5]=-1;left[24]=99;right[24]=88;ps[0]=55;
    Require(!c.Capture(1,2,&c,true,native,sizeof(native),left,right,ps,correction),"reflected perspective rejected");
    Require(c.WorldToSubmitted(worldToSubmitted),"normal world transform retained");
    const float worldMagazine[12]={1,0,0,170.2f,0,1,0,30.1f,0,0,1,20.4f};float submitted[12];
    NativeVisualReplay::MountMultiply(worldToSubmitted,worldMagazine,submitted);
    Require(std::fabs(submitted[3]-.2f)<.0001f&&std::fabs(submitted[7]-.1f)<.0001f
        &&std::fabs(submitted[11]-.4f)<.0001f,"world prop stays near hand after reflection");
    float value=0;memcpy(&value,c.eye0Bytes.data()+96,4);Require(value==.75f,"reflection preserves normal left eye");
    memcpy(&value,c.eye1Bytes.data()+96,4);Require(value==1.25f,"reflection preserves normal right eye");
    memcpy(&value,c.eye1PSBytes.data(),4);Require(value==7,"reflection preserves PS data");
    Require(c.Matches(1,2,&c),"same packet valid");
    Require(!c.Matches(2,2,&c),"stale frame rejected");
    Require(!c.Matches(1,3,&c),"retired target generation rejected");
    Require(!c.Matches(1,2,&native),"different source rejected");
    native[5]=1;
    Require(!c.Capture(1,2,&c,false,native,sizeof(native),left,right,ps,correction),"secondary projection rejected");
    Require(!c.Capture(1,2,&c,true,native,224,left,right,ps,correction),"partial packet rejected");
    correction[0]=std::numeric_limits<float>::quiet_NaN();
    Require(!c.Capture(1,2,&c,true,native,sizeof(native),left,right,ps,correction),"invalid correction rejected");
    unsigned exits=0,compared=0;Record nativeDraw={};
    if(argc==2){
        FILE*f=nullptr;Require(fopen_s(&f,argv[1],"rb")==0&&f,"trace opened");Record r={};EquipmentCamera replay;
        while(fread(&r,1,sizeof(r),f)==sizeof(r)){
            Require(r.magic==0x5643414d,"trace magic");
            const auto source=reinterpret_cast<const void*>(uintptr_t(r.source));
            if(r.kind==1)replay.Capture(r.frame,1,source,r.main!=0,r.raw,r.bytes,r.left,r.right,r.right,r.correction);
            if(r.kind==3)nativeDraw=r;
            if(r.kind==4&&r.phase==1){
                ++exits;Require(replay.Matches(r.frame,1,source),"captured normal packet current at opaque exit");
                if(nativeDraw.frame==r.frame){
                    ++compared;Require(Gap(replay.eye0Bytes.data(),nativeDraw.left)<.001f,"left camera matches actual native body draw");
                    Require(Gap(replay.eye1Bytes.data(),nativeDraw.right)<.001f,"right camera matches actual native body draw");
                }
            }
        }fclose(f);Require(exits>300&&compared>300,"runtime evidence coverage");
    }
    printf("Equipment camera tests passed; %u phase exits, %u native stereo comparisons.\n",exits,compared);
}
