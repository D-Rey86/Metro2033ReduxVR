// User-controlled native palette acquisition, no diagnostic records or file polling.
namespace ArmProbe {
static bool requested=false;static unsigned requestFrame=~0u;
static void BeginFrame(){
 if(requestFrame!=G->frame_no){
  requestFrame=G->frame_no;requested=VRMenu::GetSettings().ikArms;
  sArmPaletteCaptureEnabled=requested&&!VRMenu::IsOpen()
   &&VRPose::IsGameplayModeActive()&&!VRPose::IsNativeMainMenuCached();
 }
}
// Caller admits the original native mesh once, before any hand substitution.
static void WantPalette(){
 if(sBoundVSCB[8])sArmPaletteSnapshotWanted.insert(sBoundVSCB[8]);
}
}
