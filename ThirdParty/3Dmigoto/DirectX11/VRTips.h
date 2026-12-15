#pragma once

#include "VRMenu.h"

// This reference is independent of the campaign tutorial flags. A page is
// evaluated only when the selection changes, using effective session options.
namespace VRTips {
struct Block { const char* heading; const char* body; };
struct Page { const char* name; const char* section; Block a, b, c; };
struct Preferences {
    bool left, swap, stickJump, autoStow, cosmetic, manual, guide, physical, loose, dropped, pad;
};
inline Preferences Current() {
    const auto& s=VRMenu::GetSettings();
    return {VRMenu::LeftHandedActive(),s.swapAnalogSticks,s.stickJumpCrouch,s.autoHolster,
        s.cosmeticSupportGrip,VRMenu::ManualReloadActive(),s.reloadHelp,VRMenu::ImmersivePickupsActive(),
        VRMenu::ActiveWorldItemsMode()==VRMenu::PickupMode::Immersive,
        VRMenu::ActiveWeaponAmmoMode()==VRMenu::PickupMode::Immersive,s.gamepadMode};
}

// Keep the two controller diagrams first. Reading either reference never
// changes the active layout. All remaining topics follow the player's hand.
constexpr int Count=41;
inline Page Topic(int index,const Preferences& p) {
    switch(index) {
    case 0: return {"Right-hand controls","CONTROLLER BINDINGS",{},{},{}};
    case 1: return {"Left-hand controls","CONTROLLER BINDINGS",{},{},{}};
    case 2: return {"Menu & pause","CONTROLS",
         {"Pause",p.left?"Hold Right Trigger and click the left stick. This combination stays the same with Swap Sticks.":p.swap?"Hold Left Trigger and click the left stick. You have Swap Sticks on.":"Hold Left Trigger and click the right stick."},
         {"Menu button","On OpenXR, the left Menu button can also pause if the runtime passes it to Metro. Use the combination above if it opens SteamVR."},
         {"Browse","Open Options > VR Menu. Move up or down to select a row. Use the right stick left or right to adjust a value. A selects and B goes back."}};
    case 3: return {"Move & turn","CONTROLS",
         {"Move and sprint",p.swap?"Move with the right stick. Click it to sprint. Turn with the left stick.":"Move with the left stick. Click it to sprint. Turn with the right stick."},
         {"Choose your turn","Under Controls, select Snap for fixed turns or Smooth for continuous turns. Snap Angle sets the step. Smooth Turn Sensitivity sets the speed."},
         {"Change sides","Swap Sticks exchanges movement, turning and their clicks. Left Dominant changes the hand roles separately. Restart Metro after changing dominance."}};
    case 4: return {"Jump & crouch","CONTROLS",
         {"Jump",p.stickJump?(p.swap?"Push the left stick up to jump.":"Push the right stick up to jump."):"Press A on the right controller to jump."},
         {"Crouch",p.stickJump?"Push the turning stick down to toggle crouch. Center the stick before the next input.":"Press B on the right controller to toggle crouch. You can also crouch physically."},
         {"Change the shortcut","Choose Controls > Jump / Crouch to switch between buttons and vertical stick movement. Release the support trigger first."}};
    case 5: return {"Recenter & seating","CONTROLS",
         {"Reset your view","Face forward and choose Controls > Recenter. You can also hold the pause combination to reset your aim or use your headset's recenter command."},
         {"Play sitting down","Choose Controls > Seated Mode for seated play. Follow the restart notice when changing a setting."},
         {"Check your reach","After recentering, check the position of the backpack and chest items. Adjust them under Body from the pause menu."}};
    case 6: return {"Use & collect","INTERACTIONS",
         {"Interact","Look at a prompt and tap Grip with an empty hand. Use this for doors, switches and items handed to you by a character."},
         {"Loose supplies",p.loose?"Hold Grip on a supply, bring it to your chest and release to collect. Release away from your body to set it down.":"Quick Grip is active. Point at the supply and tap Grip when its prompt appears."},
         {"At a distance","Look or point at an item until the prompt appears. Tap Grip with an empty hand. Change the collection style under Controls > World Items."}};
    case 7: return {"Doors & containers","INTERACTIONS",
         {"Find the edge","For a movable lid or door, hold Grip along its edge. Move your hand with the lid to open it. Push it back to close it."},
         {"Use the prompt","For a scripted door or switch, wait for the interaction prompt and tap Grip with a free hand."},
         {"Locked safes","Collect the matching key first. Return to the safe and use its Grip prompt."}};
    case 8: return {"Scavenging","INTERACTIONS",
         {"Collect supplies","Look at a body and tap Grip with an empty hand. Available supplies move into your inventory."},
         {"Dropped items",p.dropped?"Look at a dropped weapon and tap Grip to collect available ammo. With Immersive selected, grabbing it also works.":"Quick Grip is active for dropped weapon ammo. Look at the item and tap Grip. A full reserve cannot take more."},
         {"Move a body",p.physical?"Hold Grip on the torso or a limb and move your hand. Use both hands for a steadier lift.":"Turn on Immersive Pickups under Controls to move bodies with Grip."}};
    case 9: return {"Dialogue choices","INTERACTIONS",
         {"Read the prompt","In a conversation, look for the choices marked Left Grip and Right Grip. They refer to your physical hands in both hand modes."},
         {"Choose a reply","Tap the grip named beside your reply. Release it before choosing the next prompt."},
         {"After the choice","Ordinary Grip interactions resume when Metro closes the conversation choices."}};
    case 10: return {"Trading","INTERACTIONS",
         {"Select an item","Choose the item in the vendor's list before confirming a transaction."},
         {"Sell","Press X on the physical left controller."},
         {"Buy","Press A on the physical right controller. The vendor buttons stay on the same sides in both hand modes."}};
    case 11: return {"Backpack","EQUIPMENT",
         {"Reach",p.left?"Reach over your right shoulder with an empty hand. Hold Grip and pull the backpack forward.":"Reach over your left shoulder with an empty hand. Hold Grip and pull the backpack forward."},
         {"Use your free hand","Keep holding the pack while you take an item. The pack holds the journal, gas mask, spare filters and other gear."},
         {"Put it away","Release the hand holding the pack to stow it. If an item is hard to reach, see Body placement and Grab areas."}};
    case 12: return {"Journal & ammo","EQUIPMENT",
         {"Two pages","Pull your backpack forward. Page 1 shows your objectives. Page 2 shows reserve ammo. The red line marks the active ammo type."},
         {"Switch pages","Press Trigger on the hand holding the pack to switch pages. Stowing the pack keeps your place. Restarting the game opens page 1."},
         {"Read up close","Hold Grip to lift the journal. Use Trigger on the hand holding the journal to switch pages. Release Grip to put it back."}};
    case 13: return {"Gas mask & wiping","EQUIPMENT",
         {"Put it on","Hold Grip on the gas mask on your backpack and bring it to your face. Check the filter time on your watch."},
         {"Clear the view","Move an empty hand across the front of the worn mask to wipe it."},
         {"Take it off","Grip the mask at your face and pull it away. In Metro, a mask with no filter time left gives no protection from toxic air."}};
    case 14: return {"Filters & watch","EQUIPMENT",
         {"Replace a filter","Hold Grip on a spare filter on your backpack or chest. Bring it to the worn mask and twist your wrist while holding Grip."},
         {"Check the timer","Look at your watch to confirm that the filter time changed."},
         {"Move a spare","With the backpack out, grip a spare and let go at the chest cue. Release it at the pack mount to move it back. The placement saves automatically."}};
    case 15: return {"Flashlight & lighter","EQUIPMENT",
         {"Flashlight","Tap Trigger with an empty hand beside your temple to toggle the light. Switch it off to stay in the shadows."},
         {"Lighter","Grip the equipped lighter with a free hand."},
         {"Dim lights","Take the charger from your backpack to restore power. See Charger for the hand controls."}};
    case 16: return {"Night vision","EQUIPMENT",
         {"Find the goggles","The gesture becomes available once you have collected the night vision goggles."},
         {"Put them on",p.left?"Hold Right Trigger in front of your face and pull down.":"Hold Left Trigger in front of your face and pull down."},
         {"Lift them off","Hold the same trigger in front of your face and lift your hand up. Use the backpack charger to restore power."}};
    case 17: return {"Charger","EQUIPMENT",
         {"Take the charger","Use your right hand to grip the pump handle on the backpack in either hand mode."},
         {"Restore power","Squeeze Right Trigger to pump. You can do this one-handed. To pass it over, grip the fixed loop with the left hand before releasing the right."},
         {"Stow it","Grip the levers again with the right hand to resume pumping. Release both grips to put the charger away."}};
    case 18: return {"Medkits","EQUIPMENT",
         {"Take a medkit","Grip a syringe at your chest. Use a free hand and keep holding Grip."},
         {"Use it in game","Touch the syringe to your character's body or other arm and press the trigger on the hand holding it."},
         {"Adjust the reach","If the chest slot is hard to reach, open Body in the pause menu to move it or resize its grab area."}};
    case 19: return {"Carry & swap","INVENTORY",
         {"Your slots",p.left?"The revolver slot is at your left hip. Long weapons use shoulder slots. Tap Grip at a slot to draw or press Y to cycle.":"The revolver slot is at your right hip. Long weapons use shoulder slots. Tap Grip at a slot to draw or press Y to cycle."},
         {"Holster",p.autoStow?"Auto Holster is on. Keep Grip held when drawing. Release the dominant Grip to stow. Releasing the other grip ends the two-hand pose.":"Tap Grip at the item's holster or over an empty shoulder to stow it. Turn on Controls > Auto Holster to stow when you release Grip."},
         {"Swap a world pickup",p.physical?"Carry a dropped item to either shoulder and release Grip. This replaces your selected slot, or your last selection if holstered.":"Enable Immersive Pickups under Controls to swap a dropped item into your inventory at either shoulder."}};
    case 20: return {"Inventory swaps","INVENTORY",
         {"Backpack slot","With all three long weapon slots filled, hold the pack in your support hand."},
         {"Swap with the third long weapon","With a long weapon drawn, move your dominant hand to the handle of the weapon on the backpack. Tap Grip to swap them."},
         {"Draw from the pack","With your dominant hand empty, tap Grip at the same handle to take the stored weapon."}};
    case 21: return {"Two-hand pose","INVENTORY",
         {"Start the pose","Use support Grip at the forward hand position on the virtual model. Release it to return to one hand."},
         {"Revolver","Bring your controllers side by side and hold the support Grip. The revolver pose is always cosmetic."},
         {"Cosmetic Two-Hand Grip",p.cosmetic?"On. The support hand follows the model. Only the dominant controller sets its direction.":"Off. Both hands affect direction on supported models. Turn this option on under Controls for a purely visual pose."}};
    case 22: return {"Reload controls","INVENTORY",
         {"Current mode",p.manual?"Manual Reload is active. Under Reload, enable Reload Help for the next available action.":"Manual Reload is off. Metro can reload automatically on empty. Change the mode under Reload and restart the game."},
         {"Buttons",p.manual?(p.left?"Tap X to drop a magazine or toggle open / closed. Hold X for a button reload. The turning stick click also works for manual actions.":"Click the turning stick to drop a magazine or toggle open / closed. Press X for a button reload."):"Use X for a button reload. The manual interaction guide requires Manual Reload."},
         {"On-screen guide",p.guide?"Reload Help is on. Follow the colored highlight and moving outline. The guide advances as the game accepts each action.":"Reload Help is off. Turn it on under Reload for the step-by-step overlay."}};
    case 23: return {"Pouch & prompts","INVENTORY",
         {"Find the pouch","With Manual Reload active, use Grip at the ammo pouch when the guide highlights it. Adjust the pouch location under Body."},
         {"Context actions","The manual action changes with the selected model. Watch the highlighted part and use the free controller. Help closes when you finish or switch slots."},
         {"Practice","Open the Firing Range and use Refill Reserve or Empty Weapon to repeat the tutorial. Practice has its own inventory."}};
    case 24: return {"Ammo selection","INVENTORY",
         {"Inventory choice","The Bastard, Kalash, Kalash 2012 and VSV support a second ammo type in Metro."},
         {"Pouch shortcut","With Manual Reload on, hold the support Trigger while using Grip at the pouch to select military-grade ammo."},
         {"Watch your balance","Military-grade rounds are also your currency at vendors. Release the trigger for the ordinary pouch selection."}};
    case 25: return {"Special gestures","INVENTORY",
         {"Pump gesture","On the Tikhar, Helsing and Flamethrower, the game reads the support Trigger at the highlighted handle. Move that controller with the outline."},
         {"Charge gesture","On the Hellbreath, hold the support Trigger at the charge bars. Press and release the same Grip for each game charge."},
         {"Flick gesture","The Revolver and Duplet support a flick to close the open animation. The manual action button works too."}};
    case 26: return {"Throwable slots","INVENTORY",
         {"Move an item","Hold the backpack out and use free-hand Grip on a throwable. Let go at a highlighted body slot. Reverse the gesture to store it on the pack."},
         {"Hand gestures","Keep Grip held to carry a selected throwable. The game uses controller motion and the Grip release for its throw gesture."},
         {"Melee pose","Grip the equipped melee item with a free hand. The dominant trigger switches the virtual grip pose. Release Grip to stow it."}};
    case 27: return {"Scopes & reticle","INVENTORY",
         {"Lens view","Supported 2x and 4x optics magnify the lens automatically. The surrounding scene stays at normal size."},
         {"Reticle","Use UI to change the reticle style, size and position. Preview UI in Game is available from the pause menu."},
         {"Reflex brightness","Adjust the marker under UI > Reflex Brightness. The marker can disappear outside the visible glass."}};
    case 28: return {"Firing Range","PRACTICE",
         {"From the title","Choose Chapters > Firing Range to enter without restarting. As a backup, Options > VR Menu > Reload > Firing Range restarts Metro with a temporary profile."},
         {"At the bench","Tap Grip with an empty hand at Loadout. Select an item, then Attachments to customize it. Use Refill Reserve or Empty Weapon for practice."},
         {"Leave practice","Open Options > VR Menu > Reload and select the Firing Range row marked Exit. The backup route restarts Metro again. Your campaign stays separate."}};
    case 29: return {"Body placement","SETUP",
         {"Choose a destination","Pause in game. In VR Menu > Body, choose Item Placement and enable Move Body Items. Arm mounts use IK Arms."},
         {"Position your gear","Return to gameplay. Grip the item with either hand, move and rotate it into place, then click the same Grip again to save."},
         {"Start over","Use Reset Body Item Locations under Body to restore the original positions. Grab areas have a separate reset."}};
    case 30: return {"Grab areas","SETUP",
         {"Show the targets","Pause and choose Body > Show Grab Areas to see where your hand can interact with body items."},
         {"Adjust reach","Choose Resize Body Grab Areas. Grip to select an item, use the sticks to resize it and grip again to save. B finishes."},
         {"Reset","Reset Body Grab Areas restores the default reach sizes independently of your item positions."}};
    case 31: return {"Calibration","SETUP",
         {"Controller Calibration","With a gun drawn, open VR Menu > Calibration > Controller Calibration. Fine adjustments autosave after a second. If saving fails, press A to retry."},
         {"Choose a hand","Move the left stick up or down to select the gun in your dominant hand or your free support hand. Press A to freeze the pose."},
         {"Line up and save","The blue outline follows your controller. Line up with the frozen grip or palm. Press A again to save or B to cancel."}};
    case 32: return {"Left-hand models","SETUP",
         {"Switch hands","Select Controls > Left Dominant and restart Metro. The two controller pages in Tips reflect your stick settings without changing hands."},
         {"Original models","Original Left-Hand Gun Models keeps the original model orientation for the Kalash, Kalash 2012, AKSU and VSV. The revolver stays mirrored."},
         {"Independent settings","Your dominant hand stays on the left. Swap Sticks controls movement and turning separately."}};
    case 33: return {"Scripted scenes","COMFORT",
         {"Original","Picture > Scripted Scene View changes how the camera follows story scenes. Original keeps the standard scripted view."},
         {"Free Look","Look around with a level horizon. Turn your head to follow the action. Some scenes set forward once on entry or at a cut."},
         {"Follow Cam","By default, Metro turns and tilts the view with the scene. You can still look around. Choose Free Look if automatic turns feel uncomfortable."}};
    case 34: return {"World collision","COMFORT",
         {"Setting","Under Controls, use World Collision to change whether held models react to nearby scenery."},
         {"Close spaces","If a virtual hand or item stops against a surface, bring your controller back toward you and approach from a clearer angle."},
         {"Reach and fit","Use Body to adjust wearable targets. Calibration controls the alignment of the held model and support hand."}};
    case 35: return {"Picture & comfort","COMFORT",
         {"Render mode","True Stereo renders both eyes together. AER alternates eyes. Try True Stereo if motion looks different between eyes."},
         {"Resolution","Higher Resolution Scale increases detail and GPU work. If movement looks uneven, lower the scale and check the same scene again."},
         {"Brightness","Picture > Brightness and Metro's Gamma slider control the same setting. Use Snap turning under Controls if smooth turns feel uncomfortable."}};
    case 36: return {"Vehicle controls","CONTROLS",
         {"Mounted view","Some vehicle scenes use a fixed position. Follow the on-screen prompts while the story controls movement."},
         {"Trolley",p.swap?"Use the left stick for the mounted view on the trolley.":"Use the right stick for the mounted view on the trolley."},
         {"Return to play","When Metro returns control, your normal movement and turning settings apply again."}};
    case 37: return {"Haptics","SETUP",
         {"Controllers","Watch for vibration when your hand reaches an interactive area. Other cues include pickups, impacts and landings."},
         {"Optional vest","Pair a bHaptics TactSuit and keep bHaptics Player running. Enable bHaptics Vest under Controls."},
         {"Strength","Use Vest Strength under Controls to change the intensity. The vest option is off by default."}};
    case 38: return {"Gamepad mode","SETUP",
         {"Switch input","Choose Controls > Gamepad Mode and follow the restart notice. Use a compatible gamepad for Metro's standard actions."},
         {"Look and move","Use your headset to look around. Use the gamepad sticks to move and turn. Physical hand gestures require motion controllers."},
         {"Read these tips","The D-pad or left stick selects topics. Press B to go back. The two diagrams show motion controller bindings."}};
    case 39: return {"OFXR frame generation","PERFORMANCE",
         {"Smoother motion","If the game looks choppy, OFXR can generate extra frames between rendered frames to make movement look smoother."},
         {"How to enable it","In the VR launcher, select OpenXR and True Stereo. Check OFXR frame generation, then press Play."},
         {"Compare the result","Try the same area with OFXR on and off. If you see ghosting or feel more input delay, turn it off before your next launch."}};
    case 40: return {"Diagnostics","SUPPORT",
         {"Headset and GPU compatibility","Before Play, choose this mode in launcher Diagnostics for startup and display issues. After a crash, reopen the launcher and use Send Logs. Sharing a minidump is optional."},
         {"Frame pacing","For stutter, pause near the problem. Go to Options > VR Menu > Controls > Capture Now. Resume and play for 10 seconds."},
         {"Input and tracking","For grip or tracking issues, use Controls > Start Capture. Resume, repeat the issue, then Stop Capture. Wait for Saved. Exit and use Send Logs in the launcher."}};
    default: return {};
    }
}
} // namespace VRTips
