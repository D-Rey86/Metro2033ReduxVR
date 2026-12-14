static bool UpdateSharedBodyRightRoute(bool grip,bool leftGrip,bool blocked){
    static SharedBodyGrab::RightPress input;
    EquipmentSnapshot snapshot{};
    const auto retained=HeldRightBodyEquipment();
    const bool valid=!VRMenu::GetSettings().gamepadMode
        &&IsGameplayModeActive()&&!IsPauseMenuExpected()&&!VRMenu::IsOpen()&&!IsJournalPresented()
        &&(IsNativePrimaryEmptyForFreeHand()||retained!=SharedBodyGrab::Pickup::None)
        &&GetEquipmentSnapshot(snapshot)&&snapshot.rightValid;
    bool contact=false;auto pickup=SharedBodyGrab::Pickup::None;int syringe=-1;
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
        if(!blocked&&retained!=SharedBodyGrab::Pickup::None){
            if((retained==SharedBodyGrab::Pickup::Lighter&&RightLighterContact(snapshot))
                ||(retained==SharedBodyGrab::Pickup::Charger&&RightChargerContact(snapshot)))pickup=retained;
        }else if(!blocked&&!WeaponShoulderDrawAreaOwned(snapshot,true)&&!BackpackWeaponOwnsDirectGrip(snapshot)){
            // A press at the visible holster handle must reach the weapon.
            // The larger reach zone still gives measured body items priority.
#if defined(METRO_PHYSICAL_THROWABLES)
            float throwableDistance=0.f;
            const bool throwableContact=AvailableBodyThrowablePickup(snapshot,1,&throwableDistance)>=0;
#endif
            float filterDistance=0.f,maskDepth=1e30f,filterDepth=1e30f;
            // Whichever visible item holds the palm more deeply wins a press
            // that touches both: the same rule the support hand uses.
            const bool maskTouch=!sGasMaskVisualWorn&&TouchesVisibleGasMask(snapshot,true,&maskDepth);
            const bool filterTouch=TouchesVisibleFilter(snapshot,true,false,&filterDistance,&filterDepth)
#if defined(METRO_PHYSICAL_THROWABLES)
                &&(!throwableContact||filterDistance<=throwableDistance)
#endif
                ;
            if(maskTouch&&(!filterTouch||maskDepth<=filterDepth))pickup=SharedBodyGrab::Pickup::Mask;
            else if(filterTouch)pickup=SharedBodyGrab::Pickup::Filter;
            else if(RightLighterContact(snapshot))pickup=SharedBodyGrab::Pickup::Lighter;
            else if(RightChargerContact(snapshot))pickup=SharedBodyGrab::Pickup::Charger;
            if(pickup==SharedBodyGrab::Pickup::None&&InterlockedCompareExchange(&sHealingVisualReady,0,0)){
                void* player=InterlockedCompareExchangePointer(&sGasMaskStatePlayer,nullptr,nullptr);
                unsigned bits=0;
                if(ReadHealingInventory(player,&bits))syringe=FindSharedHealingPickup(snapshot,HealingVisual::Count(bits));
#if defined(METRO_PHYSICAL_THROWABLES)
                if(syringe>=0&&ThrowableWinsSyringeContact(snapshot,1,syringe))syringe=-1;
#endif
                if(syringe>=0)pickup=SharedBodyGrab::Pickup::Syringe;
            }
            // A syringe at its calibrated chest mount can put the physical
            // controller inside the broad face sphere. Measured item contact
            // wins over that sphere, just as existing filter contact does.
            if(pickup==SharedBodyGrab::Pickup::None&&sGasMaskVisualWorn
#if defined(METRO_PHYSICAL_THROWABLES)
                &&!throwableContact
#endif
                &&BodyHandNearHead(snapshot,true,.32f)&&!BodyRightNearChest(snapshot)
                &&!WeaponShoulderDrawAreaOwned(snapshot))pickup=SharedBodyGrab::Pickup::Face;
        }
        contact=pickup!=SharedBodyGrab::Pickup::None;
    }
    const auto identity=(std::uint64_t)(uintptr_t)InterlockedCompareExchangePointer(&sWeaponHolsterEquipment,nullptr,nullptr);
    const bool owns=input.Update(grip,valid,blocked,contact,sHealingInputRightIndex,snapshot.recenter,snapshot.body.epoch,identity);
    // Retain the exact acquisition's item priority through movement. Consumers
    // reuse this contact result; face removal cannot steal a filter press.
    if(!owns||pickup!=SharedBodyGrab::Pickup::None){
        InterlockedExchange(&sSharedBodyRightPickup,owns?static_cast<LONG>(pickup):0);
        InterlockedExchange(&sSharedBodyRightSyringe,owns?syringe:-1);
    }
    InterlockedExchange(&sSharedBodyRightOwns,owns?1:0);return owns;
}
