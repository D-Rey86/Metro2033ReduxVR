#pragma once
#include "WorldCollisionQuery.h"

namespace NextGenConvexContact {
// The measured native capsule sweeps can omit the MTD for both box primitives
// and convex meshes. Their scoped leaf adapters share this value-only state.
// One scene sweep is already reserved. Count every attempted native MTD,
// including misses, against the caller's remaining solve budget.
struct Query {
    WorldCollisionQuery::Capsule capsule;
    WorldCollisionQuery::Transform pose;
    unsigned allowance=0,extra=0;
    bool exhausted=false;
    Query(const WorldCollisionQuery::Capsule& c,const WorldCollisionQuery::Transform& p,unsigned remaining)
        :capsule(c),pose(p),allowance(remaining?remaining-1:0){}
    template<class Penetration> bool Refine(WorldCollisionQuery::Hit& hit,Penetration& penetration){
        if(hit.distance!=0)return false;
        if(extra==allowance){exhausted=true;return false;}
        ++extra;WorldCollisionQuery::Vec normal;float depth=0;
        if(!penetration(normal,depth)||!std::isfinite(depth)||depth<=0
            ||!WorldCollisionQuery::Finite(normal))return false;
        const float length=normal.x*normal.x+normal.y*normal.y+normal.z*normal.z;
        if(!std::isfinite(length)||std::fabs(length-1)>1.e-2f)return false;
        // Retain the native hit's object, face, position and flags. Only the
        // unusable initial-overlap depth/normal come from native penetration.
        hit.normal=normal;hit.distance=-depth;return true;
    }
    WorldCollisionQuery::Answer Complete(WorldCollisionQuery::Answer answer)const{
        answer.cost+=extra;
        if(exhausted){answer.valid=false;answer.budgetLimited=true;}
        return answer;
    }
};
}
