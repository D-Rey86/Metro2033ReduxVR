#pragma once
#include "EquipmentBodyFrame.h"

// Exact prologue palm/fingers, captured 2026-09-30 and skinned with the
// embedded selected idle pose at the native VS position scale (12/32768).
// 1,223 vertices below the existing bind wrist plane. Offline audit:
// Tools/audit_prologue_contact_geometry.py. No runtime geometry readback.
namespace PrologueHandContact {
inline const float* ModelFromContactBox(){
    static const float m[12]={0.1297055003f,0.9911326506f,-0.02885397818f,0.0845608144f,0.4282117466f,-0.0297445853f,0.903188773f,-0.1522985701f,0.894321633f,-0.129504164f,-0.4282726798f,0.7303045003f};return m;
}
inline EquipmentBody::Point HalfSize(){return {0.1017339433f,0.06201449282f,0.05701013039f};}
// Retarget the accepted syringe grip through the corresponding palm skin
// matrices (normal row 51, prologue row 54), preserving its palm-local offset.
inline const float* ModelFromNormalPalm(){
    static const float m[12]={0.9985099647f,0.02063203617f,-0.05051967825f,-0.008816392502f,-0.0174366462f,0.997867748f,0.06289900085f,-0.05268091502f,0.05170944291f,-0.0619245374f,0.9967404246f,0.09078512615f};return m;
}
}
