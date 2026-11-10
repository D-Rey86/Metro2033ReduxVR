#include "../ThirdParty/3Dmigoto/DirectX11/ControllerHandMount.h"
#include <cstdio>
#include <cstdlib>
#include <initializer_list>
static void require(bool c) { if (!c) std::abort(); }
static void rotation(unsigned axis, float angle, float m[12]) {
    std::memset(m, 0, 12*sizeof(float)); m[0]=m[5]=m[10]=1;
    const unsigned a=(axis+1)%3,b=(axis+2)%3;
    m[a*4+a]=m[b*4+b]=std::cos(angle); m[a*4+b]=-std::sin(angle); m[b*4+a]=std::sin(angle);
}
int main() {
    using namespace NativeVisualReplay;
    unsigned cases=0; float maxError=0;
    for(bool left : {false,true}) for(unsigned axis=0;axis<3;++axis)
    for(int angle=-25;angle<=25;++angle) for(float units : {.5f,1.f,2.f})
    for(float scale : {.8f,.9f,1.f,1.1f,1.2f,1.25f,1.5f}) {
        float headGrip[12],skin[12],modelGrip[12],parent[12],camera[12];
        rotation(axis,angle*.12f,headGrip); headGrip[3]=left?-.25f:.25f; headGrip[7]=-.12f; headGrip[11]=-.6f;
        rotation((axis+1)%3,.73f,skin); skin[3]=-.42f;skin[7]=.17f;skin[11]=.83f;
        MountMultiply(skin,ControllerHandMount::BindFromGrip(left),modelGrip);
        require(ControllerHandMount::HeadParent(headGrip,modelGrip,units,scale,parent));
        float mirrored[12],normalGrip[12],mirroredGrip[12];
        require(ControllerHandMount::HeadParent(headGrip,modelGrip,units,scale,mirrored,true));
        require(!ReversesWinding(parent)&&ReversesWinding(mirrored));
        MountMultiply(parent,modelGrip,normalGrip);
        MountMultiply(mirrored,modelGrip,mirroredGrip);
        for(unsigned r=0;r<3;++r){
            require(std::fabs(mirroredGrip[r*4]+normalGrip[r*4])<4e-6f);
            for(unsigned c=1;c<4;++c)
                require(std::fabs(mirroredGrip[r*4+c]-normalGrip[r*4+c])<4e-6f);
        }
        const float expected[3]={headGrip[3]*units,headGrip[7]*units,-headGrip[11]*units};
        for(unsigned r=0;r<3;++r) {
            const float actual=parent[r*4]*modelGrip[3]+parent[r*4+1]*modelGrip[7]+parent[r*4+2]*modelGrip[11]+parent[r*4+3];
            const float error=std::fabs(actual-expected[r]);if(error>maxError)maxError=error;require(error<3e-6f);
        }
        // Both eyes share one submitted parent; undoing its exact first-eye
        // chart must recover the anatomical grip in physical tracking metres.
        rotation((axis+2)%3,.47f,camera); camera[3]=-.0315f;camera[7]=.012f;camera[11]=-.02f;
        const float firstEye[3]={-.0315f,0,0}, identity[12]={1,0,0,0,0,1,0,0,0,0,1,0};
        float submitted[12],visible[12]; require(ComposeHeadCenteredMount(parent,camera,firstEye,identity,submitted));
        MountMultiply(camera,submitted,visible);
        for(unsigned r=0;r<3;++r) {
            const float actual=(visible[r*4]*modelGrip[3]+visible[r*4+1]*modelGrip[7]+visible[r*4+2]*modelGrip[11]+visible[r*4+3]+firstEye[r])*(r==2?-1.f:1.f)/units;
            require(std::fabs(actual-headGrip[r*4+3])<3e-6f);
        }
        // Palette articulation changes only digits. The anatomical palm mount
        // always consumes the named palm rows, including held-item profiles.
        for(unsigned palmRow : {51u,54u,57u,105u,111u,117u,126u}) {
            float palette[964]={}; std::memcpy(palette+(palmRow+1)*4,skin,48);float decoded[12];
            require(ControllerHandMount::ModelFromGrip(palette,964,palmRow,left,decoded));
            for(unsigned i=0;i<12;++i)require(decoded[i]==modelGrip[i]);
            // Digit motion must not shift the anatomical mount. In Armory,
            // row 105 is a twist entry, while the named palm is row 111.
            for(unsigned row=60;row<=102;row+=3)palette[(row+1)*4+3]=float(row)*.01f;
            require(ControllerHandMount::ModelFromGrip(palette,964,palmRow,left,decoded));
            for(unsigned i=0;i<12;++i)require(decoded[i]==modelGrip[i]);
            require(!ControllerHandMount::ModelFromGrip(palette,100,palmRow,left,decoded));
        }
        // The native watch contract pins the posed and bind wrist landmarks
        // to the same target. Preserve its relative affine after replacing the
        // startup-dependent parent, including arbitrary scale and rotation.
        const float posedWrist[3]={.121f,-.138f,.595f};
        const float bindWrist[3]={-.77399525f,-.01073727f,-.01016423f};
        float watch[12], inverseHand[12], relative[12];
        require(ControllerHandMount::WristChildParent(parent,posedWrist,bindWrist,watch));
        require(MountInverse(parent,inverseHand)); MountMultiply(inverseHand,watch,relative);
        for(unsigned r=0;r<3;++r) {
            for(unsigned c=0;c<3;++c)require(std::fabs(relative[r*4+c]-(r==c?1.f:0.f))<3e-6f);
            require(std::fabs(relative[r*4+3]-(posedWrist[r]-bindWrist[r]))<3e-6f);
            const float handWrist=parent[r*4+3]+parent[r*4]*posedWrist[0]+parent[r*4+1]*posedWrist[1]+parent[r*4+2]*posedWrist[2];
            const float watchWrist=watch[r*4+3]+watch[r*4]*bindWrist[0]+watch[r*4+1]*bindWrist[1]+watch[r*4+2]*bindWrist[2];
            require(std::fabs(handWrist-watchWrist)<3e-6f);
        }
        ++cases;
    }
    std::printf("PASS %u anatomical grip/scale/skin/first-eye cases; max error %.9g\n",cases,maxError);
}
