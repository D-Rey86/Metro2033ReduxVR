#pragma once
#include <cstdint>
// Legacy VSV: native20-round magazine, measured empty charging stroke and
// native96ms return. Magazine/spring/cartridges only; fixed gun stays native.
namespace ManualReloadVSV {
constexpr unsigned Capacity=20,Root=0,Magazine=9,BoneCount=41;
inline bool MagazineBone(unsigned b){return b==9||b==32||(b>=11&&b<=30);}
inline bool BoltBone(unsigned b){return b==39||b==40;}
inline const float* Grip()
{
    // Keep the feed lip upright and match the measured VSV approach yaw.
    static constexpr float v[] = {
         0.772776782513f, 0.f, -0.634677886963f, 0.107999078929f,
         0.f,           -1.f,  0.f,           -0.025768935680f,
        -0.634677886963f, 0.f, -0.772776782513f, 0.045474071056f
    };
    return v;
}
inline const float* Curls()
{
    static constexpr float v[] = {
        0.000033578028f, 0.469459414482f, 0.999932885170f, 0.992551207542f, 0.827588915825f
    };
    return v;
}
inline const float* Centre(){static constexpr float v[]={7.14131253894e-05f,-0.0679891411225f,0.0981367432073f};return v;}
inline const float* Inertia(){static constexpr float v[]={0.00063959272121f,0.00145488729152f,0.00198534105794f};return v;}
inline const float* Axes(){static constexpr float v[]={0.00473204291867f,-0.999671714541f,-0.0251807647984f,0.00012496881332f,-0.0251804553564f,0.999682914254f,-0.999988796014f,-0.0047336892656f,5.77279241786e-06f};return v;}
inline const float* Bounds(){static constexpr float v[]={-0.010986328125f,-0.108032226563f,0.065185546875f,0.0106201171875f,-0.0514526367188f,0.129638671875f,-0.010986328125f,-0.0514526367188f,0.065185546875f,0.0106201171875f,0.005126953125f,0.129638671875f};return v;}
inline const float* ShellBounds(){static constexpr float v[]={-0.010986328125f,-0.108032226562f,0.065185546875f,0.0106201171875f,0.005126953125f,0.129638671875f};return v;}
inline const float* Top(){static constexpr float v[]={-0.00018310546875f,0.005126953125f,0.097412109375f};return v;}
inline const float* HandleDatum(){static constexpr float v[]={1.0f,0.0f,0.0f,0.0503540039062f,0.0f,1.0f,0.0f,0.0275573730469f,0.0f,0.0f,1.0f,0.130920410156f};return v;}
constexpr float Travel=0.108412994198f;
constexpr std::uint64_t ReturnMilliseconds=96;
inline float ReturnFraction(std::uint64_t elapsed){
    if(elapsed>=ReturnMilliseconds)return 0;
    constexpr unsigned time[]={0,12,23,36,49,61,73,85,96};
    constexpr float value[]={1.0f,0.965796877084f,0.8078721673f,0.595096422389f,0.321339293451f,0.0978107393852f,0.00421015530585f,0.00061754367066f,0.0f};
    for(unsigned i=1;i<sizeof(time)/sizeof(*time);++i)if(elapsed<=time[i]){const float t=float(elapsed-time[i-1])/float(time[i]-time[i-1]);return value[i-1]+t*(value[i]-value[i-1]);}return 0;
}
}
