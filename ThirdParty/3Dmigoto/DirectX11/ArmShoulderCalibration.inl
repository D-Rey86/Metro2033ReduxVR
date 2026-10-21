// Accepted paired shoulder fit is compiled in. Temporary dragging and its
// file override were retired after headset acceptance. The height trim in
// the Body settings remains the supported personal fit control.
bool GetArmShoulderFitOffset(float out[2]) {
    if(!out)return false;
    const auto fit=HandArmFit::Default();
    out[0]=fit.height;out[1]=fit.depth;return true;
}
