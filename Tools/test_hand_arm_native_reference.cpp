#include "../ThirdParty/3Dmigoto/DirectX11/HandArmNativeReference.h"
#include <fstream>
#include <vector>
#include <cstdio>
#include <cstdlib>
#include <limits>
using namespace HandArmNativeReference;
static unsigned checks=0;
static void Require(bool value){++checks;if(!value){std::fprintf(stderr,"Failed native reference check %u\n",checks);std::exit(1);}}
static void Close(const Affine& a,const Affine& b){for(unsigned i=0;i<12;++i)Require(std::fabs(a.m[i]-b.m[i])<0.000003f);}
int main(int argc,char** argv){
    if(argc!=3)return 2;
    std::ifstream asset(argv[1],std::ios::binary);if(!asset)return 2;
    std::vector<unsigned char> bytes((std::istreambuf_iterator<char>(asset)),{});
    Require(bytes.size()==HandArmRigData::ByteWidth);HandArmRigData::Rig rig;
    Require(HandArmRigData::Decode(bytes.data(),bytes.size(),bytes.data()+40,bytes.data()+72,rig));
    FILE* file=nullptr;Require(!fopen_s(&file,argv[2],"rb")&&file);
    char tag[4];unsigned count=0;Require(fread(tag,4,1,file)==1&&!std::memcmp(tag,"NRF1",4)&&fread(&count,4,1,file)==1&&count==128);
    for(unsigned n=0;n<count;++n){
        Sample samples[2];float palettes[2][964];Affine expected[12];
        for(unsigned i=0;i<2;++i){auto& sample=samples[i];sample.floats=964;sample.palette=palettes[i];
            Require(fread(&sample.frame,4,1,file)==1&&fread(&sample.generation,8,1,file)==1
                &&fread(sample.parent.m,48,1,file)==1&&fread(palettes[i],3856,1,file)==1);}
        Require(fread(expected,sizeof(expected),1,file)==1);Reference reference;
        Require(Prepare(rig,samples[0],samples[1],reference));
        for(unsigned i=0;i<8;++i)Close(reference.joints[i],expected[i]);
        for(unsigned side=0;side<2;++side){Close(reference.palms[side],expected[8+side]);Close(reference.palmFromLower[side],expected[10+side]);}
        // The shared skeleton is carried by different compact palettes in the
        // three combined outfits. Recover the same measured reference without
        // substituting normal clothing or touching the input palette.
        for(unsigned family=1;family<=3;++family){
            const auto kind=HandArmFamily::Kind(family);const auto& layout=HandArmFamily::Get(kind);
            float combined[964]={};
            for(unsigned side=0;side<2;++side){
                for(unsigned joint=0;joint<4;++joint)
                    std::memcpy(combined+(layout.twists[side][joint]+1)*4,
                        palettes[0]+(side*12+joint*3+1)*4,48);
                std::memcpy(combined+(layout.palms[side]+1)*4,
                    palettes[1]+((side?105:51)+1)*4,48);
            }
            float unchanged[964];std::memcpy(unchanged,combined,sizeof(combined));
            auto sample=samples[0];sample.palette=combined;Reference mapped;
            Require(Prepare(rig,sample,sample,mapped,kind));
            Require(!std::memcmp(combined,unchanged,sizeof(combined)));
            for(unsigned i=0;i<8;++i)Close(mapped.joints[i],reference.joints[i]);
            for(unsigned side=0;side<2;++side){Close(mapped.palms[side],reference.palms[side]);Close(mapped.palmFromLower[side],reference.palmFromLower[side]);}
            combined[(layout.twists[0][0]+1)*4]=std::numeric_limits<float>::quiet_NaN();
            const auto original=mapped;Require(!Prepare(rig,sample,sample,mapped,kind));
            Require(!std::memcmp(&original,&mapped,sizeof(mapped)));
        }
        auto reject=[&](Sample sleeve,Sample hands){Reference unchanged=reference;
            Require(!Prepare(rig,sleeve,hands,unchanged));Require(!std::memcmp(&unchanged,&reference,sizeof(reference)));};
        auto bad=samples[1];++bad.frame;reject(samples[0],bad);
        bad=samples[1];++bad.generation;reject(samples[0],bad);
        bad=samples[0];bad.generation=0;reject(bad,samples[1]);
        bad=samples[0];bad.palette=nullptr;reject(bad,samples[1]);
        bad=samples[1];bad.floats=963;reject(samples[0],bad);
        bad=samples[1];bad.parent.m[3]+=.1f;reject(samples[0],bad);
        for(unsigned side=0;side<2;++side){
            const unsigned fore=(1+(side?99:45))*4;
            const float saved=palettes[1][fore+3];palettes[1][fore+3]+=.1f;reject(samples[0],samples[1]);palettes[1][fore+3]=saved;
            const unsigned palm=(1+(side?105:51))*4;
            const float savedPalm=palettes[1][palm+3];palettes[1][palm+3]+=.1f;reject(samples[0],samples[1]);palettes[1][palm+3]=savedPalm;
        }
        // A common rigid transport preserves the recovered relative wrist chart.
        const float translation[3]={.25f,-.13f,.07f};const float angle=.4f;
        const HandFingerPose::Quaternion q={0,std::sin(angle*.5f),0,std::cos(angle*.5f)};
        const auto turn=HandFingerPose::Transform(q,translation);
        Sample transported[2]={samples[0],samples[1]};
        for(auto& sample:transported)sample.parent=HandFingerPose::Multiply(turn,sample.parent);
        Reference moved;Require(Prepare(rig,transported[0],transported[1],moved));
        for(unsigned i=0;i<8;++i)Close(moved.joints[i],HandFingerPose::Multiply(turn,reference.joints[i]));
        for(unsigned side=0;side<2;++side)Close(moved.palmFromLower[side],reference.palmFromLower[side]);
    }
    Require(fgetc(file)==EOF&&!ferror(file));fclose(file);
    std::printf("Native paired-frame acquisition, NumPy matrix oracle, covariance and atomic rejection passed: %u checks\n",checks);
}
