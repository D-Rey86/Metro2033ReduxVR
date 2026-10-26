#include "../ThirdParty/3Dmigoto/DirectX11/NextGenFreeRightHandPose.h"
#include "../ThirdParty/3Dmigoto/DirectX11/NextGenArmPalette.h"
#include <cassert>
#include <vector>
#include <limits>

static const float identity[12]={1,0,0,0,0,1,0,0,0,0,1,0};
static std::vector<unsigned char> Read(const char* path){
    FILE* file=nullptr;assert(!fopen_s(&file,path,"rb")&&file);
    assert(!std::fseek(file,0,SEEK_END));const long bytes=std::ftell(file);assert(bytes>0&&bytes%32==0);
    assert(!std::fseek(file,0,SEEK_SET));std::vector<unsigned char> result(static_cast<size_t>(bytes));
    assert(std::fread(result.data(),result.size(),1,file)==1);std::fclose(file);return result;
}
static void Skin(const unsigned char* vertex,const float* palette,const float parent[12],double out[3]){
    short packed[3];std::memcpy(packed,vertex,6);const double position[]={packed[0]*12./32768,packed[1]*12./32768,packed[2]*12./32768,1};
    double model[3]={};
    for(unsigned i=0;i<4;++i)if(vertex[24+i]){
        const float* bone=palette+(vertex[20+i]+1)*4;const double weight=vertex[24+i]/255.;
        for(unsigned r=0;r<3;++r)for(unsigned c=0;c<4;++c)model[r]+=bone[r*4+c]*position[c]*weight;
    }
    for(unsigned r=0;r<3;++r){out[r]=parent[r*4+3];for(unsigned c=0;c<3;++c)out[r]+=parent[r*4+c]*model[c];}
}
static void Case(const char* path,HandArmFamily::Kind family,unsigned bones){
    const auto bytes=Read(path);float native[964]={};
    for(unsigned i=0;i<80;++i)std::memcpy(native+4+i*12,identity,48);
    for(unsigned i=0;i<4;++i)native[i]=float(100+i);
    NextGenFreeRightHandPose::Pose pose;assert(pose.Initialize(nullptr)&&pose.Approved());
    float frozen[964];std::memcpy(frozen,native,sizeof(frozen));assert(pose.Apply(frozen,964,family));
    assert(!std::memcmp(native,frozen,(4+bones*12)*4));
    assert(!std::memcmp(native+4+2*bones*12,frozen+4+2*bones*12,(960-2*bones*12)*4));
    float saved[964];std::memcpy(saved,frozen,sizeof(saved));
    assert(!pose.Apply(frozen,964,HandArmFamily::Kind::Armory)&&!std::memcmp(saved,frozen,sizeof(saved)));
    unsigned right=0,left=0;
    for(unsigned n=0;n<40;++n){
        const float a=float(n)*.13f,c=std::cos(a),s=std::sin(a);
        const float parent[12]={c,0,s,.3f,0,1,0,-.2f,-s,0,c,.1f};
        const float target[12]={1,0,0,-.31f,0,c,-s,.09f,0,s,c,.36f};
        float moved[964];std::memcpy(moved,frozen,sizeof(moved));assert(NextGenArmPalette::Right(moved,parent,target,bones));
        assert(!std::memcmp(moved,frozen,(4+bones*12)*4));
        for(size_t v=0;v<bytes.size();v+=32){
            const auto* vertex=bytes.data()+v;bool isLeft=true,isRight=true;unsigned total=0;
            for(unsigned i=0;i<4;++i)if(vertex[24+i]){
                const unsigned row=vertex[20+i];assert(row%3==0&&row<2*bones*3);
                isLeft=isLeft&&row<bones*3;isRight=isRight&&row>=bones*3;total+=vertex[24+i];
            }
            assert(total==255&&(isLeft||isRight));
            double actual[3],expected[3];Skin(vertex,moved,parent,actual);Skin(vertex,frozen,isRight?target:parent,expected);
            for(unsigned r=0;r<3;++r)assert(std::fabs(actual[r]-expected[r])<.00001);
            if(!n){right+=isRight;left+=isLeft;}
        }
        float invalid[964],before[964];std::memcpy(invalid,frozen,sizeof(invalid));
        invalid[4+(2*bones-1)*12]=std::numeric_limits<float>::quiet_NaN();std::memcpy(before,invalid,sizeof(before));
        assert(!NextGenArmPalette::Right(invalid,parent,target,bones)&&!std::memcmp(invalid,before,sizeof(before)));
    }
    assert(left>1000&&right>1000);std::printf("40 native vertex-skin oracles pass: left=%u right=%u bones=%u\n",left,right,bones);
}
int main(int argc,char**argv){
    assert(argc==3);Case(argv[1],HandArmFamily::Kind::Normal,18);Case(argv[2],HandArmFamily::Kind::Late,23);
    std::puts("C25 right-pose transport preserves actual left vertices, headers and payload; invalid palettes are atomic");
}
