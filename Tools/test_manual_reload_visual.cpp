#include "../ThirdParty/3Dmigoto/DirectX11/ManualReloadVisual.h"
#include "../ThirdParty/3Dmigoto/DirectX11/ReloadMagazineAppearance.h"
#include <cassert>
#include <cstdio>
#include <memory>
using namespace ManualReloadVisual;
int main(){
    {
        // A fresh strip uses reserve-derived count, independently of the gun's
        // last snapshot. Empty native rows must stay invisible, and body rows
        // outside the strip must never replay receiver geometry.
        using namespace ReloadMagazineAppearance;
        std::unique_ptr<StripPoses> poses(new StripPoses);
        const float identity[12]={1,0,0,0,0,1,0,0,0,0,1,0};
        for(unsigned count=0;count<=30;++count){
            std::memcpy(poses->bones[count][0],identity,48);
            for(unsigned bone=1;bone<=count;++bone){
                std::memcpy(poses->bones[count][bone],identity,48);
                poses->bones[count][bone][3]=float(count*100+bone);
            }
        }
        Snapshot appearance;appearance.mask=7;appearance.lifetime=73;appearance.asset=19;appearance.strip=true;
        for(unsigned part=0;part<3;++part){
            for(unsigned word=0;word<4;++word){appearance.palette[part][word]=float(part*10+word);appearance.material[part][word]=float(part*20+word);}
            for(unsigned word=4;word<PaletteFloats;++word)appearance.palette[part][word]=123.f;
        }
        for(unsigned count: {30u,9u,0u,1u,29u}){
            assert(ApplyFresh(*poses,count,appearance));
            assert(appearance.lifetime==73&&appearance.asset==19&&appearance.mask==7);
            assert(Near(appearance.palette[0]+64,identity));
            for(unsigned part=0;part<3;++part){
                for(unsigned word=0;word<4;++word){assert(appearance.palette[part][word]==float(part*10+word));assert(appearance.material[part][word]==float(part*20+word));}
                for(unsigned bone=0;bone<80;++bone){
                    const float* value=appearance.palette[part]+4+bone*12;
                    if(!part){if(bone!=5)assert(Zero(value));}
                    else if(bone<count)assert(Near(value,poses->bones[count][bone+1]));
                    else assert(Zero(value));
                }
            }
        }
        Snapshot before=appearance;
        assert(!ApplyFresh(*poses,31,appearance)&&!std::memcmp(&before,&appearance,sizeof(before)));
        appearance.mask=3;before=appearance;
        assert(!ApplyFresh(*poses,30,appearance)&&!std::memcmp(&before,&appearance,sizeof(before)));
    }
    {
        // Bastard LOD0 palettes measured from the native mesh and live draws.
        // Its feed strip is part of the receiver draw, so every other receiver
        // bone must retain its exact bytes when moving or hiding the strip.
        const float identity[12]={1,0,0,0,0,1,0,0,0,0,1,0};
        const float shift[12]={1,0,0,.2f,0,1,0,-.1f,0,0,1,.3f};
        float palette[148]={1,2,3,4},before[148];
        for(unsigned i=0;i<12;++i)std::memcpy(palette+4+i*12,identity,48);
        std::memcpy(before,palette,sizeof(before));
        assert(Bones(16251,Family::Bastard)==12&&Global(16251,5,Family::Bastard)==5);
        assert(Global(16251,11,Family::Bastard)==41);
        assert(!Part(16251,0x79BA9F1ECFAF0CA1ull,0x6597099FD3B895DBull));
        assert(Part(16251,0x79BA9F1ECFAF0CA1ull,0x6597099FD3B895DBull,Family::Bastard));
        assert(Patch(16251,palette,148,shift,false,nullptr,Family::Bastard));
        assert(Near(palette+64,shift));
        for(unsigned i=0;i<12;++i)
            if(i!=5)assert(!std::memcmp(palette+4+i*12,before+4+i*12,48));
        assert(!std::memcmp(palette,before,16));
        assert(Patch(16251,palette,148,nullptr,true,nullptr,Family::Bastard));
        assert(Zero(palette+64));
        assert(!Patch(16251,palette,147,nullptr,true,nullptr,Family::Bastard));
        float rounds[364]={};
        std::memcpy(rounds+4,identity,48);
        assert(Patch(4320,rounds,364,shift,false,nullptr,Family::Bastard));
        assert(Near(rounds+4,shift));
        for(unsigned i=1;i<30;++i)assert(Zero(rounds+4+i*12));
    }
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
        // Open Duplet draw during a right-stick turn in Lost Tunnels.
        const float world[12]={
            .2673217356f,.0084046908f,-.9635706544f,415.7807007f,
            0,.9999619126f,.0087221107f,2.283309221f,
            .9636073112f,-.0023316101f,.2673115730f,-.7500981092f};
        const float view[12]={
            .3621864915f,0,.9321056604f,-149.8274994f,
            0,1,0,-2.268308640f,
            -.9321056604f,0,.3621864915f,387.8092651f};
        const float correction[12]={
            .9950040579f,0,-.0998334438f,.031494140625f,
            0,.9999999404f,0,0,
            .0998334438f,0,.9950041771f,0};
        const float cpu[12]={
            1.000000119f,0,0,.03044128418f,
            0,.9999620318f,.0087221116f,.01500058174f,
            -2.980232239e-8f,-.0087221116f,.9999619126f,-.01708984375f};
        float submitted[12]={
            .9999998808f,0,2.980232239e-8f,.03040313721f,
            0,.9999618530f,.0087221097f,.01500010490f,
            0,-.0087221116f,.9999619722f,-.01708984375f};
        float inverseCorrection[12],tolerance[3];
        assert(MountInverse(correction,inverseCorrection));
        assert(RigidJoinTolerance(world,world,submitted,tolerance));
        assert(!RigidParentNear(submitted,cpu,tolerance));
        assert(ViewParentTolerance(world,view,inverseCorrection,cpu,tolerance));
        assert(RigidParentNear(submitted,cpu,tolerance));
        submitted[3]+=.001f;
        assert(!RigidParentNear(submitted,cpu,tolerance));
        submitted[3]-=.001f;
        submitted[0]+=.00004f;
        assert(!RigidParentNear(submitted,cpu,tolerance));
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
    {
        const float rest[]={0.f,0,1,.12f,0,1,0,0,-1,0,0,.21f};
        const float moved[]={0.f,-1,0,.22f,0,0,1,0,-1,0,0,.27f};
        const float laterMount[]={0.f,0,-1,.17f,0,1,0,-.02f,1,0,0,.32f};
        float local[12],parent[16]={},expectedJoint[12];
        parent[12]=3.f;
        assert(LocalRigidDelta(rest,moved,local));
        MountMultiply(laterMount,rest,parent);
        MountMultiply(laterMount,moved,expectedJoint);
        ApplyLocalRigidDelta(parent,local);
        assert(Near(parent,expectedJoint)&&parent[12]==3.f);
        const float hidden[12]={};ApplyLocalRigidDelta(parent,hidden);
        assert(Zero(parent)&&parent[12]==3.f);
    }
    std::puts("PASS: shared rigid/skinned magazine transform, fixed receiver and metadata preservation, hidden cartridges and singular rejection");
}
