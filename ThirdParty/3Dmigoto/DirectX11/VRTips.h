#pragma once

#include "VRMenu.h"

// This reference is independent of the campaign tutorial flags. A page is
// evaluated only when the selection changes, using effective session options.
namespace VRTips {
struct Block { const char* heading; const char* body; };
struct Page { const char* name; const char* section; Block a, b, c; };
struct Preferences {
    bool left, swap, stickJump, autoStow, cosmetic, manual, guide, physical, loose, dropped, pad;
    bool triggerGrab = false, bodyTurn = true, buttonOnly = false;
};
inline Preferences Current() {
    const auto& s=VRMenu::GetSettings();
    return {VRMenu::LeftHandedActive(),s.swapAnalogSticks,s.stickJumpCrouch,s.autoHolster,
        s.cosmeticSupportGrip,VRMenu::ManualReloadActive(),s.reloadHelp,VRMenu::ImmersivePickupsActive(),
        VRMenu::ActiveWorldItemsMode()==VRMenu::PickupMode::Immersive,
        VRMenu::ActiveWeaponAmmoMode()==VRMenu::PickupMode::Immersive,s.gamepadMode,s.reloadTriggerGrab,
        s.trolleyBodyTurn,s.buttonOnlyHinges};
}

// Keep the two controller diagrams first. Reading either reference never
// changes the active layout. All remaining topics follow the player's hand.
constexpr int Count=46;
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
         {"Reset your view","Face forward. Use Controls > Recenter, hold the pause shortcut or use headset recenter. A dedicated right Menu button also works when held."},
         {"Play sitting down","Choose Controls > Seated Mode for seated play. Follow the restart notice when changing a setting."},
         {"Check your reach","After recentering, check the position of the backpack and chest items. Adjust them under Body from the pause menu."}};
    case 6: return {"Use & collect","INTERACTIONS",
         {"Interact","Use either Grip when prompted for a door, switch or item handed to you by a character."},
         {"Loose supplies",p.loose?"Hold Grip on a supply, bring it to your chest and release to collect. Release away from your body to set it down.":"Quick Grip is active. Point at the supply and tap Grip when its prompt appears."},
         {"At a distance","Look or point at an item until the prompt appears. Tap Grip with an empty hand. Change the collection style under Controls > World Items."}};
    case 7: return {"Doors & containers","INTERACTIONS",
         {"Find the edge","For a movable lid or door, hold Grip along its edge. Move your hand with the lid to open it. Push it back to close it."},
         {"Scripted scenes","For a Grip prompt, press, hold or tap either Grip as shown. Move clear of equipment first. For dialogue, use the side named on screen."},
         {"Locked safes","Collect the matching key first. Return to the safe and use its Grip prompt."}};
    case 8: return {"Scavenging","INTERACTIONS",
         {"Collect supplies","Look at a body and tap Grip with an empty hand. Available supplies move into your inventory."},
         {"Dropped items",p.dropped?"Look at a dropped gun and tap Grip to collect ammo. Grabbing the gun also works. You can only take what fits in reserve.":"In Quick Grip mode, look at a dropped gun and tap Grip to collect ammo. A full reserve cannot take more."},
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
         {"Put it away","Release Grip to stow the pack. If grab areas overlap, aim for the center of the mask, filter or throwable you want."}};
    case 12: return {"Journal & ammo","EQUIPMENT",
         {"Two pages","Pull your backpack forward. Page 1 shows your objectives. Page 2 shows reserve ammo. The red line marks the active ammo type."},
         {"Switch pages","Press Trigger on the hand holding the pack to switch pages. Stowing the pack keeps your place. Restarting the game opens page 1."},
         {"Read up close","Hold Grip to lift the journal. Use Trigger on the hand holding the journal to switch pages. Release Grip to put it back."}};
    case 13: return {"Gas mask & wiping","EQUIPMENT",
         {"Put it on","Hold Grip on the backpack mask and bring it to your face. Release Grip once it is on. Check your watch for filter time."},
         {"Wipe the visor","Swipe an empty hand across the worn mask. Replace the filter before time runs out to stay protected in toxic air."},
         {"Take it off","Hold Grip at your face with either free hand. Pull about 9 cm. Keep holding to carry it. Bring it back to wear or release to stow."}};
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
         {"Take the charger","Grip the pump handle on the backpack with your right hand in either layout. You can still check the gauge at full charge."},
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
         {"Start the pose","Grip the fore-end to halve recoil. For reduced recoil when aiming instead, choose Controls > Recoil Control > Aim Down Sights."},
         {"Revolver","Bring your controllers side by side and hold the support Grip. The revolver pose is always cosmetic."},
         {"Cosmetic Two-Hand Grip",p.cosmetic?"On. The support hand follows the model. Only the dominant controller sets its direction.":"Off. Both hands affect direction on supported models. Turn this option on under Controls for a purely visual pose."}};
    case 22: return {"Reload controls","INVENTORY",
         {"Current mode",p.manual?"Manual Reload is active. Under Reload, enable Reload Help for the next available action.":"Manual Reload is off. Metro can reload automatically on empty. Change the mode under Reload and restart the game."},
         {"Buttons",p.manual?(p.left?"Tap X to drop a magazine or toggle open / closed. Hold X for a button reload. The turning stick click also works for manual actions.":"Click the turning stick to drop a magazine or toggle open / closed. Press X for a button reload."):"Use X for a button reload. The manual interaction guide requires Manual Reload."},
         {"On-screen guide",!p.manual?"Reload Help needs Manual Reload. You can practice manual reloads in the Firing Range without changing your campaign settings.":p.guide?"Reload Help is on. Follow the colored highlight and moving outline. The guide advances as the game accepts each action.":"Reload Help is off. Turn it on under Reload for the step-by-step overlay."}};
    case 23: return {"Pouch & prompts","INVENTORY",
         {"Grab and release",!p.manual?"Manual Reload is off. Turn it on under Reload and restart Metro to grab magazines, rounds and moving parts.":p.triggerGrab?"Hold the support Trigger to grab magazines, rounds or moving parts. Release to let go. Grip still steadies the gun.":"Hold the support Grip to grab magazines, rounds or moving parts. Release Grip to let go."},
         {"Switch buttons","Use Reload > Trigger Reload Grabs to switch the grab button. Your weapon hand still fires with Trigger."},
         {"Find the pouch","Take fresh ammo from the pouch. Adjust its position under Body. Enable Reload Help to highlight the next step."}};
    case 24: return {"Ammo selection","INVENTORY",
         {"Inventory choice","The Bastard, Kalash, Kalash 2012 and VSV support a second ammo type in Metro."},
         {"Pouch shortcut",p.triggerGrab?"With Trigger Reload Grabs on, hold the support Grip first. Squeeze Trigger on that hand at the pouch for military-grade ammo.":"With Manual Reload on, hold the support Trigger while using Grip at the pouch to select military-grade ammo."},
         {"Watch your balance","Military-grade rounds are also your currency at vendors. Use the grab button alone for ordinary ammo."}};
    case 25: return {"Special gestures","INVENTORY",
         {"Pump gesture","On the Tikhar, Helsing and Flamethrower, hold the support Trigger at the pump handle and move it through a full stroke."},
         {"Charge gesture","On the Hellbreath, hold the support Trigger at the charge bars. Squeeze and release Grip on that hand for each charge."},
         {"Revolver and Duplet",p.buttonOnly?"Button-Only Open / Close is on under Controls. Click the turn stick to open or close. Load rounds or shells by hand.":"Flick to close or click the turn stick. For buttons only, turn on Controls > Button-Only Open / Close."}};
    case 26: return {"Throwable slots","INVENTORY",
         {"Move an item","Hold the pack out. Grip a throwable and release at a body slot or back on the pack. Read the throwing knife count on its handle or empty holder."},
         {"Throw","Hold Grip to carry and release as you throw. For a grenade, use the holding hand's Trigger or touch the wick to the lighter flame."},
         {"Melee knife","Grip with either free hand and release to stow. When holding it in your weapon hand, tap that Trigger to flip the knife."}};
    case 27: return {"Scopes & reticle","INVENTORY",
         {"Lens view","Supported 2x and 4x optics magnify the lens automatically. The surrounding scene stays at normal size."},
         {"Reticle","Use UI to change the reticle style, size and position. Preview UI in Game is available from the pause menu."},
         {"Reflex brightness","Adjust the marker under UI > Reflex Brightness. The marker can disappear outside the visible glass."}};
    case 28: return {"Firing Range","PRACTICE",
         {"From the title","Choose Chapters > Firing Range to enter without restarting. As a backup, Options > VR Menu > Reload > Firing Range restarts Metro with a temporary profile."},
         {"At the bench","Tap Grip at Loadout with an empty hand. Choose a gun and attachments. Use Refill Reserve or Empty Weapon to practice manual reloads."},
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
         {"Choose a hand","Open Calibration > Calibrate Left Hand or Calibrate Right Hand. Sliders autosave after a second. If saving fails, press A to retry."},
         {"One fit per hand","Press A to freeze the empty hand or a gun held one-handed. The same change applies to both. Left stick up or down switches hands."},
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
         {"Reach and fit","Use Body to adjust wearable targets. Calibration adjusts each hand, empty or armed."}};
    case 35: return {"Picture & comfort","COMFORT",
         {"Render mode","True Stereo renders both eyes together. AER alternates eyes. Try True Stereo if motion looks different between eyes."},
         {"Resolution","Higher Resolution Scale increases detail and GPU work. If movement looks uneven, lower the scale and check the same scene again."},
         {"Brightness","Picture > Brightness and Metro's Gamma slider control the same setting. Use Snap turning under Controls if smooth turns feel uncomfortable."}};
    case 36: return {"Trolley Combat","CONTROLS",
         {"Trolley Body Turn",p.bodyTurn?"Turn both hands together to steer the gun. Keep them still to look around. Turn off Trolley Body Turn under Controls for stick only.":"Stick only is active. Turn on Controls > Trolley Body Turn to steer with both hands together and still look around freely."},
         {"Trolley Turn Sensitivity","Under Controls, 100% follows your hands immediately. Lower values smooth the motion. The turn angle stays the same."},
         {"Trolley Stick Speed",p.swap?"The left stick takes priority. Lower Trolley Stick Speed under Controls for finer aim or raise it for faster turns.":"The right stick takes priority. Lower Trolley Stick Speed under Controls for finer aim or raise it for faster turns."}};
    case 37: return {"Haptics","SETUP",
         {"Controllers","Watch for vibration when your hand reaches an interactive area. Other cues include pickups, impacts and landings."},
         {"Optional vest","Pair a bHaptics TactSuit and keep bHaptics Player running. Enable bHaptics Vest under Controls."},
         {"Strength","Use Vest Strength under Controls to change the intensity. The vest option is off by default."}};
    case 38: return {"Gamepad mode","SETUP",
         {"Switch input","Choose Controls > Gamepad Mode and follow the restart notice. Use a compatible gamepad for Metro's standard actions."},
         {"Look and move","Use your headset to look around. Use the gamepad sticks to move and turn. Physical hand gestures require motion controllers."},
         {"Read these tips","The D-pad or left stick selects topics. Press B to go back. The two diagrams show motion controller bindings."}};
    case 39: return {"World & model size","PICTURE",
         {"World Scale","In Picture, raise World Scale to make the surroundings look larger or lower it to make them smaller. Hands and guns keep their size."},
         {"Hand and Gun Size","This slider shows the average. Moving it changes both sizes by the same amount and keeps the difference between them."},
         {"At a limit","If either size reaches 0.75x or 1.25x, use the individual sliders to adjust further. Choose 1.00x on both to start over."}};
    case 40: return {"Hands & guns","PICTURE",
         {"Gun Size","Picture > Gun Size resizes the held gun around your grip. Hand Size changes both hands and arms independently of the gun."},
         {"Model sizes","At 1.00x, the standard Kalash is now 12% larger and the Tikhar 10% smaller. The AKSU and Kalash 2012 keep their original sizes."},
         {"Grip fit","Keep the two sizes close if fingers overlap the grip or leave a gap. To shift or rotate a hand, use Calibration."}};
    case 41: return {"Starting Metro","SETUP",
         {"Skip intro","Check Skip intro in the VR launcher before pressing Play to skip the startup video. The welcome screen and story videos still play."},
         {"Find these tips","Open Options > VR Menu > Tips at the main menu or while paused. Hold up or down to scroll. Press B to go back."},
         {"Practice","With motion controllers, choose Chapters > Firing Range at the main menu. The range always uses manual reloads and has its own inventory."}};
    case 42: return {"After a crash","SUPPORT",
         {"Send a report","Reopen the VR launcher and choose Send Logs. Include the time and what you were doing. No diagnostic mode is needed in advance."},
         {"Include minidump","If the time matches, you can check Include minidump. A dump may contain private data. Keep the ZIP out of public channels."},
         {"Debug files","If present, MetroVR-last-events.txt and MetroVR-debug.dmp are local files beside the game. Send Logs leaves them out."}};
    case 43: return {"OFXR frame generation","PERFORMANCE",
         {"Smoother motion","If the game looks choppy, OFXR can generate extra frames between rendered frames to make movement look smoother."},
         {"How to enable it","In the VR launcher, select OpenXR and True Stereo. Check OFXR frame generation, then press Play."},
         {"Compare the result","Try the same area with OFXR on and off. If you see ghosting or feel more input delay, turn it off before your next launch."}};
    case 44: return {"Stereo alignment","SUPPORT",
         {"Double or reversed vision","In launcher Diagnostics, choose Stereo alignment for the next launch. Press Play and wait at the main menu."},
         {"One automatic capture","The game saves both menu views and projection details once. You may notice a brief pause. Exit the game."},
         {"Share the pair","In Diagnostics, open the folder. Review stereo-left.jpg, stereo-right.jpg and stereo.txt. Share all three together. Send Logs excludes images."}};
    case 45: return {"Diagnostics","SUPPORT",
         {"Headset and GPU compatibility","Choose this mode in launcher Diagnostics before Play for startup or display issues. For a crash, reopen the launcher and use Send Logs."},
         {"Frame pacing","Options > VR Menu > Controls > Capture Now. Stay at the main menu or resume play for 10 seconds. Then use Send Logs."},
         {"Input and tracking","For grip or tracking issues, use Controls > Start Capture. Resume, repeat the issue, then Stop Capture. Wait for Saved. Exit and use Send Logs in the launcher."}};
    default: return {};
    }
}
} // namespace VRTips
