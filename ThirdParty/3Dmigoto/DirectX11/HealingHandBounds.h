#pragma once
#include "NativeVisualMount.h"
namespace HealingHand {
// Offline bounds of every nonzero bone influence on the native right hand,
// clipped at the measured wrist plane. Includes palm, thumb and all fingers.
// A skinned vertex is a convex sum of these transformed influence points;
// their union's AABB therefore encloses all hand vertices under any palette.
struct Influence {unsigned row;float low[3],high[3];};
inline bool Bounds(const float* palette,unsigned floats,const float parent[12],float out[6]){
    static const Influence bounds[]={
{54,{0.797241211f,-0.061157227f,0.013183594f},{0.878173828f,-0.002197266f,0.077636719f}},
{57,{0.824340820f,-0.071777344f,0.048706055f},{0.870849609f,-0.025268555f,0.088623047f}},
{60,{0.849975586f,-0.080932617f,0.067749023f},{0.892089844f,-0.049804688f,0.098510742f}},
{63,{0.882568359f,-0.015380859f,0.033691406f},{0.945190430f,0.023071289f,0.066284180f}},
{66,{0.928710938f,-0.030395508f,0.043579102f},{0.963500977f,0.008789062f,0.068847656f}},
{69,{0.948120117f,-0.047607422f,0.050537109f},{0.979980469f,-0.014648438f,0.069946289f}},
{72,{0.878173828f,-0.015747070f,0.009155273f},{0.952880859f,0.026733398f,0.037719727f}},
{75,{0.934936523f,-0.028930664f,0.015747070f},{0.975585938f,0.009887695f,0.038818359f}},
{78,{0.958374023f,-0.049072266f,0.018310547f},{0.992797852f,-0.012084961f,0.039550781f}},
{81,{0.882568359f,-0.016113281f,-0.018310547f},{0.943725586f,0.024536133f,0.012451172f}},
{84,{0.929443359f,-0.031860352f,-0.010253906f},{0.968261719f,0.006958008f,0.011352539f}},
{87,{0.953979492f,-0.047607422f,-0.008056641f},{0.984008789f,-0.017211914f,0.011352539f}},
{90,{0.875244141f,-0.025268555f,-0.039184570f},{0.939697266f,0.016845703f,-0.013549805f}},
{93,{0.926879883f,-0.032958984f,-0.034057617f},{0.952514648f,-0.004760742f,-0.015747070f}},
{96,{0.942260742f,-0.044311523f,-0.033325195f},{0.967895508f,-0.019042969f,-0.016845703f}},
{102,{0.774536133f,-0.038818359f,-0.042114258f},{0.823608398f,0.020507812f,0.043579102f}},
{105,{0.774536133f,-0.051635742f,-0.042846680f},{0.918090820f,0.026733398f,0.064086914f}}
    };
    for(unsigned r=0;r<3;++r){out[r]=1e20f;out[r+3]=-1e20f;}
    for(const auto& b:bounds){
        if((b.row+4)*4>floats)return false;
        float transform[12];NativeVisualReplay::MountMultiply(parent,palette+(b.row+1)*4,transform);
        if(!NativeVisualReplay::MountFinite(transform,12))return false;
        for(unsigned mask=0;mask<8;++mask){
            const float v[3]={mask&1?b.high[0]:b.low[0],mask&2?b.high[1]:b.low[1],mask&4?b.high[2]:b.low[2]};
            for(unsigned r=0;r<3;++r){float x=transform[r*4]*v[0]+transform[r*4+1]*v[1]+transform[r*4+2]*v[2]+transform[r*4+3];
                if(x<out[r])out[r]=x;if(x>out[r+3])out[r+3]=x;}
        }
    }
    return true;
}
}
