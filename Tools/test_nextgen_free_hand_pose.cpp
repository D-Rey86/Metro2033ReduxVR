#include "../ThirdParty/3Dmigoto/DirectX11/NextGenFreeHandPose.h"
#include "../ThirdParty/3Dmigoto/DirectX11/NextGenArmPalette.h"
#include "../ThirdParty/3Dmigoto/DirectX11/NextGenHandContact.h"
#include <cstdlib>
#include <limits>
#include <initializer_list>
static unsigned checks=0;
static void CheckAt(bool value,unsigned line){++checks;if(!value){std::fprintf(stderr,"FAIL %u at line %u\n",checks,line);std::exit(1);}}
#define Check(value) CheckAt((value),__LINE__)
static const float identity[12]={1,0,0,0,0,1,0,0,0,0,1,0};
static void Pose(float angle,float x,float y,float z,float out[12]){
    const float c=std::cos(angle),s=std::sin(angle);
    const float m[12]={c,0,s,x,0,1,0,y,-s,0,c,z};std::memcpy(out,m,48);
}
static bool Near(const float* a,const float* b){for(unsigned i=0;i<12;++i)if(std::fabs(a[i]-b[i])>0.000003f)return false;return true;}
static void Write(uint32_t magic,const float rows[18][12],size_t bytes=864){
    FILE* file=nullptr;Check(!fopen_s(&file,"pose.bin","wb")&&file);
    Check(std::fwrite(&magic,4,1,file)==1&&std::fwrite(rows,bytes,1,file)==1);std::fclose(file);
}
int main(){
    using NextGenFreeHandPose::Pose;
    Pose approved;Check(approved.Initialize(nullptr)&&approved.Approved());
    float palette[964],native[964];for(unsigned i=0;i<964;++i)palette[i]=float(i);
    std::memcpy(native,palette,sizeof(native));Check(!approved.Apply(nullptr,964));
    Check(!approved.Apply(palette,219)&&!std::memcmp(palette,native,sizeof(native)));
    Check(approved.Apply(palette,964));Check(!std::memcmp(palette,native,16));
    Check(!std::memcmp(palette+220,native+220,(964-220)*4));
    Check(!std::memcmp(palette+4,NextGenFreeHandPose::ApprovedRows(),864));
    for(unsigned frame=0;frame<80;++frame){
        float parent[12],mount[12],correction[12],constrained[12],inverse[12],delta[12],expected[12],temporary[12],actual[12];
        ::Pose(float(frame)*.03f,.1f,-.2f,.6f,parent);
        ::Pose(float(frame)*-.07f,-.2f,.3f,-.7f,mount);
        ::Pose(float(frame)*.02f,.03f,-.04f,.05f,correction);
        std::memcpy(constrained,parent,48);constrained[3]+=.03f;constrained[7]-=.02f;constrained[11]+=.04f;
        Check(approved.Apply(palette,964));
        Check(NextGenArmPalette::Left(palette,parent,mount));
        Check(NextGenArmPalette::Left(palette,parent,constrained));
        Check(NativeVisualReplay::MountInverse(parent,inverse));
        NativeVisualReplay::MountMultiply(constrained,inverse,delta);
        NativeVisualReplay::MountMultiply(delta,mount,temporary);
        NativeVisualReplay::MountMultiply(correction,temporary,expected);
        Check(approved.ContactParent(palette,964,parent,correction,actual)&&Near(actual,expected));
        // Finger articulation and arm IK do not change the palm's posed-model
        // parent. The existing Legacy contact box has this same contract.
        std::memcpy(palette+4,identity,48);std::memcpy(palette+184,identity,48);
        Check(approved.ContactParent(palette,964,parent,correction,actual)&&Near(actual,expected));
        Check(!std::memcmp(palette+220,native+220,(964-220)*4));
        std::memcpy(actual,identity,48);palette[208]=std::numeric_limits<float>::quiet_NaN();
        Check(!approved.ContactParent(palette,964,parent,correction,actual)&&!std::memcmp(actual,identity,48));
    }
    float rows[18][12];std::memcpy(rows,NextGenFreeHandPose::ApprovedRows(),864);
    Write(0x4C485031,rows);Pose exact;Check(exact.Initialize("pose.bin")&&exact.Approved());
    rows[17][3]+=.1f;Write(0x4C485031,rows);Pose different;
    Check(different.Initialize("pose.bin")&&!different.Approved());
    Check(different.Apply(palette,964)&&!std::memcmp(palette+4,rows,864));
    float out[12];std::memcpy(out,identity,48);
    Check(!different.ContactParent(palette,964,identity,identity,out)&&!std::memcmp(out,identity,48));
    rows[0][0]=std::numeric_limits<float>::quiet_NaN();Write(0x4C485031,rows);Pose invalid;
    Check(invalid.Initialize("pose.bin")&&invalid.Approved());
    Write(0x4C485031,rows,48);Pose shortFile;Check(shortFile.Initialize("pose.bin")&&shortFile.Approved());
    Write(0,rows);Pose wrongTag;Check(wrongTag.Initialize("pose.bin")&&wrongTag.Approved());
    for(auto family:{HandArmFamily::Kind::Armory,HandArmFamily::Kind::Late,HandArmFamily::Kind::Opening}){
        float familyNative[964];std::memcpy(familyNative,native,sizeof(native));
        for(unsigned bone=0;bone<80;++bone)
            ::Pose(float(bone)*.01f,float(bone)*.001f,0,0,familyNative+4+bone*12);
        const auto& layout=HandArmFamily::Get(family);
        const unsigned palm=(layout.palms[0]+1)*4;
        const unsigned bones=family==HandArmFamily::Kind::Armory?20:family==HandArmFamily::Kind::Late?23:21;
        for(unsigned frame=0;frame<24;++frame){
            float parent[12],mount[12],correction[12],inverse[12],expected[12],temporary[12],actual[12];
            ::Pose(float(frame)*.13f,.3f,-.5f,.4f,parent);
            ::Pose(float(frame)*-.09f,-.2f,.1f,-.8f,mount);
            ::Pose(float(frame)*.03f,-.04f,.03f,.02f,correction);
            std::memcpy(palette,familyNative,sizeof(familyNative));
            Check(!approved.Apply(palette,palm+11,family)&&!std::memcmp(palette,familyNative,sizeof(familyNative)));
            Check(approved.Apply(palette,964,family));
            Check(!std::memcmp(palette+4+bones*12,familyNative+4+bones*12,(964-4-bones*12)*4));
            if(family==HandArmFamily::Kind::Late){
                Check(!std::memcmp(palette+4,familyNative+4,12*4));
                Check(!std::memcmp(palette+(48+1)*4,familyNative+(48+1)*4,24*4));
                for(unsigned i=0;i<15;++i)Check(!std::memcmp(palette+(3+3*i+1)*4,NextGenFreeHandPose::ApprovedRows()[i],48));
            }
            Check(NextGenArmPalette::Left(palette,parent,mount,bones));
            NativeVisualReplay::MountMultiply(correction,mount,expected);
            Check(approved.ContactParent(palette,964,parent,correction,actual,family)&&Near(actual,expected));
            // Change forearm channels as IK does; the completed palm chart is retained.
            for(unsigned i=0;i<2;++i)std::memcpy(palette+(layout.twists[0][i]+1)*4,identity,48);
            Check(approved.ContactParent(palette,964,parent,correction,actual,family)&&Near(actual,expected));
            Check(NativeVisualReplay::MountInverse(parent,inverse));
            NativeVisualReplay::MountMultiply(inverse,mount,temporary);
            (void)temporary;
            Check(!different.ContactParent(palette,964,parent,correction,actual,family)
                ||family==HandArmFamily::Kind::Opening);
        }
    }
    for(unsigned shape=1;shape<=2;++shape){
        const auto* box=NextGenHandContact::ModelFromBox(shape);const auto half=NextGenHandContact::HalfSize(shape);
        Check(box&&ControllerGripPose::Rigid(box)&&half.x>0&&half.y>0&&half.z>0);
        for(unsigned frame=0;frame<32;++frame){
            float controller[12],item[12],calibration[12],model[12],expected[12],actual[12],inverse[12];
            ::Pose(float(frame)*.11f,.2f,-.3f,-.5f,controller);
            ::Pose(float(frame)*-.07f,-.4f,.1f,-.6f,item);
            ::Pose(float(frame)*.03f,.02f,.03f,.04f,calibration);
            const float eye[3]={.031f,-.002f,.001f};
            NativeVisualReplay::MountMultiply(controller,calibration,model);
            model[3]+=eye[0];model[7]+=eye[1];model[11]+=eye[2];
            NativeVisualReplay::MountMultiply(model,box,expected);
            Check(NextGenHandContact::ContactInHandle(shape,controller,calibration,item,eye,actual));
            NativeVisualReplay::MountMultiply(item,actual,inverse);Check(Near(inverse,expected));
        }
    }
    Check(!NextGenHandContact::ModelFromBox(0)&&!NextGenHandContact::ModelFromBox(3));
    const float eye[3]={};Check(!NextGenHandContact::ContactInHandle(3,identity,identity,identity,eye,out));
    Check(exact.Initialize("pose.bin")&&exact.Approved());
    Check(!std::remove("pose.bin"));Pose missing;Check(missing.Initialize("pose.bin")&&missing.Approved());
    std::printf("NextGen frozen pose/contact: %u checks passed\n",checks);
}
