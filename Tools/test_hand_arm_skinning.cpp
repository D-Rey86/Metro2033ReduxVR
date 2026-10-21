#include "../ThirdParty/3Dmigoto/DirectX11/HandArmSkinning.h"
#include <array>
#include <cstdio>
#include <cstring>
#include <limits>
#include <cstdlib>

static unsigned checks = 0;
static void Check(bool ok) { ++checks; if (!ok) { std::fprintf(stderr,"FAIL %u\n",checks); std::exit(1); } }
static void Frame(float out[12], float x, float y, float z) {
    const float value[12]={1,0,0,x,0,1,0,y,0,0,1,z};std::memcpy(out,value,sizeof(value));
}
int main(int argc,char** argv) {
    using namespace HandArmSkinning;
    std::array<float,128> palette{};
    for(unsigned i=0;i<palette.size();++i)palette[i]=float(i)+.25f;
    const auto original=palette;
    Channel channels[2]; channels[0].baseRow=0;channels[1].baseRow=6;
    Frame(channels[0].inverseBind,-2,3,-4);Frame(channels[0].targetGlobal,5,7,11);
    // Independent quarter-turn oracle: rotate the inverse-bind translation
    // (-2,3,-4) to (-3,-2,-4), then add the target pivot (5,7,11).
    const float quarter[12]={0,-1,0,5,1,0,0,7,0,0,1,11};
    std::memcpy(channels[0].targetGlobal,quarter,sizeof(quarter));
    Frame(channels[1].inverseBind,1,2,3);Frame(channels[1].targetGlobal,-4,5,-6);
    Check(Apply(channels,2,palette.data(),unsigned(palette.size())));
    const float expected[12]={0,-1,0,2,1,0,0,5,0,0,1,7};
    Check(!std::memcmp(palette.data()+4,expected,sizeof(expected)));
    const float second[12]={1,0,0,-3,0,1,0,7,0,0,1,-3};
    Check(!std::memcmp(palette.data()+28,second,sizeof(second)));
    for(unsigned i=0;i<palette.size();++i)
        if(!(i>=4&&i<16)&&!(i>=28&&i<40))Check(palette[i]==original[i]);
    auto reject=[&](unsigned count,unsigned floats){palette=original;Check(!Apply(channels,count,palette.data(),floats));Check(palette==original);};
    channels[1].targetGlobal[0]=std::numeric_limits<float>::quiet_NaN();reject(2,128);
    channels[1].targetGlobal[0]=1;channels[1].baseRow=0;reject(2,128);
    channels[1].baseRow=1;reject(2,128);
    channels[1].baseRow=6;reject(2,39);reject(2,15);reject(0,128);reject(MaxChannels+1,128);
    channels[1].baseRow=~0u;reject(2,128);
    channels[1].baseRow=6;channels[1].inverseBind[0]=-1;reject(2,128);
    channels[1].inverseBind[0]=1;channels[1].targetGlobal[0]=2;reject(2,128);
    Check(!Apply(nullptr,1,palette.data(),128));Check(!Apply(channels,1,nullptr,128));
    // Optional independently prepared native oracle pairs: count, full buffer,
    // bounded channel records, then NumPy-produced expected buffer. Private
    // fixtures test real inverse binds/row mappings; never commit game data.
    if(argc==2){
        FILE* file=nullptr;
#if defined(_MSC_VER)
        Check(fopen_s(&file,argv[1],"rb")==0);
#else
        file=std::fopen(argv[1],"rb");
#endif
        Check(file!=nullptr);
        unsigned magic=0,cases=0;Check(std::fread(&magic,4,1,file)==1&&magic==0x31534b41);
        Check(std::fread(&cases,4,1,file)==1&&cases>0&&cases<=4096);
        static_assert(sizeof(Channel)==100,"Native oracle record layout");
        for(unsigned c=0;c<cases;++c){
            unsigned count=0,floats=0;Check(std::fread(&count,4,1,file)==1&&count>0&&count<=MaxChannels);
            Check(std::fread(&floats,4,1,file)==1&&floats>0&&floats<=1024);
            std::array<float,1024> source{},expectedBuffer{};Channel native[MaxChannels]{};
            Check(std::fread(source.data(),4,floats,file)==floats);
            Check(std::fread(native,sizeof(Channel),count,file)==count);
            Check(std::fread(expectedBuffer.data(),4,floats,file)==floats);
            const auto before=source;
            Check(Apply(native,count,source.data(),floats));
            for(unsigned n=0;n<floats;++n){
                bool selected=false;
                for(unsigned k=0;k<count;++k)selected|=n>=(native[k].baseRow+1)*4&&n<(native[k].baseRow+1)*4+12;
                if(selected)Check(std::fabs(source[n]-expectedBuffer[n])<2e-6f);
                else Check(std::memcmp(&source[n],&before[n],4)==0);
            }
        }
        Check(std::fgetc(file)==EOF);std::fclose(file);
    }else Check(argc==1);
    std::printf("PASS %u hand/arm skinning boundary and oracle checks\n",checks);
    return 0;
}
