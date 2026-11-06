#pragma once
#include "ChargerHandleGrab.h"
// Native Legacy railgun_hand charger components7378/7562,158/114triangles.
// Exact native ready-to-charge finger pose, fitted against all six outfit
// surfaces; no invented crank, path or moving gun part. HFP2 holding profiles.
namespace HellbreathChargeGeometry {
inline const float* RootFromGrip(){static const float p[12]={0.71287732165f,-0.70120245686f,-0.011011869954f,-0.17089797699f,-0.69816015079f,-0.70812801819f,-0.10548501681f,-0.025731993292f,0.066168637501f,0.08288586756f,-0.99435972763f,0.20541807365f};return p;}
inline bool Touches(const float relative[12],EquipmentBody::Point half){
 using namespace NativeVisualReplay;
 static const float inverse[2][12]={{-0.71699641889f,-0.69662403335f,-0.025121533739f,-0.079990106677f,-0.6968737017f,0.71719183665f,0.0017068467543f,-0.084285934007f,0.016827928451f,0.018730339219f,-0.99968294735f,0.20065359398f},{-0.64735086612f,-0.59595374625f,0.47515890864f,-0.16537565438f,0.69263038001f,-0.72016088281f,0.040391330228f,0.076300001242f,0.31811949456f,0.35525685807f,0.87897244097f,-0.16535046716f}};
 static const float low[2][3]={{-0.079008888054f,-0.01272819327f,-0.0087979742547f},{-0.061225031072f,-0.014214572317f,-0.015826572842f}},high[2][3]={{0.075149045572f,0.014223444957f,0.014253726638f},{0.1015970865f,0.014263751301f,0.021127066465f}};
 const auto a=ChargerHandleGrab::Minimum(),b=ChargerHandleGrab::Maximum();const float lo[3]={a.x,a.y,a.z},hi[3]={b.x,b.y,b.z};
 for(unsigned box=0;box<2;++box){float local[12],mapped[12];MountMultiply(inverse[box],relative,local);
  for(unsigned r=0;r<3;++r){const float scale=(hi[r]-lo[r])/(high[box][r]-low[box][r]);
   for(unsigned c=0;c<4;++c)mapped[r*4+c]=local[r*4+c]*scale;
   mapped[r*4+3]+=lo[r]-low[box][r]*scale;
  }
  if(ChargerHandleGrab::Intersects(mapped,half))return true;
 }
 return false;
}
}
