#include "../ThirdParty/3Dmigoto/DirectX11/ControllerCalibrationGuide.h"
#include "../ThirdParty/3Dmigoto/DirectX11/ManualReloadHelp.h"
#include "../ThirdParty/3Dmigoto/DirectX11/CalibrationRows.h"
#include <cassert>
#include <cstdio>
#include <limits>

int main() {
    using namespace CalibrationRows;
    bool seen[18]{};
    for(int row:Order) {
        assert(row>=0 && row<18 && !seen[row] && !Retired(row));
        seen[row]=true;
    }
    assert(Order[Count-1]==15 && Order[Count-2]==14 && Order[Count-15]==17);
    for(int row=0;row<16;++row)assert(seen[row]==(row!=6 && row!=13));
    int selected=0;
    for(int row:{0,1,2,3,4,5,7,8,9,10,11,12,14}){
        assert(selected==row && Axis(row)==(row!=14));
        selected=NextPreview(row,1);
        assert(NextPreview(selected,-1)==row);
    }
    assert(selected==0);
    using ControllerCalibrationGuide::Build;
    using ManualReloadHelp::Geometry;
    for (bool left : {false,true}) for(float scale : {.5f,1.f,2.f}) {
        float grip[12]={0,-1,0,.14f,1,0,0,-.2f,0,0,1,-.4f};
        Geometry g;
        assert(Build(grip,scale,left,g));
        assert(g.count==176 && g.count<Geometry::Capacity);
        for(unsigned j=0;j<g.count;++j)for(unsigned i=0;i<3;++i)
            assert(std::isfinite(g.vertices[j].point[i]));
        // Each axis of the gold cross intersects the tracked grip origin.
        for(unsigned j=g.count-6;j<g.count;j+=2)for(unsigned i=0;i<3;++i){
            float mid=(g.vertices[j].point[i]+g.vertices[j+1].point[i])*.5f;
            float expected=grip[4*i+3]*scale*(i==2?-1.f:1.f);
            assert(std::abs(mid-expected)<1e-6f);
        }
        Geometry invalid;
        assert(!Build(grip,0,left,invalid));
        grip[0]=std::numeric_limits<float>::quiet_NaN();
        assert(!Build(grip,scale,left,invalid) && !invalid.count);
    }
    puts("PASS controller calibration guide origin, rotation, scale and invalid tracking");
}
