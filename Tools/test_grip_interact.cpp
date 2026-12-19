#include "../ThirdParty/3Dmigoto/DirectX11/GripInteract.h"
#include <cassert>

int main() {
    GripInteract::Button button;
    GripInteract::Hand support{3, false, true}, weapon{4, false, false};
    assert(!button.Update(true, support, weapon));
    weapon.down = true;
    assert(!button.Update(true, support, weapon));
    support.down = true;
    assert(button.Update(true, support, weapon));
    assert(button.Update(true, support, weapon)); // Native hold stays down.
    support.down = false;
    weapon.empty = true;
    assert(!button.Update(true, support, weapon)); // A held grip cannot rebind.
    weapon.down = false;
    assert(!button.Update(true, support, weapon));
    weapon.down = true;
    assert(button.Update(true, support, weapon));
    assert(!button.Update(false, support, weapon)); // Menu cancels the hold.
    assert(!button.Update(true, support, weapon));
    weapon.down = false;
    assert(!button.Update(true, support, weapon));
    weapon.down = true;
    assert(button.Update(true, support, weapon));
    weapon.device = GripInteract::NoDevice;
    assert(!button.Update(true, support, weapon));
    weapon.device = 4;
    assert(!button.Update(true, support, weapon)); // Tracking recovered closed.
    support.down = true;
    assert(button.Update(true, support, weapon));
    support.empty = false;
    assert(!button.Update(true, support, weapon));
    support.empty = true;
    assert(!button.Update(true, support, weapon));
    support.down = weapon.down = false;
    assert(button.UpdateHands(true, support, weapon) == 0);
    support.down = weapon.down = true;
    assert(button.UpdateHands(true, support, weapon) == 3);
    support.down = false;
    assert(button.UpdateHands(true, support, weapon) == 2);

    // Armed door interaction, hold after the text disappears, repeated
    // taps, physical ownership, blocked presses and tracking recovery.
    button.Cancel();
    support={3,false,true}; weapon={4,false,false,false,true};
    assert(!button.Update(true,support,weapon));
    weapon.down=true;
    assert(!button.Update(true,support,weapon));
    weapon.prompted=true;
    assert(!button.Update(true,support,weapon));
    for(int i=0;i<6;++i){
        weapon.down=false;
        assert(!button.Update(true,support,weapon));
        weapon.down=weapon.prompted=true;
        assert(button.UpdateHands(true,support,weapon)==2);
        weapon.prompted=false;
        assert(button.UpdateHands(true,support,weapon)==2);
    }
    weapon.available=false;
    assert(!button.Update(true,support,weapon));
    weapon.available=weapon.prompted=true;
    assert(!button.Update(true,support,weapon));
    weapon.device=5;
    assert(!button.Update(true,support,weapon));

    GripInteract::WorldPress world;
    assert(!world.Update({3, true, true}, true)); // Tracking connected with the grip down.
    assert(!world.Update({3, false, true}, true));
    assert(world.Update({3, true, true}, true));
    const auto first = world.Current();
    assert(first && world.SuppressesBody(0));
    assert(!world.SuppressesBody(first)); // No reachable world target, pass to worn gear.
    assert(world.Update({3, true, false}, true));
    assert(world.Current() == first); // The rejected squeeze cannot retry after the gear grab.
    assert(!world.Update({3, false, true}, true));
    assert(world.Update({3, true, true}, true));
    assert(world.Current() != first && world.SuppressesBody(first));
    assert(!world.Update({4, true, true}, true));
    assert(!world.Update({4, false, true}, false));
    assert(!world.Update({4, true, true}, false));
}
