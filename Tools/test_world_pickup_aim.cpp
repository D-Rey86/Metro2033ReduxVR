#include "../ThirdParty/3Dmigoto/DirectX11/WorldPickupAim.h"
#include <cstdio>

int main() {
    using namespace WorldPickupAim;
    unsigned failures=0;
    const auto check=[&](bool condition,const char* description){
        if(condition)return;
        ++failures;
        std::printf("FAIL: %s\n",description);
    };
    const float headYaw[]={0,0,1, 0,1,0, -1,0,0};
    const float straight[]={1,0,0,0, 0,1,0,0, 0,0,1,0};
    const float pointingDown[]={1,0,0,0, 0,0,1,0, 0,-1,0,0};
    const auto forward=Forward(headYaw,straight);
    check(forward.x==1&&forward.y==0&&forward.z==0,"runtime -Z follows native head yaw");
    const auto down=Forward(headYaw,pointingDown);
    check(down.x==0&&down.y==-1&&down.z==0,"hand pitch can aim independently of head yaw");

    const Vec axis={0,0,1};
    const float direct=Score({0,0,1},axis,1);
    const float nearMiss=Score({.18f,0,1},axis,1);
    check(direct<nearMiss&&nearMiss<FLT_MAX,"allow a moderate miss but prefer aligned items");
    check(direct<GazeScoreLimit&&nearMiss>GazeScoreLimit,
        "centered gaze assists Grip without matching items at the full controller cone edge");
    check(Score({.23f,0,1},axis,1)==FLT_MAX,"reject items outside the aim cone");
    check(Score({0,0,-.1f},axis,1)==FLT_MAX,"reject items behind the controller");
    check(Score({0,0,2.01f},axis,1)==FLT_MAX,"respect the two-metre range");
    check(Score({0,0,.8f},axis,1)<direct,"prefer the closer of two aligned items");
    check(std::fabs(Score({.27f,0,1.5f},axis,1.5f)-nearMiss)<1.e-6f,
        "world scale preserves the cone and target ranking");

    check(AtTorso({.35f,-.5f,.37f}),"preserve off-centre chest deposits");
    check(AtTorso({0,-.77f,.2f}),"preserve waist deposits");
    check(!AtTorso({0,-.5f,.40f}),"require a closer deposit at the front edge");
    check(AtTorso({0,-.5f,.44f},.49f),"accept a loose weapon held farther from the chest");
    check(!AtTorso({0,-.5f,.50f},.49f),"keep a deliberate chest approach for a loose weapon");
    check(!AtTorso({0,-.1f,.2f}),"keep head gestures outside the deposit zone");
    if(!failures)std::puts("World pickup aim and torso deposit checks passed.");
    return failures?1:0;
}
