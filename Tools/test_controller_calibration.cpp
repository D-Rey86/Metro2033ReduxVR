#include "../ThirdParty/3Dmigoto/DirectX11/ControllerCalibrationGuide.h"
#include "../ThirdParty/3Dmigoto/DirectX11/ManualReloadHelp.h"
#include "../ThirdParty/3Dmigoto/DirectX11/CalibrationRows.h"
#include <cassert>
#include <cstdio>
#include <limits>

int main() {
    using namespace CalibrationRows;
    bool seen[Capacity]{};
    for(int row:Order) {
        assert(row>=0 && row<Capacity && !seen[row] && !Retired(row));
        seen[row]=true;
    }
    assert(Order[Count-1]==15 && Order[Count-2]==14 && Order[Count-22]==17);
    assert(seen[MatchGun] && !Axis(MatchGun));
    for(int row=0;row<16;++row)assert(seen[row]==(row!=6 && row!=13));
    int selected=0;
    for(int row:{0,1,2,3,4,5,MatchGun,18,19,20,21,22,23,7,8,9,10,11,12,14}){
        assert(selected==row && Axis(row)==(row!=14&&row!=MatchGun));
        selected=NextPreview(row,1);
        assert(NextPreview(selected,-1)==row);
    }
    assert(selected==0);
    for(int row=18;row<24;++row)assert(seen[row]&&Axis(row));
    for(int row:{-1,6,13,14,15,16,17,24,32})assert(!Axis(row));
    using ControllerCalibrationGuide::Build;
    using ManualReloadHelp::Geometry;
    for (bool named : {false,true}) for (bool left : {false,true}) for(float scale : {.5f,1.f,2.f}) {
        float grip[12]={0,-1,0,.14f,1,0,0,-.2f,0,0,1,-.4f};
        Geometry g;
        assert(Build(grip,scale,left,named,g));
        assert(g.count==176 && g.count<Geometry::Capacity);
        for(unsigned j=0;j<g.count;++j)for(unsigned i=0;i<3;++i)
            assert(std::isfinite(g.vertices[j].point[i]));
        // Each axis of the gold cross intersects the tracked grip origin.
        for(unsigned j=g.count-6;j<g.count;j+=2)for(unsigned i=0;i<3;++i){
            float mid=(g.vertices[j].point[i]+g.vertices[j+1].point[i])*.5f;
            float expected=grip[4*i+3]*scale*(i==2?-1.f:1.f);
            assert(std::abs(mid-expected)<1e-6f);
        }
        // Recover controller-local metres from the scaled, reflected view vertices.
        auto local=[&](unsigned vertex,unsigned axis){
            float value=0;
            for(unsigned r=0;r<3;++r){
                float p=g.vertices[vertex].point[r]/(r==2?-scale:scale);
                value+=grip[r*4+axis]*(p-grip[r*4+3]);
            }
            return value;
        };
        auto center=[&](unsigned ring,unsigned axis){
            float sum=0;
            // Six rings per segment, two connecting lines every third segment.
            for(unsigned i=0,k=0;i<12;k+=12+(i%3==0?4:0),++i)
                sum+=local(k+2*ring,axis);
            return sum/12;
        };
        const float side=left?-1.f:1.f;
        if(named){
            assert(center(0,2)>.065f && center(1,2)<-.028f && center(2,2)<-.047f);
            assert(center(3,0)*side>.011f && center(3,2)<-.053f);
            assert(center(4,0)*side<-.011f && center(5,0)*side<-.013f);
            assert(local(160,1)<-.039f && local(160,2)<-.040f);
        }else{
            assert(center(0,1)<-.065f && center(2,1)>.047f);
            assert(center(3,0)*side<-.011f && local(160,2)<-.039f);
        }
        Geometry invalid;
        assert(!Build(grip,0,left,named,invalid));
        grip[0]=std::numeric_limits<float>::quiet_NaN();
        assert(!Build(grip,scale,left,named,invalid) && !invalid.count);
    }
    puts("PASS controller calibration guide origin, rotation, scale and invalid tracking");
}
