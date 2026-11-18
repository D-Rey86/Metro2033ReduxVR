#pragma once
#include <cmath>
#include <cstddef>
#include <cstring>

// Pure, bounded pose math. No engine hooks, input/device reads, allocations,
// rendering resources or searches. The caller supplies a measured named rig.
namespace HandFingerPose {
static const unsigned MaxJoints = 20;
static const unsigned MaxPaletteFloats = 1040; // byte row offsets + 3 affine rows
struct Affine { float m[12]; };
struct Quaternion { float x, y, z, w; };
struct Joint {
    unsigned baseRow, digit;
    int parent; // -1 means palm; otherwise an earlier joint in this finger.
    Affine bindLocal, closedLocal, inverseBindGlobal;
};
struct Rig {
    unsigned count, palmBaseRow;
    Affine bindPalm;
    Joint joints[MaxJoints];
};
struct PreparedJoint {
    Joint measured;
    Quaternion from, to;
    float angle, inverseSine;
};
struct Prepared {
    unsigned count, palmBaseRow;
    Affine bindPalm;
    PreparedJoint joints[MaxJoints];
    bool valid;
};
inline Affine Identity() {
    return {{1,0,0,0, 0,1,0,0, 0,0,1,0}};
}
inline bool Finite(const Affine &a) {
    for (unsigned i=0;i<12;++i) if (!std::isfinite(a.m[i])) return false;
    return true;
}
inline Affine Multiply(const Affine &a,const Affine &b) {
    Affine out = {};
    for(unsigned r=0;r<3;++r) {
        for(unsigned c=0;c<3;++c)
            for(unsigned k=0;k<3;++k) out.m[r*4+c]+=a.m[r*4+k]*b.m[k*4+c];
        out.m[r*4+3]=a.m[r*4+3];
        for(unsigned k=0;k<3;++k) out.m[r*4+3]+=a.m[r*4+k]*b.m[k*4+3];
    }
    return out;
}
inline bool Rigid(const Affine &a) {
    if(!Finite(a))return false;
    for(unsigned c=0;c<3;++c)for(unsigned d=0;d<3;++d){
        float dot=0;
        for(unsigned r=0;r<3;++r)dot+=a.m[r*4+c]*a.m[r*4+d];
        if(std::fabs(dot-(c==d?1.f:0.f))>0.00002f)return false;
    }
    const float determinant=a.m[0]*(a.m[5]*a.m[10]-a.m[6]*a.m[9])
        -a.m[1]*(a.m[4]*a.m[10]-a.m[6]*a.m[8])
        +a.m[2]*(a.m[4]*a.m[9]-a.m[5]*a.m[8]);
    return std::fabs(determinant-1.f)<=0.00003f;
}
inline bool Normalize(Quaternion &q) {
    const float squared=q.x*q.x+q.y*q.y+q.z*q.z+q.w*q.w;
    if(!std::isfinite(squared)||squared<0.000001f)return false;
    const float scale=1.f/std::sqrt(squared);
    q.x*=scale;q.y*=scale;q.z*=scale;q.w*=scale;
    return true;
}
inline Quaternion Rotation(const Affine &a) {
    Quaternion q={};
    const float trace=a.m[0]+a.m[5]+a.m[10];
    if(trace>0){
        const float s=2.f*std::sqrt(trace+1.f);
        q={ (a.m[9]-a.m[6])/s,(a.m[2]-a.m[8])/s,(a.m[4]-a.m[1])/s,s*.25f };
    }else if(a.m[0]>a.m[5]&&a.m[0]>a.m[10]){
        const float s=2.f*std::sqrt(1.f+a.m[0]-a.m[5]-a.m[10]);
        q={s*.25f,(a.m[1]+a.m[4])/s,(a.m[2]+a.m[8])/s,(a.m[9]-a.m[6])/s};
    }else if(a.m[5]>a.m[10]){
        const float s=2.f*std::sqrt(1.f+a.m[5]-a.m[0]-a.m[10]);
        q={(a.m[1]+a.m[4])/s,s*.25f,(a.m[6]+a.m[9])/s,(a.m[2]-a.m[8])/s};
    }else{
        const float s=2.f*std::sqrt(1.f+a.m[10]-a.m[0]-a.m[5]);
        q={(a.m[2]+a.m[8])/s,(a.m[6]+a.m[9])/s,s*.25f,(a.m[4]-a.m[1])/s};
    }
    Normalize(q);
    return q;
}
inline Affine Transform(const Quaternion &q,const float position[3]) {
    const float x=q.x,y=q.y,z=q.z,w=q.w;
    return {{1-2*(y*y+z*z),2*(x*y-z*w),2*(x*z+y*w),position[0],
             2*(x*y+z*w),1-2*(x*x+z*z),2*(y*z-x*w),position[1],
             2*(x*z-y*w),2*(y*z+x*w),1-2*(x*x+y*y),position[2]}};
}
inline bool RemoveSmallRotationDrift(const Affine &pose,Affine &rigid) {
    if(Rigid(pose)){rigid=pose;return true;}
    if(!Finite(pose))return false;
    const float position[]={pose.m[3],pose.m[7],pose.m[11]};
    const auto corrected=Transform(Rotation(pose),position);
    if(!Rigid(corrected))return false;
    constexpr float maxCorrection=.0001f;
    for(unsigned r=0;r<3;++r)for(unsigned c=0;c<3;++c){
        const unsigned i=4*r+c;
        if(std::fabs(corrected.m[i]-pose.m[i])>maxCorrection)return false;
    }
    rigid=corrected;
    return true;
}
inline bool Prepare(const Rig &source,Prepared &out) {
    Prepared next={};
    if(source.count==0||source.count>MaxJoints||source.palmBaseRow%3
        ||!Rigid(source.bindPalm)){out=next;return false;}
    next.count=source.count;next.palmBaseRow=source.palmBaseRow;next.bindPalm=source.bindPalm;
    Affine bindRelative[MaxJoints];
    for(unsigned i=0;i<source.count;++i){
        const Joint &joint=source.joints[i];
        if(joint.baseRow%3||joint.baseRow>255||source.palmBaseRow>255
            ||joint.baseRow==source.palmBaseRow||joint.digit>=5
            ||joint.parent<-1||joint.parent>=static_cast<int>(i)
            ||!Rigid(joint.bindLocal)||!Rigid(joint.closedLocal)||!Rigid(joint.inverseBindGlobal)){
            out=Prepared{};return false;
        }
        for(unsigned j=0;j<i;++j)if(joint.baseRow==source.joints[j].baseRow){out=Prepared{};return false;}
        if(joint.parent>=0&&source.joints[joint.parent].digit!=joint.digit){out=Prepared{};return false;}
        bindRelative[i]=joint.parent<0?joint.bindLocal:Multiply(bindRelative[joint.parent],joint.bindLocal);
        const Affine check=Multiply(Multiply(source.bindPalm,bindRelative[i]),joint.inverseBindGlobal);
        const Affine identity=Identity();
        for(unsigned v=0;v<12;++v)if(std::fabs(check.m[v]-identity.m[v])>0.00002f){out=Prepared{};return false;}
        PreparedJoint &prepared=next.joints[i];
        prepared.measured=joint;prepared.from=Rotation(joint.bindLocal);prepared.to=Rotation(joint.closedLocal);
        float dot=prepared.from.x*prepared.to.x+prepared.from.y*prepared.to.y
            +prepared.from.z*prepared.to.z+prepared.from.w*prepared.to.w;
        if(dot<0){prepared.to.x=-prepared.to.x;prepared.to.y=-prepared.to.y;
            prepared.to.z=-prepared.to.z;prepared.to.w=-prepared.to.w;dot=-dot;}
        if(dot>1)dot=1;
        if(dot<.9995f){prepared.angle=std::acos(dot);prepared.inverseSine=1.f/std::sin(prepared.angle);}
    }
    next.valid=true;out=next;return true;
}
inline Affine Interpolate(const PreparedJoint &joint,float fraction) {
    if(fraction==0)return joint.measured.bindLocal;
    if(fraction==1)return joint.measured.closedLocal;
    float from=1.f-fraction,to=fraction;
    if(joint.inverseSine>0){
        from=std::sin((1.f-fraction)*joint.angle)*joint.inverseSine;
        to=std::sin(fraction*joint.angle)*joint.inverseSine;
    }
    Quaternion q={joint.from.x*from+joint.to.x*to,joint.from.y*from+joint.to.y*to,
                  joint.from.z*from+joint.to.z*to,joint.from.w*from+joint.to.w*to};
    Normalize(q);
    float position[3];
    for(unsigned r=0;r<3;++r)position[r]=joint.measured.bindLocal.m[r*4+3]*(1.f-fraction)
        +joint.measured.closedLocal.m[r*4+3]*fraction;
    return Transform(q,position);
}
inline bool Apply(const Prepared &rig,const float curls[5],float *palette,size_t floatCount,
                  bool preserveExactClosed=false) {
    if(!rig.valid||!palette||!curls||rig.count==0||rig.count>MaxJoints)return false;
    bool allOpen=true,allClosed=true;
    for(unsigned d=0;d<5;++d){
        if(!std::isfinite(curls[d])||curls[d]<0||curls[d]>1)return false;
        allOpen=allOpen&&curls[d]==0;allClosed=allClosed&&curls[d]==1;
    }
    if((size_t(rig.palmBaseRow)+4)*4>floatCount)return false;
    Affine palm;
    std::memcpy(palm.m,palette+(rig.palmBaseRow+1)*4,sizeof(palm.m));
    if(!Finite(palm))return false;
    for(unsigned i=0;i<rig.count;++i)
        if((size_t(rig.joints[i].measured.baseRow)+4)*4>floatCount)return false;
    if(allClosed&&preserveExactClosed)return true;
    Affine relative[MaxJoints],skin[MaxJoints];
    for(unsigned i=0;i<rig.count;++i){
        const PreparedJoint &joint=rig.joints[i];
        if(allOpen){skin[i]=palm;continue;}
        const Affine local=Interpolate(joint,curls[joint.measured.digit]);
        relative[i]=joint.measured.parent<0?local:Multiply(relative[joint.measured.parent],local);
        const Affine modelRelative=Multiply(Multiply(rig.bindPalm,relative[i]),joint.measured.inverseBindGlobal);
        skin[i]=Multiply(palm,modelRelative);
        if(!Finite(skin[i]))return false;
    }
    // Commit only after the entire pose validates. Every non-finger row,
    // including the palm, other hand and watch, remains byte-identical.
    for(unsigned i=0;i<rig.count;++i)
        std::memcpy(palette+(rig.joints[i].measured.baseRow+1)*4,skin[i].m,sizeof(skin[i].m));
    return true;
}
class FrameCache {
    unsigned frame_=~0u,evaluations_=0;
    const Prepared *rig_=nullptr;
    Affine relative_[MaxJoints];
    bool ready_=false,open_=false,closed_=false;
public:
    void Invalidate(){ready_=false;rig_=nullptr;}
    unsigned Evaluations()const{return evaluations_;}
    bool Update(unsigned frame,const Prepared &rig,const float curls[5]){
        if(ready_&&frame_==frame&&rig_==&rig)return true;
        Invalidate();
        float scratch[MaxPaletteFloats]={};
        if(!rig.valid||rig.palmBaseRow>255||!curls)return false;
        const Affine identity=Identity();
        std::memcpy(scratch+(rig.palmBaseRow+1)*4,identity.m,sizeof(identity.m));
        if(!Apply(rig,curls,scratch,MaxPaletteFloats))return false;
        open_=closed_=true;
        for(unsigned d=0;d<5;++d){open_=open_&&curls[d]==0;closed_=closed_&&curls[d]==1;}
        for(unsigned i=0;i<rig.count;++i)
            std::memcpy(relative_[i].m,scratch+(rig.joints[i].measured.baseRow+1)*4,sizeof(identity.m));
        frame_=frame;rig_=&rig;ready_=true;++evaluations_;return true;
    }
    bool ApplyTo(float*palette,size_t floatCount,bool preserveClosed=false)const{
        if(!ready_||!palette||!rig_)return false;
        if((size_t(rig_->palmBaseRow)+4)*4>floatCount)return false;
        for(unsigned i=0;i<rig_->count;++i)
            if((size_t(rig_->joints[i].measured.baseRow)+4)*4>floatCount)return false;
        if(closed_&&preserveClosed)return true;
        Affine palm,result[MaxJoints];
        std::memcpy(palm.m,palette+(rig_->palmBaseRow+1)*4,sizeof(palm.m));
        if(!Finite(palm))return false;
        for(unsigned i=0;i<rig_->count;++i){result[i]=open_?palm:Multiply(palm,relative_[i]);if(!Finite(result[i]))return false;}
        for(unsigned i=0;i<rig_->count;++i)
            std::memcpy(palette+(rig_->joints[i].measured.baseRow+1)*4,result[i].m,sizeof(palm.m));
        return true;
    }
};
}
