#pragma once
#include <cmath>

// Captured 17,784-index mesh, right hand (1,103 vertices). The same 70% wrist /
// 30% fingertip landmark as the normal hand, measured in the normal reference
// pose through the geometry-proven bone correspondence. Native live animation
// remains intact. No runtime geometry scan or additional resource read is needed.
inline void LateVisibleChargerRightPalm(const float* palette, float centre[3])
{
    struct Coeff { unsigned bone; float p[4]; };
    static const Coeff coefficients[] = {
        {72, {0.0113011490f, -0.0003559736f, 0.0004402854f, 0.0140260484f}},
        {78, {0.1239017236f, -0.0099422260f, 0.0127497541f, 0.1401459854f}},
        {81, {0.0792272189f, -0.0000698427f, 0.0045880648f, 0.0854358094f}},
        {84, {0.0497881019f, -0.0005065976f, 0.0030203424f, 0.0529927007f}},
        {87, {0.0004262104f, -0.0000065317f, 0.0000274698f, 0.0004465436f}},
        {90, {0.0131230031f, 0.0001472391f, 0.0004029798f, 0.0140060112f}},
        {93, {0.0033856130f, 0.0000290233f, 0.0001042876f, 0.0035895234f}},
        {114, {0.0835001034f, -0.0035514442f, -0.0024774036f, 0.0868613139f}},
        {123, {0.2084816382f, -0.0010046025f, -0.0018227503f, 0.2670359239f}},
        {126, {0.2742567653f, -0.0033342733f, -0.0041694030f, 0.3354601403f}},
    };
    centre[0] = centre[1] = centre[2] = 0.0f;
    for (const Coeff& c : coefficients)
        for (unsigned r = 0; r < 3; ++r) {
            const float* row = palette + (c.bone + 1 + r) * 4;
            centre[r] += row[0]*c.p[0] + row[1]*c.p[1]
                + row[2]*c.p[2] + row[3]*c.p[3];
        }
}

// Keep the anatomical palm at its legacy neutral-controller placement. The old
// profile compensates a different skeleton's pivot; rotating that compensation
// with the controller produced a 42cm lever arm. Evaluate the reference placement
// in the unrotated head frame, then pre-cancel the camera just as the parent does.
// A0 is the original charger calibration (-.058,0,0), fixed across save/restart.
// This also removes the inherited (1-scale)*D*nativeR*oldPivot term at other scales.
inline void AnchorLateChargerPalm(const float inverseView[9], const float base[9],
    const float rotated[9], const float nativeR[9], float scale,
    const float oldPivot[3], const float palm[3], float target[3])
{
    static const float cp = cosf(-0.058f), sp = sinf(-0.058f);
    const float delta[3] = {palm[0]-oldPivot[0],palm[1]-oldPivot[1],palm[2]-oldPivot[2]};
    const float referenceDelta[3] = {delta[0],cp*delta[1]-sp*delta[2],sp*delta[1]+cp*delta[2]};
    float nativeLever[3];
    for (unsigned r=0;r<3;++r)
        nativeLever[r]=(1-scale)*(nativeR[r*3]*oldPivot[0]
            +nativeR[r*3+1]*oldPivot[1]+nativeR[r*3+2]*oldPivot[2]);
    for (unsigned r=0;r<3;++r)
        for (unsigned c=0;c<3;++c)
            target[r] += inverseView[r*3+c]*(nativeLever[c]+scale*referenceDelta[c])
                -base[r*3+c]*nativeLever[c]-scale*rotated[r*3+c]*delta[c];
}
