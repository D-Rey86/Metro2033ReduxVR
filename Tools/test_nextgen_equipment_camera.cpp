#include "../ThirdParty/3Dmigoto/DirectX11/NextGenEquipmentCamera.h"
#include "../ThirdParty/3Dmigoto/DirectX11/NativeEquipmentCamera.h"
#include <cstdlib>
#include <cstdio>
#include <limits>
using namespace NativeVisualReplay;
static unsigned checks=0;
static void Check(bool ok){++checks;if(!ok){std::fprintf(stderr,"NextGen camera FAIL %u\n",checks);std::exit(1);}}
int main(){
    struct Guarded {unsigned before=0x12345678;NextGenEquipmentCamera camera;unsigned after=0x87654321;} g;
    float native[128]={},left[128],right[128],ps[128],correction[12]={1,0,0,0,0,1,0,0,0,0,1,0};
    native[0]=native[5]=native[10]=1;
    for(unsigned i=0;i<128;++i){left[i]=float(i)+.25f;right[i]=-float(i)-.5f;ps[i]=float(i)*1.5f;}
    const void* source=native;auto& c=g.camera;
    Check(sizeof(c)==1608);Check(!c.Matches(1,1,source));
    Check(c.Capture(42,7,source,true,native,512,left,right,ps,correction));
    Check(c.Matches(42,7,source));Check(!c.Matches(43,7,source));Check(!c.Matches(42,8,source));Check(!c.Matches(42,7,left));
    Check(!memcmp(c.eye0Bytes.data(),left,512));Check(!memcmp(c.eye1Bytes.data(),right,512));Check(!memcmp(c.eye1PSBytes.data(),ps,512));
    for(unsigned reason=0;reason<8;++reason){
        const auto before=c;float original=native[0];
        if(reason==0)native[0]=-1;if(reason==1)native[0]=std::numeric_limits<float>::quiet_NaN();
        Check(!c.Capture(43,reason==2?0:7,reason==3?nullptr:source,reason!=4,native,
            reason==5?352:512,reason==6?nullptr:left,right,ps,reason==7?nullptr:correction));
        Check(!memcmp(&c,&before,sizeof(c)));native[0]=original;
    }
    // Complete temporal tails are copied independently for each eye, including
    // values that differ from the current-camera prefix and from the other eye.
    left[127]=1234;right[127]=-5678;ps[127]=9012;
    Check(c.Capture(43,8,source,true,native,512,left,right,ps,correction));
    for(unsigned i=88;i<128;++i){float a,b,d;memcpy(&a,c.eye0Bytes.data()+i*4,4);memcpy(&b,c.eye1Bytes.data()+i*4,4);memcpy(&d,c.eye1PSBytes.data()+i*4,4);
        Check(a==left[i]&&b==right[i]&&d==ps[i]);}
    Check(g.before==0x12345678&&g.after==0x87654321);
    EquipmentCamera legacy;Check(!legacy.Capture(1,1,source,true,native,512,left,right,ps,correction));
    Check(legacy.Capture(1,1,source,true,native,352,left,right,ps,correction));
    std::printf("NextGen equipment camera: %u full-packet, reflection, continuity and canary checks passed\n",checks);
}
