#include "../ThirdParty/3Dmigoto/DirectX11/ScopeView.h"
#include <initializer_list>
#include <cassert>
#include <limits>
int main() {
    using namespace ScopeView;
    const float eyes[2][3]={{-.032f,.002f,0},{.032f,-.002f,0}};
    for (unsigned primary : {0u,1u}) {
        for (const auto& eye : eyes) {
            for (float scale : {.65f,1.f,1.5f}) {
                float model[12]={-scale,0,0,eye[0]-eyes[primary][0],
                    0,scale,0,eye[1]-eyes[primary][1]-.063f*scale,0,0,scale,.35f};
                assert(Miss(model,eyes,primary,0,.063f,.015f)<.001f);
                model[7]+=.045f*scale;
                assert(std::fabs(Miss(model,eyes,primary,0,.063f,.015f)-3)<.001f);
                model[7]=std::numeric_limits<float>::quiet_NaN();
                assert(Miss(model,eyes,primary,0,.063f,.015f)<0);
            }
        }
    }
    assert(Needed(-1,false) && Weight(-1)==1);
    assert(Weight(2)==1 && Weight(3)==.5f && Weight(4)==0);
    assert(!Needed(5,false) && Needed(5,true));
    bool active=false;
    for (int i=700;i>=0;--i) {
        const float x=i*.01f;
        assert(Weight(x)>=Weight(x+.01f));
        active=Needed(x,active);
        assert(active || Weight(x)==0);
    }
    for (int i=0;i<=700;++i) {
        const float x=i*.01f;
        active=Needed(x,active);
        assert(active || Weight(x)==0);
    }
    assert(!active);

    float w=0;
    for (int i=0;i<6;++i) {
        float next=Advance(w,1);
        assert(next>=w && next-w<=.201f);
        w=next;
    }
    assert(w==1);
    for (int i=0;i<6;++i) {
        float next=Advance(w,0);
        assert(next<=w && w-next<=.201f);
        w=next;
    }
    assert(w==0);
}
