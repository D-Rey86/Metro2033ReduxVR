#pragma once
#include <algorithm>
#include "NativeVisualMount.h"
#include "ChargerHandleGrab.h"
namespace PneumaticPump {
// Tikhar 21948-index native body: measured pump grip, not the whole shaft.
// Full native cycle capture 2026-10-01; root-relative rigid hinge fit.
inline const float* GripMinimum(){static const float p[3]={-.02014160156f,-.1047363281f,.5998535156f};return p;}
inline const float* GripMaximum(){static const float p[3]={.01977539063f,-.06481933594f,.7371826172f};return p;}
constexpr float MaximumAngle=1.563311477f;
inline const float* Axis(){static const float p[3]={0.9999999999f,-9.811388523e-06f,-9.575981893e-06f};return p;}
inline const float* Hinge(){static const float p[3]={4.366791974e-06f,-0.02646327563f,0.4831288848f};return p;}
inline const float* ClosedHandle(){static const float p[12]={0.9999998807f,6.383422614e-08f,-1.186590205e-05f,5.74448189e-06f,1.616713654e-08f,0.9999967758f,0.002526494299f,-0.001220768163f,1.183286097e-05f,-0.002526529712f,0.9999967384f,-6.535608889e-05f};return p;}
inline void Piston(float angle,float out[12]){
 static const float samples[][3]={
  {0.f,2.873755228e-08f,-1.200458233e-08f},
  {0.005818497276f,-6.775176944e-07f,-0.0002486146202f},
  {0.01929274753f,-2.348792102e-06f,-0.0008243600666f},
  {0.03785892522f,-4.610128019e-06f,-0.001617545287f},
  {0.0564249016f,-6.884845832e-06f,-0.002410780056f},
  {0.07052538873f,-8.591626659e-06f,-0.003013205369f},
  {0.118511951f,-1.46147522e-05f,-0.005124378956f},
  {0.1798240471f,-2.225564836e-05f,-0.007813326222f},
  {0.2379803352f,-2.946863715e-05f,-0.01034436064f},
  {0.3037855164f,-3.760281919e-05f,-0.01319201907f},
  {0.3622380022f,-4.481260777e-05f,-0.01572311216f},
  {0.4243267003f,-5.24839638e-05f,-0.0184123134f},
  {0.4827997656f,-5.968205082e-05f,-0.02094318085f},
  {0.5449642406f,-6.734022462e-05f,-0.02363212897f},
  {0.6034110947f,-7.452646066e-05f,-0.02616291464f},
  {0.6654936381f,-8.220960396e-05f,-0.0288520714f},
  {0.723961412f,-8.943425753e-05f,-0.03138300355f},
  {0.7861202264f,-9.711772176e-05f,-0.034072168f},
  {0.8409069752f,-0.0001038986414f,-0.03644502436f},
  {0.9066275609f,-0.0001120124345f,-0.0392923542f},
  {0.9687336088f,-0.0001196374192f,-0.04198149407f},
  {1.027233525f,-0.0001268510485f,-0.04451249819f},
  {1.08937107f,-0.0001345145546f,-0.04720148427f},
  {1.151521938f,-0.0001421577103f,-0.0498903687f},
  {1.210062636f,-0.0001494013583f,-0.05242151054f},
  {1.272257437f,-0.0001570810878f,-0.05511065442f},
  {1.327001849f,-0.0001638444418f,-0.05748294832f},
  {1.396368575f,-0.0001723469508f,-0.06048884874f},
  {1.458261779f,-0.0001800849544f,-0.0631781689f},
  {1.516889471f,-0.0001872736139f,-0.06570645832f},
  {1.563311477f,-0.0001931352331f,-0.06780712012f},
 };for(unsigned k=0;k<12;++k)out[k]=(k==0||k==5||k==10)?1.f:0.f;
 unsigned i=1;while(i+1<sizeof(samples)/sizeof(samples[0])&&angle>samples[i][0])++i;
 const float t=(std::max)(0.f,(std::min)(1.f,(angle-samples[i-1][0])/(samples[i][0]-samples[i-1][0])));
 out[7]=samples[i-1][1]+t*(samples[i][1]-samples[i-1][1]);out[11]=samples[i-1][2]+t*(samples[i][2]-samples[i-1][2]);
}
inline void Lever(float angle,float out[12]){
 const auto a=Axis(),h=Hinge();const float c=cosf(angle),s=sinf(angle),v=1-c;
 for(unsigned r=0;r<3;++r)for(unsigned col=0;col<3;++col)
  out[r*4+col]=a[r]*a[col]*v+(r==col?c:0.f)+(col==(r+1)%3?-s*a[(r+2)%3]:(r==(col+1)%3?s*a[(col+2)%3]:0.f));
 for(unsigned r=0;r<3;++r)out[r*4+3]=h[r]-out[r*4]*h[0]-out[r*4+1]*h[1]-out[r*4+2]*h[2];
}
inline bool Touches(const float relative[12],EquipmentBody::Point handHalf){
 // Reuse the proven 15-axis SAT, mapping this measured AABB to its handle box.
 const auto lo=GripMinimum(),hi=GripMaximum();const auto oldLo=ChargerHandleGrab::Minimum(),oldHi=ChargerHandleGrab::Maximum();
 const float targetLo[3]={oldLo.x,oldLo.y,oldLo.z},targetHi[3]={oldHi.x,oldHi.y,oldHi.z};float mapped[12];
 for(unsigned r=0;r<3;++r){const float scale=(targetHi[r]-targetLo[r])/(hi[r]-lo[r]);
  for(unsigned c=0;c<4;++c)mapped[r*4+c]=scale*relative[r*4+c];
  mapped[r*4+3]+=targetLo[r]-scale*lo[r];
 }
 return ChargerHandleGrab::Intersects(mapped,handHalf);
}
struct Stroke {
 bool held=false,previous=false,opened=false;float angle=0,initial=0;
 void Cancel(bool grip){held=false;opened=false;angle=0;previous=grip;}
 bool Update(bool grip,bool allowed,bool contact,float measured,float maximum=MaximumAngle,
     float openFraction=.9f,float returnFraction=.1f){
  if(!std::isfinite(maximum)||maximum<=0){Cancel(grip);return false;}
  if(!allowed||!grip||!std::isfinite(measured)){Cancel(grip);return false;}
  if(!previous&&contact){held=true;opened=false;initial=measured;angle=0;}
  previous=grip;if(!held)return false;
  angle=(std::max)(0.f,(std::min)(maximum,measured-initial));
  if(angle>=maximum*openFraction)opened=true;
  if(opened&&angle<=maximum*returnFraction){opened=false;return true;}return false;
 }
};
}
