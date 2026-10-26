#include "../ThirdParty/3Dmigoto/DirectX11/GasMaskDamage.h"
#include <cstdio>
#include <cstdlib>
#include <limits>
#include <initializer_list>
#include <Windows.h>
#include <cstring>
#if defined(METRO_NEXTGEN_EXPERIMENTAL)
// Exercise the scoped Next-Gen reader against the same native-layout fixture;
// this does not claim executable-identity or live-object acceptance.
namespace NativeGameBuild { inline bool ExperimentalNextGen(){return true;} }
static const unsigned equipmentGetter=0x4E3B80,maskGetter=0x1C2A50;
#else
static const unsigned equipmentGetter=0x4F70D0,maskGetter=0x1D6440;
#endif
#include "../ThirdParty/3Dmigoto/DirectX11/GasMaskDamageRead.inl"
static unsigned checks=0;
static void check(bool ok){++checks;if(!ok){std::printf("FAIL %u\n",checks);std::exit(1);}}
int main(){
    const float thresholds[]={1.f,.9f,.8f,.7f,.6f,.5f,.4f,.3f,.2f,.1f};
    const char* meshes[]={"o2bone","o2bone","o2bone","o3bone","o3bone","o3bone","o4bone","o4bone","o5bone","o5bone"};
    const int intact=GasMaskDamage::Select(.8499999642372131f,thresholds,10);
    const int cracked=GasMaskDamage::Select(.2499999850988388f,thresholds,10);
    check(intact==1&&!GasMaskDamage::CrackedMesh(meshes[intact]));
    check(cracked==7&&GasMaskDamage::CrackedMesh(meshes[cracked]));
    // Exact native boundaries: equality belongs to the lower-health entry.
    for(int i=0;i<10;++i){
        check(GasMaskDamage::Select(thresholds[i],thresholds,10)==i);
        if(i)check(GasMaskDamage::Select(std::nextafter(thresholds[i],1.f),thresholds,10)==i-1);
    }
    // Damage -> replacement -> damage has no cached sticky appearance.
    for(float health:{.25f,1.f,.85f,.25f}){
        const int selected=GasMaskDamage::Select(health,thresholds,10);
        check(selected>=0&&GasMaskDamage::CrackedMesh(meshes[selected])==(health==.25f));
    }
    check(GasMaskDamage::Select(0.f,thresholds,10)==9);
    check(GasMaskDamage::Select(-1.f,thresholds,10)==-1);
    check(GasMaskDamage::Select(1.1f,thresholds,10)==-1);
    check(GasMaskDamage::Select(std::numeric_limits<float>::quiet_NaN(),thresholds,10)==-1);
    check(GasMaskDamage::Select(.5f,nullptr,10)==-1);
    check(GasMaskDamage::Select(.5f,thresholds,0)==-1);
    const float bad[]={1,.5f,.6f};check(GasMaskDamage::Select(.7f,bad,3)==-1);
    check(!GasMaskDamage::CrackedMesh(nullptr));check(!GasMaskDamage::CrackedMesh("o2bone"));
    check(!GasMaskDamage::CrackedMesh("o9bone"));check(!GasMaskDamage::CrackedMesh("o4bones"));
    // Exercise the actual guarded reader against native-layout fixtures.
    alignas(8) BYTE player[0xB78]={}, equipment[0xF0]={}, mask[0x438]={};
    alignas(8) BYTE descriptor[0x418]={}, entries[10*0x48]={}, names[10][32]={};
    const BYTE* equipmentVT[0xD0/8]={};const BYTE* itemVT[0x438/8]={};
    auto pointer=[](BYTE* destination,const void* value){std::memcpy(destination,&value,sizeof(value));};
    pointer(player+0xB70,equipment);pointer(equipment,equipmentVT);
    pointer(equipment+0x58,mask+0x430);pointer(mask+0x430,itemVT);
    pointer(mask+0x1B8,descriptor+0xA8);pointer(descriptor+0x408,entries);
    equipmentVT[0xC8/8]=sGasMaskDamageModule+equipmentGetter;
    itemVT[0x430/8]=sGasMaskDamageModule+maskGetter;
    equipment[0xE8]=1;descriptor[0x412]=10;
    for(unsigned i=0;i<10;++i){std::memcpy(entries+i*0x48,thresholds+i,4);
        std::memcpy(names[i]+0x14,meshes[i],7);pointer(entries+i*0x48+0x18,names[i]);}
    for(float health:{.25f,.85f,1.f,.25f}){
        std::memcpy(mask+0x308,&health,4);check(ReadGasMaskCracked(player)==(health==.25f));}
    equipment[0xE8]=0;check(!ReadGasMaskCracked(player));equipment[0xE8]=1;
    itemVT[0x430/8]=nullptr;check(!ReadGasMaskCracked(player));
    itemVT[0x430/8]=sGasMaskDamageModule+maskGetter;
    pointer(equipment+0x58,nullptr);check(!ReadGasMaskCracked(player));
    check(!ReadGasMaskCracked(nullptr));
    std::printf("PASS %u native damage selection and reset checks\n",checks);
}
