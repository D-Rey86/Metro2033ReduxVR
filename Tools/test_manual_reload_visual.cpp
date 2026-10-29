#include "../ThirdParty/3Dmigoto/DirectX11/ManualReloadVisual.h"
#include <cassert>
#include <cstdio>
using namespace ManualReloadVisual;
int main(){
    const float gun[12]={0,-1,0,4,1,0,0,5,0,0,1,6};
    const float nativeMag[12]={1,0,0,.09f,0,1,0,-.1f,0,0,1,.39f};
    const float held[12]={1,0,0,-.4f,0,0,-1,.2f,0,1,0,-.7f};
    float delta[12],actual[12],expected[12];
    assert(MagazineDelta(gun,nativeMag,held,delta));
    MountMultiply(gun,delta,actual);MountMultiply(actual,nativeMag,actual);assert(Near(actual,held));
    float palette[1024]={};palette[0]=.125f;palette[1]=.25f;palette[2]=.5f;palette[3]=1.f;
    for(unsigned i=0;i<6;++i){const float identity[12]={1,0,0,0,0,1,0,0,0,0,1,0};std::memcpy(palette+4+i*12,identity,48);}
    float before[1024];std::memcpy(before,palette,sizeof(before));
    assert(Patch(19221,palette,1024,delta,false));
    for(unsigned i=0;i<6;++i){if(i==2||i==3){MountMultiply(delta,before+4+i*12,expected);assert(Near(palette+4+i*12,expected));}
        else assert(!std::memcmp(palette+4+i*12,before+4+i*12,48));}
    assert(!std::memcmp(palette,before,16));assert(!std::memcmp(palette+76,before+76,(1024-76)*4));
    assert(Patch(19221,palette,1024,nullptr,true));assert(Zero(palette+28)&&Zero(palette+40));
    float cartridges[1024]={};std::memcpy(cartridges+4,before+4,48);
    assert(Patch(7560,cartridges,1024,delta,false));assert(!Zero(cartridges+4));
    for(unsigned i=1;i<45;++i)assert(Zero(cartridges+4+i*12));
    assert(!Patch(7560,cartridges,543,delta,false));assert(!Patch(2184,cartridges,1024,delta,false));
    assert(Part(19221,0x79BA9F1ECFAF0CA1ull,0x6597099FD3B895DBull));
    assert(!Part(19221,0x79BA9F1ECFAF0CA1ull,0));
    float singular[12]={};assert(!MagazineDelta(singular,nativeMag,held,delta));
    {
        const float identity[12]={1,0,0,0,0,1,0,0,0,0,1,0};
        // World X maps to native Z. Preserve strict rotation identity while
        // accepting the measured two-world-ULP cancellation at 225 metres.
        float world[12];std::memcpy(world,identity,48);world[3]=225.f;
        const float native[12]={0,0,-1,0,0,1,0,0,1,0,0,0};float tolerance[3];
        assert(RigidJoinTolerance(world,world,native,tolerance));
        float reused[3],inverseWorld[12];assert(MountInverse(world,inverseWorld));
        assert(RigidJoinTolerance(world,world,native,reused,inverseWorld)&&!std::memcmp(tolerance,reused,sizeof(reused)));
        float quantized[12];std::memcpy(quantized,identity,48);quantized[11]=.000030517578125f;
        assert(!Near(quantized,identity,.00003f)&&RigidParentNear(quantized,identity,tolerance));
        quantized[11]=.001f;assert(!RigidParentNear(quantized,identity,tolerance));
        quantized[11]=0;quantized[0]+=.00004f;assert(!RigidParentNear(quantized,identity,tolerance));
        assert(!RigidJoinTolerance(singular,world,native,tolerance));
        const float positions[]={.001f,225.f,8192.f};
        for(float position:positions){
            world[3]=position;assert(RigidJoinTolerance(world,world,native,tolerance));
            const float spacing=std::nextafter(position,std::numeric_limits<float>::infinity())-position;
            std::memcpy(quantized,identity,48);quantized[11]=2*spacing;assert(RigidParentNear(quantized,identity,tolerance));
            quantized[11]=1.f;assert(!RigidParentNear(quantized,identity,tolerance));
        }
    }
    {
        // Recorded MR30 null-HMD head turn: the HUD attachment world record
        // lags the render skeleton. Strict current-joint joining must succeed
        // where the old world-record join rejects the very same native draw.
        const float idleGun[12]={1.f,0.f,0.f,-7.629394531e-06f,0.f,1.f,0.f,0.f,0.f,0.f,1.f,0.07498168945f};
        const float idleJoint[12]={1.f,-7.751879457e-05f,-5.966285244e-09f,0.08916218579f,7.751880912e-05f,1.f,7.721682778e-05f,-0.08340850472f,-5.966285244e-09f,-7.72168496e-05f,0.9999999404f,0.4495902658f};
        const float idleMagazine[12]={0.9999998808f,-0.0001856666931f,0.0002433955669f,0.08915710449f,0.0001857837924f,0.9999998808f,-0.0004810926039f,-0.09940242767f,-0.00024330616f,0.0004811377148f,0.9999998808f,0.4652404785f};
        const float turnGun[12]={0.9999998808f,0.f,0.f,0.08052062988f,0.f,0.9999998808f,0.f,0.f,0.f,0.f,0.9999999404f,0.01988983154f};
        const float turnJoint[12]={0.987303257f,-0.1521034539f,-0.04579091072f,0.08092160523f,0.1525591612f,0.9882723093f,0.006606922951f,-0.08095256984f,0.04424890876f,-0.01350886561f,0.9989292026f,0.4494117498f};
        const float turnMagazine[12]={0.9872977138f,-0.1522357613f,-0.04546569288f,0.1665802002f,0.1526645422f,0.9882591367f,0.006092269439f,-0.09714651108f,0.04400444031f,-0.01295588631f,0.9989472628f,0.4102401733f};
        const float staleRelative[12]={0.9912487268f,-0.126533404f,-0.0376200527f,0.08651733398f,0.1268253475f,0.9919100404f,0.00546841789f,-0.09730124474f,0.03662376106f,-0.01019173861f,0.9992771745f,0.3903465271f},tolerance[3]={6.067126014e-05f,2.999999924e-05f,2.999999924e-05f};
        float binding[12],relative[12],joined[12];
        assert(JointAttachment(idleGun,idleJoint,idleMagazine,binding));
        MountMultiply(turnJoint,binding,relative);MountMultiply(turnGun,relative,joined);
        assert(RigidParentNear(joined,turnMagazine,tolerance));
        MountMultiply(turnGun,staleRelative,joined);assert(!RigidParentNear(joined,turnMagazine,tolerance));
        float invalidJointParent[12]={};assert(!JointAttachment(invalidJointParent,idleJoint,idleMagazine,binding));
        assert(!JointAttachment(idleGun,idleJoint,idleMagazine,nullptr));
    }
    std::puts("PASS: shared rigid/skinned magazine transform, fixed receiver and metadata preservation, hidden cartridges and singular rejection");
}
