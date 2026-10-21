#pragma once
#include <cmath>
#include <limits>

// Geometry only. No shoulder estimate, skeleton/palette binding, controller
// transform, twist distribution or runtime hook is implied by this solver.
namespace HandArmIK {
struct Vector { double x=0,y=0,z=0; };
inline Vector Add(Vector a,Vector b){return {a.x+b.x,a.y+b.y,a.z+b.z};}
inline Vector Subtract(Vector a,Vector b){return {a.x-b.x,a.y-b.y,a.z-b.z};}
inline Vector Scale(Vector a,double s){return {a.x*s,a.y*s,a.z*s};}
inline double Dot(Vector a,Vector b){return a.x*b.x+a.y*b.y+a.z*b.z;}
inline bool Finite(Vector a){return std::isfinite(a.x)&&std::isfinite(a.y)&&std::isfinite(a.z);}
inline double Length(Vector a){return std::hypot(std::hypot(a.x,a.y),a.z);}
inline bool Normalize(Vector a,Vector&out){
    const double length=Length(a);
    if(!Finite(a)||!std::isfinite(length)||length<=0)return false;
    out=Scale(a,1/length);return Finite(out);
}
struct Chain {
    Vector shoulder;
    double upperLength=0,lowerLength=0;
    // Measured reference directions, or the last accepted solution. They
    // resolve geometric singularities without inventing an elbow direction.
    Vector referenceReach,referenceBend;
};
struct Result {
    Vector elbow,wrist,reachDirection,bendDirection;
    double targetDistance=0,solvedDistance=0;
    bool reachClamped=false,usedReferenceReach=false,usedReferenceBend=false;
};
inline bool ProjectBend(Vector hint,Vector reach,Vector&out){
    Vector unit;
    if(!Normalize(hint,unit))return false;
    const Vector projected=Subtract(unit,Scale(reach,Dot(unit,reach)));
    // This threshold is numerical precision, not a motion/reach calibration.
    if(Length(projected)<=64*std::numeric_limits<double>::epsilon())return false;
    return Normalize(projected,out);
}
inline bool Solve(const Chain&chain,Vector target,Vector poleDirection,Result&out){
    if(!Finite(chain.shoulder)||!Finite(target)||!Finite(poleDirection)
        ||!std::isfinite(chain.upperLength)||!std::isfinite(chain.lowerLength)
        ||chain.upperLength<=0||chain.lowerLength<=0)return false;
    Result result;
    const Vector delta=Subtract(target,chain.shoulder);
    result.targetDistance=Length(delta);
    if(!std::isfinite(result.targetDistance))return false;
    if(!Normalize(delta,result.reachDirection)){
        if(!Normalize(chain.referenceReach,result.reachDirection))return false;
        result.usedReferenceReach=true;
    }
    if(!ProjectBend(poleDirection,result.reachDirection,result.bendDirection)){
        if(!ProjectBend(chain.referenceBend,result.reachDirection,result.bendDirection))return false;
        result.usedReferenceBend=true;
    }
    const double minimum=std::fabs(chain.upperLength-chain.lowerLength);
    const double maximum=chain.upperLength+chain.lowerLength;
    if(!std::isfinite(maximum))return false;
    result.solvedDistance=result.targetDistance;
    if(result.solvedDistance<minimum)result.solvedDistance=minimum;
    if(result.solvedDistance>maximum)result.solvedDistance=maximum;
    result.reachClamped=result.solvedDistance!=result.targetDistance;
    double along=0,height=chain.upperLength;
    if(result.solvedDistance>0){
        // Scale the cosine-law calculation to avoid squared world coordinates.
        const double scale=maximum;
        const double a=chain.upperLength/scale,b=chain.lowerLength/scale,d=result.solvedDistance/scale;
        along=scale*((a-b)*(a+b)+d*d)/(2*d);
        double cosine=along/chain.upperLength;
        if(cosine>1)cosine=1;
        if(cosine<-1)cosine=-1;
        height=chain.upperLength*std::sqrt((1-cosine)*(1+cosine));
        if(result.solvedDistance==minimum||result.solvedDistance==maximum)height=0;
    }
    result.elbow=Add(chain.shoulder,Add(Scale(result.reachDirection,along),Scale(result.bendDirection,height)));
    result.wrist=Add(chain.shoulder,Scale(result.reachDirection,result.solvedDistance));
    if(!Finite(result.elbow)||!Finite(result.wrist))return false;
    out=result;return true;
}
}
