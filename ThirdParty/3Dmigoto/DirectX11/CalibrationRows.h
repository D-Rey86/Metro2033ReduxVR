#pragma once

namespace CalibrationRows {
// Keep command numbers stable. The two former save rows are holes, not
// aliases for the next action (especially Reset).
constexpr bool Retired(int row) { return row==6 || row==13; }
constexpr bool Axis(int row) { return row>=0 && row<=12 && !Retired(row); }
constexpr int Order[] = {
#if defined(METRO_CONTROLLER_GRIP_HANDS)
    16, // Controller Calibration
#endif
    17, // Preview Weapon Fit
    0,1,2,3,4,5,7,8,9,10,11,12,14,15
};
constexpr int Count = sizeof(Order)/sizeof(Order[0]);

// In-game preview contains only the axes and Reset Weapon and Hand Fit.
inline int NextPreview(int row,int direction) {
    do { row=(row+direction+15)%15; } while(Retired(row));
    return row;
}
}
