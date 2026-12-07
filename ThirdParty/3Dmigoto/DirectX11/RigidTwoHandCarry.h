#pragma once
#include "NativeVisualMount.h"
#include "WorldContact.h"

namespace RigidTwoHandCarry {
using namespace WorldContact;

inline Vec Cross(Vec a, Vec b)
{
    return {a.y*b.z-a.z*b.y, a.z*b.x-a.x*b.z, a.x*b.y-a.y*b.x};
}

// Keep the single-hand pose's roll and scale. Rotate its grip axis to the
// axis between the physical hands and balance any difference in span evenly.
inline void Fit(Affine& pose, const Vec (&local)[2], Vec first, Vec second)
{
    const Vec span = Sub(Point(pose, local[1]), Point(pose, local[0]));
    const Vec hands = Sub(second, first);
    const float spanLength = Length(span), handsLength = Length(hands);
    if (spanLength > .001f && handsLength > .001f) {
        const Vec from = Mul(span, 1.f/spanLength), to = Mul(hands, 1.f/handsLength);
        const float cosine = Dot(from, to);
        Vec axis = Cross(from, to);
        const bool halfTurn = cosine < -.9999f;
        if (halfTurn) {
            const Vec reference = std::fabs(from.y) < .8f ? Vec{0,1,0} : Vec{1,0,0};
            axis = Cross(from, reference);
            axis = Mul(axis, 1.f/Length(axis));
        }
        for (unsigned c=0; c<3; ++c) {
            const Vec v{pose.m[c], pose.m[c+4], pose.m[c+8]};
            const Vec rotated = halfTurn ? Sub(Mul(axis, 2.f*Dot(axis,v)),v)
                : Add(Add(v,Cross(axis,v)),Mul(Cross(axis,Cross(axis,v)),1.f/(1.f+cosine)));
            pose.m[c]=rotated.x; pose.m[c+4]=rotated.y; pose.m[c+8]=rotated.z;
        }
    }
    const Vec midpoint = Mul(Add(local[0], local[1]), .5f);
    Translate(pose, Sub(Mul(Add(first, second), .5f), Point(pose, midpoint)));
}

inline Vec Position(const float pose[12]) { return {pose[3],pose[7],pose[11]}; }

class GripPair {
    Vec local_[2]{};
    bool active_=false;
public:
    void Reset() { active_=false; }
    bool Active() const { return active_; }
    bool Begin(const Affine& object, Vec first, Vec second)
    {
        Affine inverse;
        if(!NativeVisualReplay::MountInverse(object.m,inverse.m))return false;
        local_[0]=Point(inverse,first);
        local_[1]=Point(inverse,second);
        return active_=true;
    }
    void Update(Affine& object, Vec first, Vec second) const { Fit(object,local_,first,second); }
    Vec Grip(const Affine& object,unsigned hand) const { return Point(object,local_[hand]); }
};
}
