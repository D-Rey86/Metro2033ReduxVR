#include "../ThirdParty/3Dmigoto/DirectX11/WristCalibration.h"
#include <cassert>

int main() {
    using namespace WristCalibration;
    for(int i=-6;i<=6;++i){
        const float zero[3]={},shift[3]={.028f,.002f,-.01f};
        const float rot[3]={.03f*i,.02f*i,-.005f*i};
        float pos[3]={-.192f,.166f,-.436001f},angles[3]={.190f,-1.009999f,0.f};
        float frozen[12],controller[12],old[12],fit[12],expected[12],actual[12];
        Local(zero,zero,frozen);
        Local(shift,rot,controller);
        Local(pos,angles,old);
        NativeVisualReplay::MountMultiply(frozen,old,expected);
        assert(Match(controller,frozen,pos,angles));
        Local(pos,angles,fit);
        NativeVisualReplay::MountMultiply(controller,fit,actual);
        for(unsigned k=0;k<12;++k)assert(std::fabs(expected[k]-actual[k])<.00001f);
        if(!i)assert(std::fabs(pos[0]+.220f)<.00001f);
        controller[3]=3.f;
        assert(!Match(controller,frozen,pos,angles));
        controller[0]=0.f;
        assert(!Match(controller,frozen,pos,angles));
    }
}
