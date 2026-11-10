#include "../ThirdParty/3Dmigoto/DirectX11/MountedTurretManipulation.h"
#include <cstdio>
#include <cstdlib>
#include <vector>
#include <limits>
#include <initializer_list>
#define require(value) do{if(!(value)){std::fprintf(stderr,"Requirement failed at line %d: %s\n",__LINE__,#value);std::abort();}}while(0)
static void close(float a,float b,float tolerance=5.e-6f){if(std::fabs(a-b)>=tolerance)std::fprintf(stderr,"Values %.9g %.9g\n",a,b);require(std::fabs(a-b)<tolerance);}
static MountedTurret::Affine yaw(float angle){
    auto a=HandFingerPose::Identity();a.m[0]=a.m[10]=std::cos(angle);
    a.m[2]=std::sin(angle);a.m[8]=-a.m[2];return a;
}
int main(int argc,char** argv){
    using namespace MountedTurret;
    Grips grips;const bool neutral[]={false,false},down[]={true,false},both[]={true,true};
    const bool valid[]={true,true},near[]={true,true},far[]={false,false};
    grips.Update(0,true,valid,down,near);require(!grips.Mask()); // held at startup
    grips.Update(1,true,valid,neutral,near);
    grips.Update(2,true,valid,down,far);require(!grips.Mask());
    grips.Update(3,true,valid,down,near);require(grips.Mask()==1); // collision completed after input
    grips.Update(4,true,valid,both,near);require(grips.Mask()==3);
    grips.Update(5,false,valid,both,near);require(!grips.Mask());
    grips.Update(6,true,valid,both,near);require(!grips.Mask()); // menu needs fresh release
    grips.Update(7,true,valid,neutral,near);grips.Update(8,true,valid,both,near);require(grips.Mask()==3);
    const bool lost[]={false,true};grips.Update(9,true,lost,both,near);require(grips.Mask()==2);
    grips.Update(10,true,valid,both,near);require(grips.Mask()==2); // tracking return cannot acquire
    grips.Update(11,true,valid,neutral,near);grips.Update(12,true,valid,down,far);
    grips.Update(14,true,valid,down,near);require(!grips.Mask()); // expired edge

    unsigned cases=0;
    for(float worldYaw:{-2.9f,-1.57f,0.f,1.1f,3.1f})for(float radius:{.2f,.65f,1.8f}){
        auto world=yaw(worldYaw);world.m[3]=103.2f;world.m[7]=31.3f;world.m[11]=-17.6f;
        const Point pivot={0,.166884f,-.115986f},local={0,.166884f,-.115986f-radius};
        const Point start=Transform(world.m,local);float angles[]={.07f,-1.35f,.02f},out[]={0,0,.02f};
        AimAnchor anchor;require(anchor.Store(world.m,pivot,start,angles));
        require(anchor.Get(world.m,start,out));close(out[0],angles[0]);close(std::remainder(out[1]-angles[1],6.283185307f),0);
        const auto radial=Transform(world.m,Add(pivot,Mul(Sub(local,pivot),2.f)));
        // These newly quantized float world points differ by a few world ULPs
        // at x=103; at a .2-unit lever that is up to 1e-4 radians. The exact
        // same-point/no-snap control above keeps its tighter tolerance.
        require(anchor.Get(world.m,radial,out));close(out[0],angles[0],1.e-4f);close(std::remainder(out[1]-angles[1],6.283185307f),0,1.e-4f);
        // Headset FOV/eye changes do not enter manipulation. A moving native
        // base retains the same local controller/hinge relationship.
        auto moved=yaw(worldYaw+.3f);moved.m[3]=100;moved.m[7]=33;moved.m[11]=-20;
        require(anchor.Get(moved.m,Transform(moved.m,local),out));close(out[0],angles[0],1.e-4f);close(out[1],angles[1]+.3f,1.e-4f);
        require(!anchor.Get(world.m,Transform(world.m,Add(pivot,Mul(Sub(local,pivot),-1.f))),out));
        ++cases;
    }
    auto identity=HandFingerPose::Identity();AimAnchor anchor;float base[]={0,0,0},out[3]={};
    require(anchor.Store(identity.m,{0,0,0},{0,0,-1},base));
    require(anchor.Get(identity.m,{-std::sin(.3f),0,-std::cos(.3f)},out));close(out[0],0);close(out[1],.3f);
    require(anchor.Get(identity.m,{0,std::sin(.2f),-std::cos(.2f)},out));close(out[0],.2f);close(out[1],0);

    std::vector<unsigned char> bytes(2800);std::memcpy(bytes.data(),"MTP1",4);
    const std::uint32_t header[]={1,56,2};std::memcpy(bytes.data()+4,header,12);
    for(unsigned i=0;i<58;++i){auto a=identity;if(i>=2)a.m[3]=float(i-2);std::memcpy(bytes.data()+16+i*48,a.m,48);}
    Pose pose;require(pose.Decode(bytes.data(),bytes.size()));
    const unsigned palms[4][2]={{51,105},{51,111},{57,126},{54,117}};
    for(unsigned family=0;family<4;++family)for(bool left:{false,true}){
        float palette[964];for(auto& f:palette)f=-567.f;
        require(pose.Apply(family,left,palette,964));
        close(palette[(palms[family][left?0:1]+1)*4+3],left?19.f:43.f);
        close(palette[(palms[family][left?1:0]+1)*4+3],-567.f);close(palette[0],-567.f);
    }
    require(!pose.Apply(4,true,nullptr,0));require(!pose.Decode(bytes.data(),bytes.size()-1));
    bytes[0]='X';require(!pose.Decode(bytes.data(),bytes.size()));bytes[0]='M';
    const float bad=std::numeric_limits<float>::quiet_NaN();std::memcpy(bytes.data()+16+96,&bad,4);
    require(!pose.Decode(bytes.data(),bytes.size()));
    if(argc==2){
        FILE* file=nullptr;fopen_s(&file,argv[1],"rb");require(file!=nullptr);
        std::vector<unsigned char> asset(2801);const auto size=fread(asset.data(),1,asset.size(),file);fclose(file);
        require(pose.Decode(asset.data(),size));
        // Both posed human hands and the native gun consume the same actual
        // skinning/world parent. This checks lock rigidity through arbitrary
        // native yaw, pitch, translation and both eye views.
        for(float angle:{-.75f,0.f,.75f})for(bool left:{false,true}){
            auto gun=yaw(angle);gun.m[3]=103;gun.m[7]=31;gun.m[11]=-17;
            auto eye=yaw(-.71f);eye.m[3]=-4;eye.m[7]=.2f;eye.m[11]=1;
            float eyeGun[12],locked[12];NativeVisualReplay::MountMultiply(eye.m,gun.m,eyeGun);
            NativeVisualReplay::MountMultiply(eyeGun,pose.grips[left?0:1].m,locked);
            const auto point=Transform(eyeGun,{pose.grips[left?0:1].m[3],pose.grips[left?0:1].m[7],pose.grips[left?0:1].m[11]});
            close(point.x,locked[3]);close(point.y,locked[7]);close(point.z,locked[11]);
            const unsigned side=left?0:1;
            float opposite[12],held[12],expected[12];
            require(pose.OppositeGripParent(side,opposite));
            NativeVisualReplay::MountMultiply(eyeGun,opposite,held);
            require(NativeVisualReplay::ReversesWinding(held));
            NativeVisualReplay::MountMultiply(held,pose.grips[side].m,locked);
            NativeVisualReplay::MountMultiply(eyeGun,pose.grips[side^1].m,expected);
            NativeVisualReplay::ReflectLocalX(expected);
            for(unsigned i=0;i<12;++i)close(locked[i],expected[i],.00002f);
        }
    }
    std::printf("Mounted turret: lifecycle, native-chart aim (%u cases), all outfit palettes, asset validation passed.\n",cases);
}
