#include "../ThirdParty/3Dmigoto/DirectX11/NativeArmTwist.h"
#include "../ThirdParty/3Dmigoto/DirectX11/ArmEquipmentDefault.h"
#include <cstdlib>
using namespace ArmGeometryCore06;
static unsigned checks=0;
static void Check(bool value){++checks;if(!value){std::fprintf(stderr,"arm equipment wrist check %u failed\n",checks);std::exit(1);}}
static void Near(const Affine& a,const Affine& b){for(unsigned i=0;i<12;++i)Check(std::fabs(a.m[i]-b.m[i])<3e-6f);}
int main(int argc,char** argv){
    const auto* bind=Bindings();Check(bind!=nullptr);
    float palette[964]={};
    for(unsigned row=0;row+12<=964;row+=12){palette[row+4]=palette[row+9]=palette[row+14]=1;}
    // Acquire the actual shipped bind chart, then use the shipping solver and
    // pronation code. A fixed palm position with every wrist angle must leave
    // the equipment's pre-pronation targets invariant, while skin still rolls.
    HandArmNativeReference::Sample sample;sample.frame=1;sample.generation=1;
    sample.floats=964;sample.palette=palette;sample.parent=HandFingerPose::Identity();
    Check(AcquireReference(sample,sample));
    const auto placement=ArmEquipment::DefaultKnifePlacement();Check(ArmEquipment::Valid(placement));
    if(argc==2){
        FILE* file=nullptr;Check(fopen_s(&file,argv[1],"r")==0&&file);
        unsigned version=0;ArmEquipment::Placement saved;
        Check(fscanf_s(file,"METRO_ARM_KNIFE %u %u",&version,&saved.segment)==2&&version==1);
        for(unsigned i=0;i<12;++i)Check(fscanf_s(file," %f",saved.local.m+i)==1);
        std::fclose(file);Check(saved.segment==placement.segment);
        Check(!std::memcmp(saved.local.m,placement.local.m,48));
    }else Check(argc==1);
    const auto body=HandFingerPose::Identity();
    const float rest[3]={float(reference.source[0].shoulder.x),float(reference.source[0].shoulder.y),float(reference.source[0].shoulder.z)};
    for(unsigned pose=0;pose<3;++pose){
        auto palm=bind->palmBind[0];palm.m[3]+=.025f*pose;palm.m[7]-=.02f*pose;
        float neutral[4][12];Check(SolveSide(0,palm.m,rest,body.m,nullptr,neutral));
        // Roll about the measured axis in the palm frame. The solved elbow
        // may already bend away from this axis. Rolling about that elbow
        // would also change the wrist's bend hint.
        Vector axis;
        Check(Normalize(Subtract(Point(palm,Rig().palmElbowDirection[0]),P(palm)),axis));
        ArmEquipment::Frame frame;frame.segments[1].rigid=A(neutral[1]);
        Check(StretchAtPivot(frame.segments[1].rigid,stretchAxes[0][1],stretchFactors[0][1],frame.segments[1].deformed));
        Affine expected;Check(ArmEquipment::Pose(frame,placement,expected));
        bool skinMoved=false;
        for(int degrees=-360;degrees<=360;degrees+=5){
            Affine turn;Check(TwistAtPivot(axis,P(palm),degrees*0.017453292519943295,turn));
            const auto wrist=HandFingerPose::Multiply(turn,palm);float joints[4][12];
            Check(SolveSide(0,wrist.m,rest,body.m,nullptr,joints));
            Near(A(joints[1]),A(neutral[1]));Near(A(joints[3]),A(neutral[3]));
            frame.segments[1].rigid=A(joints[1]);
            Check(StretchAtPivot(frame.segments[1].rigid,stretchAxes[0][1],stretchFactors[0][1],frame.segments[1].deformed));
            Affine actual;Check(ArmEquipment::Pose(frame,placement,actual));Near(actual,expected);
            const auto beforeCuff=A(joints[1]),beforeUpper=A(joints[2]),beforeUpperTwist=A(joints[3]);
            SleeveTwist twist;bool held;Check(ArmForearmTwist06::ApplySide(0,joints,wrist.m,nullptr,1./90,&twist,&held));
            Check(Length(Subtract(P(A(joints[1])),P(beforeCuff)))<3e-6);
            Near(A(joints[2]),beforeUpper);Near(A(joints[3]),beforeUpperTwist);
            for(unsigned i=0;i<12;++i)if(std::fabs(joints[1][i]-neutral[1][i])>.05f)skinMoved=true;
            ArmEquipment::Placement restored;Check(ArmEquipment::Relative(frame,1,actual,restored));Near(restored.local,placement.local);
        }
        Check(skinMoved);
    }
    std::printf("Arm equipment wrist: %u checks passed\n",checks);
}
