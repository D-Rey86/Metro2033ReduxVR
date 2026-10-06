#pragma once
#include "PneumaticPumpGeometry.h"
namespace HelsingPump {
// Native 10926-index body, row offset 6; 2700-index rod, row offset 3.
// Capture 2026-10-02: all 200 rear mechanism vertices and the 147-vertex
// sliding sleeve. Bind positions are native POSITION*3/8192. Keep separate
// section boxes so the wider sleeve does not enlarge contact at the rear.
constexpr float Travel=.1502993968f;
inline const float* GripMinimum(){static const float p[3]={-.019775390625f,-.0362548828125f,.1300048828125f};return p;}
inline const float* GripMaximum(){static const float p[3]={.0194091796875f,.03955078125f,.179443359375f};return p;}
inline const float* SleeveMinimum(){static const float p[3]={-.0296630859375f,-.0450439453125f,.179443359375f};return p;}
inline const float* SleeveMaximum(){static const float p[3]={.029296875f,.01318359375f,.4061279296875f};return p;}
inline float Distance(float angle){return angle*(Travel/PneumaticPump::MaximumAngle);}
inline float Measure(float z){return z*(PneumaticPump::MaximumAngle/Travel);}
inline bool TouchesSection(const float relative[12],EquipmentBody::Point handHalf,float distance,const float lo[3],const float hi[3]){
 const auto oldLo=ChargerHandleGrab::Minimum(),oldHi=ChargerHandleGrab::Maximum();
 const float targetLo[3]={oldLo.x,oldLo.y,oldLo.z},targetHi[3]={oldHi.x,oldHi.y,oldHi.z};float mapped[12];
 for(unsigned r=0;r<3;++r){const float scale=(targetHi[r]-targetLo[r])/(hi[r]-lo[r]);
  for(unsigned c=0;c<4;++c)mapped[r*4+c]=scale*relative[r*4+c];
  mapped[r*4+3]+=targetLo[r]-scale*(lo[r]+(r==2?distance:0.f));
 }
 return ChargerHandleGrab::Intersects(mapped,handHalf);
}
inline bool Touches(const float relative[12],EquipmentBody::Point handHalf,float distance=0){
 return TouchesSection(relative,handHalf,distance,GripMinimum(),GripMaximum())
     ||TouchesSection(relative,handHalf,distance,SleeveMinimum(),SleeveMaximum());
}
inline void Slide(const float root[12],float distance,float bone[12]){
 for(unsigned r=0;r<3;++r)bone[r*4+3]+=root[r*4+2]*distance;
}
}
