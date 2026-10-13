#include "../ThirdParty/3Dmigoto/DirectX11/ControllerGripCalibration.h"
#include <cstdlib>
#include <limits>
static void require(bool result){if(!result)std::abort();}
static FILE* temporary(){FILE* file=nullptr;require(!tmpfile_s(&file)&&file);return file;}
static void rotation(unsigned axis,float angle,float out[12]) {
    std::memset(out,0,48);out[0]=out[5]=out[10]=1;
    const unsigned a=(axis+1)%3,b=(axis+2)%3;
    out[a*4+a]=out[b*4+b]=std::cos(angle);out[a*4+b]=-std::sin(angle);out[b*4+a]=std::sin(angle);
}
int main(int argc,char** argv) {
    using namespace ControllerGripCalibration;using namespace NativeVisualReplay;
    require(argc==2);FILE* fixtures=nullptr;require(!fopen_s(&fixtures,argv[1],"rb"));
    unsigned count=0;require(std::fread(&count,4,1,fixtures)==1&&count<4096&&count);
    unsigned cases=0;
    for(unsigned f=0;f<count;++f) {
        unsigned kind;float component[12];require(std::fread(&kind,4,1,fixtures)==1);
        require(std::fread(component,48,1,fixtures)==1);require(kind>0&&kind<5);
        for(unsigned axis=0;axis<3;++axis)for(int step=-12;step<=12;++step) {
            float raw[12],grip[12],adjusted[12],inverse[12],local[12];rotation(axis,step*.25f,raw);
            raw[3]=.25f;raw[7]=-.12f;raw[11]=-.6f;MountMultiply(raw,component,grip);
            Offset identity;require(identity.Apply(grip,adjusted));
            for(unsigned i=0;i<12;++i)require(adjusted[i]==grip[i]);
            Offset correction;require(correction.Adjust(false,0,.017f));require(correction.Adjust(false,1,-.023f));
            require(correction.Adjust(false,2,.041f));require(correction.Adjust(true,axis,.41f));
            require(correction.Apply(grip,adjusted));require(MountInverse(grip,inverse));MountMultiply(inverse,adjusted,local);
            for(unsigned i=0;i<12;++i)require(std::fabs(local[i]-correction.local[i])<2e-6f);
            ++cases;
        }
    }
    require(std::fgetc(fixtures)==EOF);std::fclose(fixtures);
    State state;require(state.preview[0].Adjust(false,0,.021f));require(state.preview[1].Adjust(true,1,.4f));
    FILE* file=temporary();require(state.Save(file,0));std::rewind(file);State loaded;require(loaded.Load(file));std::fclose(file);
    require(std::fabs(loaded.preview[0].position[0]-.021f)<1e-8f);require(loaded.preview[1].rotation[1]==0);
    require(state.committed[1].rotation[1]==0);require(state.preview[1].rotation[1]==.4f);
    file=temporary();require(state.Save(file,1));std::rewind(file);require(loaded.Load(file));std::fclose(file);
    require(loaded.preview[0].position[0]==.021f);require(loaded.preview[1].rotation[1]==.4f);
    // Valid old grip-local documents are also rejected: their axes differ from
    // palm-local offsets. Rejection must leave both hands untouched.
    const char* invalid[]={".09 -.19 .002 -.94 -1.04 -.52\n",
        "METRO_HANDGRIP 1\n.02 0 0 0 0 0\n0 0 0 .4 0 0\n",
        "METRO_HANDPALM 1\n0 0 0 0 0 0\n0 0 0 0 0 0\n",
        "METRO_HANDPALM 3\n0 0 0 0 0 0\n0 0 0 0 0 0\n",
        "METRO_HANDPALM 2\n.02 0 0 0 0 0\n0 0 0 0", "METRO_HANDPALM 2\n0 0 0 0 0 0\n0 0 0 0 0 0\njunk",
        "METRO_HANDPALM 2\n0 0 0 0 0 0\n0 0 nan 0 0 0", "METRO_HANDPALM 2\n0 0 0 0 0 0\n.8 0 0 0 0 0"};
    for(const auto* text:invalid){file=temporary();std::fputs(text,file);std::rewind(file);const auto before=loaded;
        require(!loaded.Load(file));require(!std::memcmp(&before,&loaded,sizeof(loaded)));std::fclose(file);}
    Offset bad;require(!bad.Adjust(false,-1,.1f));require(!bad.Adjust(false,3,.1f));
    require(!bad.Adjust(true,0,std::numeric_limits<float>::quiet_NaN()));
    require(bad.Adjust(false,0,100.f)&&bad.position[0]==.75f);require(bad.Adjust(true,1,-100.f)&&bad.rotation[1]==-Pi);
    std::printf("PASS %u controller/profile/local calibration cases, independent apply/persistence and malformed files\n",cases);
}
