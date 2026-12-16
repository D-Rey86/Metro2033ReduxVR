#pragma once

namespace CalibrationRows {
// Keep command numbers stable. The two former save rows are holes, not
// aliases for the next action (especially Reset).
constexpr bool Retired(int row) { return row==6 || row==13; }
constexpr int MatchGun=24;
constexpr int Capacity=MatchGun+1;
constexpr unsigned AxisMask=0x3fu | (0x3fu<<7) | (0x3fu<<18);
constexpr bool Axis(int row) { return row>=0 && row<24 && (AxisMask & (1u<<row)); }
constexpr int Order[] = {
#if defined(METRO_CONTROLLER_GRIP_HANDS)
    16, // Controller Calibration
#endif
    17, // Preview Weapon Fit
    0,1,2,3,4,5,MatchGun,18,19,20,21,22,23,7,8,9,10,11,12,14,15
};
constexpr int Count = sizeof(Order)/sizeof(Order[0]);

// Preview runs from the first gun slider through Reset Weapon and Hand Fit.
inline int NextPreview(int row,int direction) {
    constexpr int first=Order[0]==16?2:1, length=Count-first-1;
    for(int i=0;i<length;++i)
        if(Order[first+i]==row)return Order[first+(i+direction+length)%length];
    return 0;
}
}
