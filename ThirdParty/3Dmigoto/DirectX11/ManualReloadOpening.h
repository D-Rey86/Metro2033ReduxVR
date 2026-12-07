#pragma once
#include <cstdint>
#include <cmath>
#include <algorithm>

// Recorded native barrel/cylinder opening angles and sample times. Button
// toggling reuses the physical hinge and native opening/closing curves; no ammo is moved here.
namespace ManualReloadOpening {
struct Knot {unsigned ms;float fraction;};
static constexpr Knot duplet[]={
    {0u,0.0000000000f},
    {13u,0.0035542005f},
    {23u,0.0148600103f},
    {35u,0.0388611177f},
    {43u,0.0597008963f},
    {51u,0.0799285029f},
    {61u,0.1063090626f},
    {70u,0.1244438060f},
    {79u,0.1534218314f},
    {88u,0.1679500280f},
    {96u,0.1829996015f},
    {104u,0.1920306300f},
    {114u,0.1956728728f},
    {122u,0.1958679785f},
    {132u,0.1951754821f},
    {141u,0.1945613751f},
    {149u,0.1939156729f},
    {161u,0.1925002503f},
    {169u,0.1911844862f},
    {179u,0.1893604708f},
    {187u,0.1882790746f},
    {196u,0.1865418885f},
    {207u,0.1842765798f},
    {219u,0.1818858355f},
    {232u,0.1789248003f},
    {243u,0.1761442781f},
    {251u,0.1740366999f},
    {259u,0.1724070124f},
    {270u,0.1698889521f},
    {279u,0.1680921887f},
    {288u,0.1657120230f},
    {296u,0.1638717696f},
    {306u,0.1625069308f},
    {314u,0.1604936603f},
    {324u,0.1590035001f},
    {333u,0.1578933484f},
    {341u,0.1567411258f},
    {352u,0.1555168699f},
    {360u,0.1551953101f},
    {369u,0.1544835000f},
    {377u,0.1535742295f},
    {388u,0.1597381942f},
    {402u,0.1835873916f},
    {411u,0.2265083318f},
    {419u,0.2582995118f},
    {431u,0.3112510076f},
    {441u,0.3842469742f},
    {449u,0.4304339348f},
    {461u,0.5135615407f},
    {469u,0.5775617627f},
    {478u,0.6275213551f},
    {489u,0.7112543270f},
    {502u,0.7708292629f},
    {512u,0.8660144159f},
    {525u,0.9153691791f},
    {535u,0.9648271314f},
    {544u,0.9876553248f},
    {553u,0.9958595331f},
    {561u,1.0000000000f},
};
static constexpr Knot revolver[]={
    {0u,0.0000000000f},
    {13u,0.0455369587f},
    {26u,0.1409109507f},
    {37u,0.2840304081f},
    {50u,0.4409834557f},
    {61u,0.6032783247f},
    {71u,0.7186991809f},
    {83u,0.8544190480f},
    {93u,0.9449065582f},
    {104u,0.9944440581f},
    {115u,1.0000000000f},
};
inline float Fraction(bool isRevolver,std::uint64_t elapsed){
    const auto* p=isRevolver?ManualReloadOpening::revolver:duplet;
    const unsigned count=isRevolver?sizeof(ManualReloadOpening::revolver)/sizeof(Knot):sizeof(duplet)/sizeof(Knot);
    if(elapsed>=p[count-1].ms)return 1;
    for(unsigned i=1;i<count;++i)if(elapsed<=p[i].ms){
        const float t=float(elapsed-p[i-1].ms)/float(p[i].ms-p[i-1].ms);
        return p[i-1].fraction+t*(p[i].fraction-p[i-1].fraction);
    }
    return 0;
}
inline unsigned Duration(bool isRevolver){return isRevolver?ManualReloadOpening::revolver[sizeof(ManualReloadOpening::revolver)/sizeof(Knot)-1].ms:duplet[sizeof(duplet)/sizeof(Knot)-1].ms;}
static constexpr Knot dupletClose[]={
    {0u,1.0000000000f},
    {10u,0.9655900078f},
    {20u,0.9266705098f},
    {32u,0.9001647939f},
    {42u,0.8420884255f},
    {52u,0.8048244366f},
    {65u,0.7406723596f},
    {75u,0.6798854136f},
    {85u,0.6143682588f},
    {96u,0.5606849603f},
    {104u,0.5157621432f},
    {114u,0.4483886103f},
    {126u,0.3780871890f},
    {136u,0.2986748744f},
    {147u,0.2308166265f},
    {155u,0.1622911057f},
    {166u,0.0784566876f},
    {175u,0.0217940951f},
    {185u,0.0101651503f},
    {194u,0.0011082919f},
    {204u,0.0022090217f},
    {212u,0.0000000000f},
};
static constexpr Knot revolverClose[]={
    {0u,1.0000000000f},
    {10u,0.9067579810f},
    {20u,0.7843711671f},
    {32u,0.6100979014f},
    {42u,0.4081988209f},
    {52u,0.2783520446f},
    {63u,0.1299952479f},
    {75u,0.0290360802f},
    {88u,0.0000000000f},
};
inline float ClosingFraction(bool isRevolver,std::uint64_t elapsed){
    const auto* knots=isRevolver?revolverClose:dupletClose;
    const unsigned count=isRevolver?sizeof(revolverClose)/sizeof(*knots):sizeof(dupletClose)/sizeof(*knots);
    if(elapsed>=knots[count-1].ms)return 0;
    for(unsigned i=1;i<count;++i)if(elapsed<=knots[i].ms){
        const float t=float(elapsed-knots[i-1].ms)/float(knots[i].ms-knots[i-1].ms);
        return knots[i-1].fraction+t*(knots[i].fraction-knots[i-1].fraction);
    }
    return 1;
}
inline unsigned ClosingDuration(bool isRevolver){return isRevolver?revolverClose[sizeof(revolverClose)/sizeof(*revolverClose)-1].ms:dupletClose[sizeof(dupletClose)/sizeof(*dupletClose)-1].ms;}
class Button {
    bool previous_=true,running_=false,closing_=false;
    std::uint64_t started_=0;
    float from_=0;
public:
    bool Running()const{return running_;}
    bool Closing()const{return running_&&closing_;}
    void Cancel(){running_=false;}
    float Update(bool down,bool allowed,bool isRevolver,std::uint64_t now,float angle,float limit,float usable){
        const bool pressed=down&&!previous_;previous_=down;
        if(!allowed||!std::isfinite(angle)||!std::isfinite(limit)||angle<0||limit<=0||!std::isfinite(usable)||usable<=0||usable>limit){running_=false;return angle;}
        if(pressed&&!running_){
            running_=true;closing_=angle>=usable;started_=now;from_=angle;
        }
        if(!running_)return angle;
        const auto elapsed=now>=started_?now-started_:0;
        angle=closing_?from_*ClosingFraction(isRevolver,elapsed):from_+(limit-from_)*Fraction(isRevolver,elapsed);
        if(elapsed>=(closing_?ClosingDuration(isRevolver):Duration(isRevolver)))running_=false;
        return angle;
    }
};
}
