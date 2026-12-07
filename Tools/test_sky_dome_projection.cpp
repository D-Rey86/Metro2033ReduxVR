#include "../ThirdParty/3Dmigoto/DirectX11/SkyDomeProjection.h"
#include <cassert>
#include <cstdio>

int main()
{
    using namespace SkyDomeProjection;
    constexpr auto vertex = 0x85F6741920989B53ull;
    assert(IsSkyDraw(vertex, 0x649FB04A0E5C679Dull, 60));
    assert(!IsSkyDraw(vertex, 0x6D7BE4D64280551Cull, 60));
    assert(!IsSkyDraw(vertex, 0xC04B62B752A877F2ull, 60));
    assert(!IsSkyDraw(0xBF2A8DCED892DE47ull, 0x15E9432033F7BF1Cull, 480));

    const float nativeWV[] = {1,0,0,.00002f, 0,1,0,-.00001f, 0,0,1,0};
    // Different asymmetric eye projections retain their own linear terms.
    const float leftP[]  = {.9027f,0,.24f,0, 0,.825f,.19f,0, 0,0,1,-.10001f, 0,0,1,0};
    const float rightP[] = {.9027f,0,-.24f,0, 0,.825f,.19f,0, 0,0,1,-.10001f, 0,0,1,0};
    float left[4], right[4];
    assert(CenteredColumn(nativeWV,leftP,left));
    assert(CenteredColumn(nativeWV,rightP,right));
    for(unsigned i=0;i<4;++i)assert(left[i]==right[i]);
    assert(left[0]==0 && left[1]==0 && left[2]==-.10001f && left[3]==0);
    const float finiteObject[] = {1,0,0,.05f, 0,1,0,0, 0,0,1,0};
    assert(!CenteredColumn(finiteObject,leftP,left));
    assert(left[2]==-.10001f);
    std::puts("Sky dome clip columns, clip depth, and shader isolation passed.");
}
