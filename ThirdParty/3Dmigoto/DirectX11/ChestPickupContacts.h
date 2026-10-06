#pragma once
// Per-input-update results shared by mask arbitration and item acquisition.
// Unknown values defer to the item's normal contact query.
struct ChestPickupContacts {
    int filter=-1;
    int syringe=-2;
    bool Any() const {return filter==1||syringe>=0;}
};
