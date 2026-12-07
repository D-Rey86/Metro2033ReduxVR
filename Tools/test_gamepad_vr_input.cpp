#include <Windows.h>
#include <Xinput.h>
#include <cassert>
#include "../ThirdParty/3Dmigoto/DirectX11/GamepadVRInput.h"

int main()
{
    GamepadVRInput::Filter filter;
    XINPUT_GAMEPAD physical = {XINPUT_GAMEPAD_X, 198, 255, 11000, -18000, 23000, 14000};
    const auto gameplay = filter.Apply(physical, false, true);
    assert(gameplay.Gamepad.wButtons == XINPUT_GAMEPAD_X);
    assert(gameplay.Gamepad.bLeftTrigger == 198 && gameplay.Gamepad.bRightTrigger == 255);
    assert(gameplay.Gamepad.sThumbLX == 11000 && gameplay.Gamepad.sThumbLY == -18000);
    assert(gameplay.Gamepad.sThumbRX == 23000 && gameplay.Gamepad.sThumbRY == 0);
    assert(filter.Apply(physical, false, true).dwPacketNumber == gameplay.dwPacketNumber);

    const auto nativeMenu = filter.Apply(physical, false, false);
    assert(nativeMenu.Gamepad.sThumbRY == 14000 && nativeMenu.dwPacketNumber != gameplay.dwPacketNumber);
    physical.wButtons |= GamepadVRInput::MenuChord;
    assert(filter.Apply(physical, false, true).Gamepad.wButtons == XINPUT_GAMEPAD_X);
    const auto menu = filter.Apply(physical, true, true);
    assert(!menu.Gamepad.wButtons && !menu.Gamepad.bRightTrigger && !menu.Gamepad.sThumbLY);
    physical.wButtons = XINPUT_GAMEPAD_B;
    assert(filter.Apply(physical, false, true).dwPacketNumber == menu.dwPacketNumber);
    physical = {};
    physical.sThumbLY = 1300; // In-deadzone stick drift allows the menu to release input.
    filter.Apply(physical, false, true);
    physical.wButtons = XINPUT_GAMEPAD_B;
    assert(filter.Apply(physical, false, true).Gamepad.wButtons == XINPUT_GAMEPAD_B);
}
