static bool UpdateSharedBodyRightRoute(bool grip,bool leftGrip,bool blocked){
    static SharedBodyGrab::RightPress input;
    EquipmentSnapshot snapshot{};
    const bool valid=!VRMenu::GetSettings().leftHandedMode&&!VRMenu::GetSettings().gamepadMode
        &&IsGameplayModeActive()&&!IsPauseMenuExpected()&&!VRMenu::IsOpen()&&!IsJournalPresented()
        &&IsNativePrimaryEmptyForFreeHand()&&GetEquipmentSnapshot(snapshot)&&snapshot.rightValid;
    bool contact=false;auto pickup=SharedBodyGrab::Pickup::None;
    if(valid&&!blocked&&input.NeedsContact(grip)){
        // Existing left acquisitions retain priority. No contact queries occur
        // during idle or retained presses; use the current shared snapshot.
        blocked=InterlockedCompareExchange(&sSharedBodyLeftBusy,0,0)!=0;
        if(!blocked&&leftGrip){
            ChestPickupContacts chest;void* player=InterlockedCompareExchangePointer(&sGasMaskStatePlayer,nullptr,nullptr);
            ResolveChestPickupContacts(snapshot,player,chest);
            blocked=chest.Any()||TouchesVisibleGasMask(snapshot)
                ||(sGasMaskVisualWorn&&IsLeftHandNearHead());
        }
        if(!blocked){
            if(!sGasMaskVisualWorn&&TouchesVisibleGasMask(snapshot,true))pickup=SharedBodyGrab::Pickup::Mask;
            else if(sGasMaskVisualWorn){
                if(TouchesVisibleFilter(snapshot,true))pickup=SharedBodyGrab::Pickup::Filter;
                else if(BodyHandNearHead(snapshot,true,.32f)&&!BodyRightNearChest(snapshot)
                    &&!WeaponShoulderDrawAreaOwned(snapshot))pickup=SharedBodyGrab::Pickup::Face;
            }
            contact=pickup!=SharedBodyGrab::Pickup::None;
        }
    }
    const auto identity=(std::uint64_t)(uintptr_t)InterlockedCompareExchangePointer(&sWeaponHolsterEquipment,nullptr,nullptr);
    const bool owns=input.Update(grip,valid,blocked,contact,sHealingInputRightIndex,snapshot.recenter,snapshot.body.epoch,identity);
    // Retain the exact acquisition's item priority through movement. Consumers
    // reuse this contact result; face removal cannot steal a filter press.
    if(!owns||pickup!=SharedBodyGrab::Pickup::None)
        InterlockedExchange(&sSharedBodyRightPickup,owns?static_cast<LONG>(pickup):0);
    InterlockedExchange(&sSharedBodyRightOwns,owns?1:0);return owns;
}
