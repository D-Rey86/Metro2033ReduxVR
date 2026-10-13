#pragma once
#include "HandArmIK.h"

// Bounded anatomical shoulder motion: preserve clavicle length, move the
// shoulder only when the two-link arm cannot reach, and never move the hand.
// All anchors and fallback directions are explicit caller-supplied measurements.
namespace HandArmReach {
using HandArmIK::Vector;
using HandArmIK::Add;
using HandArmIK::Subtract;
using HandArmIK::Scale;
using HandArmIK::Length;
using HandArmIK::Finite;
using HandArmIK::Normalize;
using HandArmIK::ProjectBend;
struct Result { Vector shoulder; bool adjusted=false,usedReferenceBend=false; };
inline bool Solve(Vector clavicleBase,Vector restShoulder,Vector wrist,
    double upperLength,double lowerLength,Vector referenceBend,Result& out){
    if(!Finite(clavicleBase)||!Finite(restShoulder)||!Finite(wrist)||!Finite(referenceBend)
        ||!std::isfinite(upperLength)||!std::isfinite(lowerLength)||upperLength<=0||lowerLength<=0)return false;
    const Vector rest=Subtract(restShoulder,clavicleBase);
    const double clavicle=Length(rest),minimum=std::fabs(upperLength-lowerLength),maximum=upperLength+lowerLength;
    const double distance=Length(Subtract(wrist,restShoulder));
    if(!std::isfinite(clavicle)||clavicle<=0||!std::isfinite(maximum)||!std::isfinite(distance))return false;
    Result next;next.shoulder=restShoulder;
    if(distance>=minimum&&distance<=maximum){out=next;return true;}
    // A point recomputed on the exact annulus boundary can round outside it
    // when fed into the two-link solver. Leave only a coordinate-scaled IEEE
    // precision inset; this is not a reach/pose calibration or limb stretch.
    const double magnitude=clavicle+maximum+Length(clavicleBase)+Length(wrist);
    const double inset=64*std::numeric_limits<double>::epsilon()*magnitude;
    if(!std::isfinite(inset)||inset>=(maximum-minimum)*.25)return false;
    const double radius=distance>maximum?maximum-inset:minimum+inset;
    const Vector delta=Subtract(wrist,clavicleBase);const double d=Length(delta);Vector direction;
    if(!Normalize(delta,direction)||d>clavicle+radius||d<std::fabs(clavicle-radius))return false;
    // Intersection of the clavicle sphere and required arm-reach sphere. Of
    // its circle, choose the shoulder nearest rest. Scaled cosine law avoids
    // squared world coordinates and does not stretch any anatomical segment.
    const double scale=clavicle+radius,a=clavicle/scale,b=radius/scale,c=d/scale;
    const double along=scale*((a-b)*(a+b)+c*c)/(2*c);
    double cosine=along/clavicle;
    if(!std::isfinite(cosine)||cosine < -1-64*std::numeric_limits<double>::epsilon()
        ||cosine > 1+64*std::numeric_limits<double>::epsilon())return false;
    if(cosine>1)cosine=1;if(cosine<-1)cosine=-1;
    const double height=clavicle*std::sqrt((1-cosine)*(1+cosine));Vector bend={};
    if(height>0&&!ProjectBend(rest,direction,bend)){
        if(!ProjectBend(referenceBend,direction,bend))return false;
        next.usedReferenceBend=true;
    }
    next.shoulder=Add(clavicleBase,Add(Scale(direction,along),Scale(bend,height)));
    if(!Finite(next.shoulder))return false;
    next.adjusted=true;out=next;return true;
}
}
