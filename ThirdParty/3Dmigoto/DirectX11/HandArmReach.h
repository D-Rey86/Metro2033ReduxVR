#pragma once
#include <algorithm>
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
using HandArmIK::Dot;
using HandArmIK::Finite;
using HandArmIK::Normalize;
using HandArmIK::ProjectBend;
struct Result { Vector shoulder; bool adjusted=false,usedReferenceBend=false; double lengthScale=1; };
// The physics attachment can lag a rising shoulder. Keep the rendered wrist
// as close as possible to that attachment within the fixed-length arm's reach.
inline Vector WristCorrection(Vector offset,double reach,double precisionInset){
    const double distance=Length(offset);
    if(!std::isfinite(distance)||!std::isfinite(reach)||reach<=precisionInset||distance<reach-precisionInset)return {};
    return Scale(offset,(reach-precisionInset)/distance-1);
}
// The clavicle moves with the player while the gripped wrist stays on the
// body. Keep the full step if it fits, otherwise stop at the reach boundary.
inline double LimitTranslation(Vector wristFromClavicle,Vector step,double reach){
    if(!Finite(wristFromClavicle)||!Finite(step)||!std::isfinite(reach)||reach<=0)return 1;
    const double lengthSquared=Dot(wristFromClavicle,wristFromClavicle);
    const double reachSquared=reach*reach;
    const double allowance=(std::max)(0.,reachSquared-lengthSquared);
    const double motion=Dot(step,step),towards=Dot(wristFromClavicle,step);
    if(motion-2*towards<=allowance)return 1;
    const double root=std::sqrt(towards*towards+motion*allowance);
    // Avoid subtracting nearly equal terms for a small outward step.
    return towards<0?allowance/(root-towards):(root+towards)/motion;
}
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
// Keep the shoulder on its measured clavicle sphere. If that whole range is
// insufficient, extend/compress the two arm segments by the required ratio;
// the hand target remains authoritative and the torso attachment stays bounded.
inline bool Follow(Vector clavicleBase,Vector restShoulder,Vector wrist,
    double upperLength,double lowerLength,Vector referenceBend,Result& out) {
    Result next;
    if(Solve(clavicleBase,restShoulder,wrist,upperLength,lowerLength,referenceBend,next)){out=next;return true;}
    if(!Finite(clavicleBase)||!Finite(restShoulder)||!Finite(wrist)||!Finite(referenceBend)
        ||!std::isfinite(upperLength)||!std::isfinite(lowerLength)||upperLength<=0||lowerLength<=0)return false;
    const double clavicle=Length(Subtract(restShoulder,clavicleBase));
    const double minimum=std::fabs(upperLength-lowerLength),maximum=upperLength+lowerLength;
    const auto delta=Subtract(wrist,clavicleBase);const double distance=Length(delta);
    const double inset=64*std::numeric_limits<double>::epsilon()
        *(clavicle+maximum+Length(clavicleBase)+Length(wrist));
    if(!std::isfinite(clavicle)||clavicle<=0||!std::isfinite(distance)||!std::isfinite(inset)
        ||inset>=(maximum-minimum)*.25)return false;
    Vector direction;
    if(!Normalize(delta,direction)&&!Normalize(Subtract(restShoulder,clavicleBase),direction))return false;
    next.shoulder=Add(clavicleBase,Scale(direction,clavicle));
    const double armDistance=Length(Subtract(wrist,next.shoulder));
    if(armDistance>maximum)next.lengthScale=armDistance/(maximum-inset);
    else if(armDistance<minimum)next.lengthScale=armDistance/(minimum+inset);
    else return false;
    if(!std::isfinite(next.lengthScale)||next.lengthScale<=0)return false;
    if(!Finite(next.shoulder))return false;
    next.adjusted=true;out=next;return true;
}

inline void LimitMedialShoulder(Vector clavicleBase,Vector restShoulder,Vector wrist,
    double upperLength,double lowerLength,Vector outward,Vector referenceBend,double weight,Result& fit){
    if(!fit.adjusted||weight<=0)return;
    const auto rest=Subtract(restShoulder,clavicleBase);
    const auto fitted=Subtract(fit.shoulder,clavicleBase);
    const double radius=Length(rest);
    // At a centred reach keep half the rig's outward clavicle span.
    // Keep the forward and vertical direction of the original fit.
    const double minimumOut=-radius+(radius+.5*Dot(rest,outward))*weight;
    if(Dot(fitted,outward)>=minimumOut)return;
    Vector sagittalDirection;
    if(!ProjectBend(fitted,outward,sagittalDirection)
        &&!ProjectBend(referenceBend,outward,sagittalDirection))return;
    const double sagittal=std::sqrt((std::max)(0.,radius*radius-minimumOut*minimumOut));
    const auto shoulder=Add(clavicleBase,Add(Scale(outward,minimumOut),Scale(sagittalDirection,sagittal)));
    const double distance=Length(Subtract(wrist,shoulder));
    const double maximum=upperLength+lowerLength,minimum=std::fabs(upperLength-lowerLength);
    const double inset=64*std::numeric_limits<double>::epsilon()
        *(radius+maximum+Length(clavicleBase)+Length(wrist));
    const double scale=distance>maximum-inset?distance/(maximum-inset):
        distance<minimum+inset?distance/(minimum+inset):1;
    if(scale>0){
        fit.shoulder=shoulder;
        fit.lengthScale=scale;
    }
}
}
