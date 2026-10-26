#include "../ThirdParty/3Dmigoto/DirectX11/NextGenLighterData.h"
#include "../ThirdParty/3Dmigoto/DirectX11/LighterFlameGeometry.h"
#include <vector>
#include <fstream>
#include <cstdio>
#include <cstdlib>
#include <limits>
#include <set>
static unsigned checks=0;
static void check(bool value){++checks;if(!value){std::printf("FAIL %u\n",checks);std::exit(1);}}
static std::vector<unsigned char> bytes(const char*name){
    std::ifstream file(name,std::ios::binary);check(bool(file));
    return std::vector<unsigned char>(std::istreambuf_iterator<char>(file),{});
}
int main(int argc,char**argv){
    if(argc!=4){std::puts("Usage: test native-vertices.bin native-indices-u16.bin native-cb8.bin");return 2;}
    const auto vertices=bytes(argv[1]),indices=bytes(argv[2]),cb=bytes(argv[3]);
    check(vertices.size()==750*32&&indices.size()==2499*2&&cb.size()==3856);
    std::set<unsigned> unique;
    for(unsigned i=0;i<2499;++i){unsigned short index;std::memcpy(&index,indices.data()+i*2,2);check(index<750);unique.insert(index);}
    check(unique.size()==750);
    float bones[36];std::memcpy(bones,cb.data()+16,sizeof(bones));
    for(unsigned sample=0;sample<40;++sample){
        // Distinct animated cap/base transforms; independent reference skins
        // every indexed vertex using the captured native VS's packed inputs.
        if(sample)for(unsigned bone=0;bone<3;++bone){
            const float angle=float(sample*(bone+1))*.017f,c=std::cos(angle),s=std::sin(angle);
            const float pose[12]={c,0,s,.001f*sample,0,1,0,.002f*bone,-s,0,c,-.001f*sample};
            std::memcpy(bones+bone*12,pose,sizeof(pose));
        }
        double reference[3]={};
        for(unsigned index:unique){const auto*v=vertices.data()+index*32;short position[3];std::memcpy(position,v,6);
            for(unsigned influence=0;influence<4;++influence){const unsigned row=v[20+influence];
                const double weight=double(v[24+influence])/255.;check(row==0||row==3||row==6||weight==0);
                if(!weight)continue;
                for(unsigned r=0;r<3;++r){const auto*b=bones+row*4+r*4;
                    reference[r]+=weight*(b[0]*position[0]*(3./8192)+b[1]*position[1]*(3./8192)
                        +b[2]*position[2]*(3./8192)+b[3])/double(unique.size());}
            }
        }
        float centre[3];check(NextGenLighterData::Centre(bones,centre));
        for(unsigned r=0;r<3;++r)check(std::abs(centre[r]-reference[r])<.0000001);
        const float parent[12]={0,0,1,.2f,0,1,0,-.3f,-1,0,0,.4f};
        const float position[3]={.111402f,-.105089f,.682597f},rotation[3]={1.058952f,-.266553f,.702228f};float pose[12];
        check(NextGenLighterData::Pose(parent,centre,position,rotation,pose));
        for(unsigned r=0;r<3;++r){double actual=pose[r*4+3],target=parent[r*4+3];
            for(unsigned c=0;c<3;++c){actual+=pose[r*4+c]*reference[c];target+=parent[r*4+c]*position[c];}
            check(std::abs(actual-target)<.0000003);
        }
    }
    const auto core=NextGenLighterData::ParticlePixel(0x7558CE26DE68F2DDull,0x82BBF56AF341C293ull);
    const auto glow=NextGenLighterData::ParticlePixel(0x7558CE26DE68F2DDull,0x96CFD5D34F624D66ull);
    check(core==0x252FCE3C8790BFBCull&&glow==0xFB0FCA1B2C641F6Eull);
    check(!NextGenLighterData::ParticlePixel(0,0x82BBF56AF341C293ull));
    check(!NextGenLighterData::ParticlePixel(0x7558CE26DE68F2DDull,0x13E269095F33DDull));
    float parameters[28]={};parameters[3]=1;parameters[7]=.5f;
    const float lighter[12]={.125f,1.f/3,8,18,1,.5f,1,0,0,0,0,0};std::memcpy(parameters+12,lighter,sizeof(lighter));
    check(LighterFlameGeometry::RenderProfile(parameters,core));
    const float spark[12]={.25f,.25f,4,16,1,2,1,0,0,.03f,0,0};std::memcpy(parameters+12,spark,sizeof(spark));
    check(!LighterFlameGeometry::RenderProfile(parameters,core));
    const float smoke[12]={.5f,1.f/3,2,6,0,1,1,0,.1f,.1f,0,0};std::memcpy(parameters+12,smoke,sizeof(smoke));
    check(!LighterFlameGeometry::RenderProfile(parameters,glow));
    bones[0]=std::numeric_limits<float>::quiet_NaN();float centre[3];check(!NextGenLighterData::Centre(bones,centre));
    std::printf("PASS %u captured-mesh skinning, centre-pivot and flame-ownership checks\n",checks);
}
