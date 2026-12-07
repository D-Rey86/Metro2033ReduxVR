#pragma once

namespace GamepadVRInput {

constexpr WORD MenuChord = XINPUT_GAMEPAD_LEFT_THUMB | XINPUT_GAMEPAD_RIGHT_THUMB;

// Own only the VR menu and the look axis replaced by head tracking. All
// other actions keep their native XInput mapping and analog values.
class Filter {
public:
    XINPUT_STATE Apply(XINPUT_GAMEPAD physical, bool vrMenuOpen, bool headControlsPitch)
    {
        if (vrMenuOpen)
            waitForRelease_ = true;
        else if (waitForRelease_ && Neutral(physical))
            waitForRelease_ = false;

        if (waitForRelease_)
            physical = {};
        else {
            if ((physical.wButtons & MenuChord) == MenuChord)
                physical.wButtons &= ~MenuChord;
            if (headControlsPitch)
                physical.sThumbRY = 0;
        }
        if (physical.wButtons != previous_.wButtons
            || physical.bLeftTrigger != previous_.bLeftTrigger
            || physical.bRightTrigger != previous_.bRightTrigger
            || physical.sThumbLX != previous_.sThumbLX || physical.sThumbLY != previous_.sThumbLY
            || physical.sThumbRX != previous_.sThumbRX || physical.sThumbRY != previous_.sThumbRY)
            ++packet_;
        previous_ = physical;
        return {packet_, physical};
    }

private:
    static bool Neutral(const XINPUT_GAMEPAD& pad)
    {
        return !pad.wButtons
            && pad.bLeftTrigger <= XINPUT_GAMEPAD_TRIGGER_THRESHOLD
            && pad.bRightTrigger <= XINPUT_GAMEPAD_TRIGGER_THRESHOLD
            && pad.sThumbLX >= -XINPUT_GAMEPAD_LEFT_THUMB_DEADZONE
            && pad.sThumbLX <= XINPUT_GAMEPAD_LEFT_THUMB_DEADZONE
            && pad.sThumbLY >= -XINPUT_GAMEPAD_LEFT_THUMB_DEADZONE
            && pad.sThumbLY <= XINPUT_GAMEPAD_LEFT_THUMB_DEADZONE
            && pad.sThumbRX >= -XINPUT_GAMEPAD_RIGHT_THUMB_DEADZONE
            && pad.sThumbRX <= XINPUT_GAMEPAD_RIGHT_THUMB_DEADZONE
            && pad.sThumbRY >= -XINPUT_GAMEPAD_RIGHT_THUMB_DEADZONE
            && pad.sThumbRY <= XINPUT_GAMEPAD_RIGHT_THUMB_DEADZONE;
    }

    bool waitForRelease_ = false;
    DWORD packet_ = 0;
    XINPUT_GAMEPAD previous_ = {};
};

}
