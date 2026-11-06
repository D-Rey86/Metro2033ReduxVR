#pragma once
#include "NativeVisualMount.h"
// Exact native Legacy railgun carrier: two shell bones, fifteen rounds and spring.
namespace ManualReloadHellbreath {
constexpr unsigned Capacity=15,Root=0,Magazine=1,BoneCount=32;
inline bool MagazineBone(unsigned b){return b==1||b==2||(b>=16&&b<=31);}
inline const float* Grip(){static constexpr float v[]={-0.770659781812f,0.134097382564f,-0.622977105954f,0.227398585298f,-0.56519611443f,0.307715143293f,0.765417677361f,-0.242716784317f,0.294340096233f,0.941981407671f,-0.161352261159f,-0.0622268294982f};return v;}
inline const float* Curls(){static constexpr float v[]={0.547058587286f,0.651060093325f,0.47227660399f,0.314932303731f,0.924931108973f};return v;}
inline const float* Centre(){static constexpr float v[]={0.0626780198082f,0.0832035801935f,0.162215411736f};return v;}
inline const float* Inertia(){static constexpr float v[]={0.000150201124911f,0.00755115319746f,0.00757292084129f};return v;}
inline const float* Axes(){static constexpr float v[]={-0.00339240701959f,0.000854683889711f,0.999993880526f,0.635670365665f,0.771959160942f,0.00149668071115f,-0.771953157769f,0.635671553047f,-0.00316209689711f};return v;}
inline const float* Bounds(){static constexpr float v[]={0.0479736328125f,0.069580078125f,0.0076904296875f,0.076171875f,0.0977783203125f,0.173400897249f,0.0479736328125f,0.069580078125f,0.173400897249f,0.076171875f,0.0977783203125f,0.33911136481f};return v;}
inline const float* ShellBounds(){static constexpr float v[]={0.0479736328125f,0.069580078125f,0.0076904296875f,0.076171875f,0.0977783203125f,0.339111318522f};return v;}
inline const float* Top(){static constexpr float v[]={0.0620727539063f,0.0836791992188f,0.339111318522f};return v;}
}
