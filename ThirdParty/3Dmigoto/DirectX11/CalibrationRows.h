#pragma once

namespace CalibrationRows {
// Retire old direct IDs without aliasing them to other actions.
constexpr int CalibrateLeft=16, Preview=17, CalibrateRight=25;
constexpr int Capacity=CalibrateRight+1;
constexpr bool Retired(int row) { return row<=6 || row==13 || row==24; }
constexpr unsigned AxisMask=(0x3fu<<7) | (0x3fu<<18);
constexpr bool Axis(int row) { return row>=0 && row<24 && (AxisMask & (1u<<row)); }
constexpr int Order[] = {
#if defined(METRO_CONTROLLER_GRIP_HANDS)
    CalibrateLeft,CalibrateRight,
#endif
    Preview,7,8,9,10,11,12,18,19,20,21,22,23,14,15
};
constexpr int Count = sizeof(Order)/sizeof(Order[0]);

// Include Reset Hand Fit, never Restore All VR Defaults.
inline int NextPreview(int row,int direction) {
    constexpr int first=Order[0]==Preview?1:3, length=Count-first-1;
    for(int i=0;i<length;++i)
        if(Order[first+i]==row)return Order[first+(i+direction+length)%length];
    return Order[first];
}
}
