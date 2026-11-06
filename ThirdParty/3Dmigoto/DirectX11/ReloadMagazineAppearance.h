#pragma once
#include <cstdint>
#include <cstring>

// Exact native compact palettes, expressed in the detachable shell's chart.
// No packed vertex is decoded/repacked and no receiver triangle is replayed
// visibly. The first four palette words and instance material row keep their
// native bytes. Snapshots belong to the carried/dropped unit, not the gun HUD.
namespace ReloadMagazineAppearance {
constexpr unsigned PaletteFloats=964;
struct Snapshot {
    std::uint64_t lifetime=0;
    std::uintptr_t asset=0;
    unsigned mask=0;
    unsigned helsingAmount=0;
    bool dupletBundle=false;
    bool military=false;
    bool strip=false,shell=false,bullet=false,bullpup=false,beltBox=false,vsv=false,shambler=false,tikhar=false,helsing=false,hellbreath=false,bigun=false,flame=false,extended=false,aksu=false;
    float palette[3][PaletteFloats]={};
    float material[3][4]={};
};
inline unsigned RequiredMask(const Snapshot& a){return a.flame||a.hellbreath?1u:a.helsing||a.shambler||a.bigun||a.tikhar?3u:a.shell?1u:7u;}
inline unsigned Slot(unsigned indices,bool strip=false,bool bullpup=false,bool beltBox=false,bool vsv=false,bool tikhar=false,bool helsing=false,bool hellbreath=false,bool flame=false,bool aksu=false){
    if(aksu)return indices==13494?0:indices==7560?1:indices==810?2:3;
    if(flame)return indices==40740?0:3;
    if(hellbreath)return indices==4647?0:3;
    if(helsing)return indices==10926?0:indices==48?1:3;
    if(tikhar)return indices==21948?0:indices==1188?1:3;
    if(vsv)return indices==13329?0:indices==4320?1:indices==360?2:3;
    if(beltBox)return indices==12060?0:indices==972?1:indices==612?2:3;
    if(bullpup)return indices==14562?0:indices==8640?1:indices==720?2:3;
    if(strip)return indices==16251?0:indices==4320?1:indices==180?2:3;
    return indices==19221?0:indices==7560?1:indices==810?2:3;
}
// Native HUD-return visual controls sampled on the actual Kalash draw. Each
// count owns its authored cartridge/follower pose in the rigid shell's chart;
// no interpolation, guessed bullet spacing or mutation of the active gun.
struct ExtendedPoses {float bones[46][47][12]={};};
struct FreshPoses {float bones[31][47][12]={};}; // global bones 2..48
// The Bastard's shell is in the gun's body draw, rather than a rigid child.
// These exact sampled skins use bone 5's skin chart; cartridge bones 6..35
// retain their native visibility and movement. Fixed receiver bones stay zero.
struct StripPoses {float bones[31][31][12]={};};
// Exact native tube/spring/ball skins in the magazine4 chart, counts0..15.
struct FlamePose {float bones[9][12]={};};
inline bool ApplyFresh(const FlamePose& pose,unsigned amount,Snapshot& out){
    if(amount>200||out.mask!=1||!out.flame||out.strip||out.shell||out.bullpup||out.beltBox||out.vsv||out.tikhar||out.helsing||out.hellbreath)return false;
    std::memcpy(out.palette[0]+4,pose.bones,sizeof(pose.bones));return true;
}
struct HellbreathPoses {float bones[16][18][12]={};};
inline bool ApplyFresh(const HellbreathPoses& poses,unsigned amount,Snapshot& out){
    if(amount>15||out.mask!=1||!out.hellbreath||out.strip||out.shell||out.bullpup||out.beltBox||out.vsv||out.tikhar||out.helsing||out.flame)return false;
    for(auto& palette:out.palette)std::memset(palette+4,0,(PaletteFloats-4)*sizeof(float));
    std::memcpy(out.palette[0]+4+12,poses.bones[amount],18*12*sizeof(float));return true;
}
struct HelsingPoses {float bones[9][14][12]={};};
inline bool ApplyFresh(const HelsingPoses& poses,unsigned amount,Snapshot& out){
    if(amount>8||out.mask!=3||!out.helsing||out.strip||out.shell||out.bullpup||out.beltBox||out.vsv||out.tikhar||out.hellbreath||out.flame)return false;
    for(auto& palette:out.palette)std::memset(palette+4,0,(PaletteFloats-4)*sizeof(float));
    std::memcpy(out.palette[0]+4,poses.bones[amount][0],13*12*sizeof(float));std::memcpy(out.palette[1]+4,poses.bones[amount][13],48);out.helsingAmount=amount;return true;
}
struct TikharPoses {float bones[16][17][12]={};};
inline bool ApplyFresh(const TikharPoses& poses,unsigned amount,Snapshot& out){
    if(amount>15||out.mask!=3||!out.tikhar||out.strip||out.shell||out.bullpup||out.beltBox||out.vsv||out.helsing||out.hellbreath||out.flame)return false;
    std::memset(out.palette[0]+4,0,(PaletteFloats-4)*sizeof(float));
    constexpr unsigned slots[]={3,4,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24};
    for(unsigned i=0;i<17;++i)std::memcpy(out.palette[0]+4+slots[i]*12,poses.bones[amount][i],48);return true;
}
struct VSVPoses {float bones[21][22][12]={};};
inline bool ApplyFresh(const VSVPoses& poses,unsigned amount,Snapshot& out){
    if(amount>20||out.mask!=7||!out.vsv||out.strip||out.shell||out.bullpup||out.beltBox||out.tikhar||out.helsing||out.hellbreath||out.flame)return false;
    for(auto& palette:out.palette)std::memset(palette+4,0,(PaletteFloats-4)*sizeof(float));
    constexpr unsigned slots[]={2,3};
    for(unsigned i=0;i<2;++i)std::memcpy(out.palette[0]+4+slots[i]*12,poses.bones[amount][i],48);
    for(unsigned part=1;part<3;++part)std::memcpy(out.palette[part]+4,poses.bones[amount][2],20*12*sizeof(float));return true;
}
struct BeltBoxPoses {float bones[21][12][12]={};};
inline bool ApplyFresh(const BeltBoxPoses& poses,unsigned amount,Snapshot& out){
    if(amount>20||out.mask!=7||!out.beltBox||out.strip||out.shell||out.bullpup||out.vsv||out.tikhar||out.helsing||out.hellbreath||out.flame)return false;
    for(auto& p:out.palette)std::memset(p+4,0,(PaletteFloats-4)*sizeof(float));
    std::memcpy(out.palette[0]+4+3*12,poses.bones[amount][0],6*12*sizeof(float));
    std::memcpy(out.palette[1]+4,poses.bones[amount][6],6*12*sizeof(float));return true;
}
struct BullpupPoses {float bones[41][43][12]={};};
inline bool ApplyFresh(const BullpupPoses& poses,unsigned amount,Snapshot& out){
    if(amount>40||out.mask!=7||!out.bullpup||out.strip||out.shell||out.beltBox||out.vsv||out.tikhar||out.helsing||out.hellbreath||out.flame)return false;
    for(auto& palette:out.palette)std::memset(palette+4,0,(PaletteFloats-4)*sizeof(float));
    static constexpr unsigned slots[]={4,1,2};
    for(unsigned i=0;i<3;++i)std::memcpy(out.palette[0]+4+slots[i]*12,poses.bones[amount][i],48);
    for(unsigned part=1;part<3;++part)std::memcpy(out.palette[part]+4,poses.bones[amount][3],40*12*sizeof(float));
    return true;
} // global bones 5..35
inline bool ApplyFresh(const ExtendedPoses& poses,unsigned amount,Snapshot& out){
    if(amount>45||out.mask!=7||!out.extended||out.strip||out.shell||out.bullpup||out.beltBox||out.vsv||out.tikhar||out.helsing||out.hellbreath||out.flame)return false;
    for(auto& palette:out.palette)std::memset(palette+4,0,(PaletteFloats-4)*sizeof(float));
    std::memcpy(out.palette[0]+4+2*12,poses.bones[amount][45],2*12*sizeof(float));
    for(unsigned part=1;part<3;++part)std::memcpy(out.palette[part]+4,poses.bones[amount],45*12*sizeof(float));return true;
}
inline bool ApplyFresh(const FreshPoses& poses,unsigned amount,Snapshot& out){
    if(amount>30||out.mask!=7||out.extended||out.strip||out.shell||out.bullpup||out.beltBox||out.vsv||out.tikhar||out.helsing||out.hellbreath||out.flame)return false;
    for(auto& palette:out.palette)std::memset(palette+4,0,(PaletteFloats-4)*sizeof(float));
    std::memcpy(out.palette[0]+4+2*12,poses.bones[amount][45],2*12*sizeof(float));
    for(unsigned part=1;part<3;++part)std::memcpy(out.palette[part]+4,poses.bones[amount],45*12*sizeof(float));
    return true;
}
inline bool ApplyFresh(const StripPoses& poses,unsigned amount,Snapshot& out){
    if(amount>30||out.mask!=7||!out.strip||out.shell||out.bullpup||out.beltBox||out.vsv||out.tikhar||out.helsing||out.hellbreath||out.flame)return false;
    for(auto& palette:out.palette)std::memset(palette+4,0,(PaletteFloats-4)*sizeof(float));
    std::memcpy(out.palette[0]+4+5*12,poses.bones[amount][0],12*sizeof(float));
    for(unsigned part=1;part<3;++part)std::memcpy(out.palette[part]+4,poses.bones[amount][1],30*12*sizeof(float));
    return true;
}
}
