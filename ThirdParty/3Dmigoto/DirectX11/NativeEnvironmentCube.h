#pragma once
// Exact native pixel-shader consumers audited from the supported game's DXBC:
// t_envmap, TEXTURECUBE, one binding, and an actual cube-sample instruction.
// Slot varies by material. Qualify semantics, not visibility of charger material.
// No reflection, resource search or allocation in the draw path.
namespace NativeVisualReplay {
inline int EnvironmentCubeSlot(unsigned long long shader) {
    switch(shader) {
    case 0x15199763296BC42BULL:
    case 0x47D3A11DA7B2FCC9ULL:
    case 0x631AAC8352FD0AEEULL:
    case 0x9B56417095AEC768ULL:
    case 0xA30B9A0F0AB34132ULL:
    case 0xAE44CA1E2081CDAEULL:
    case 0xBF6C53205A2DB856ULL:
    case 0xE32446DE8DC9BD74ULL:
        return 1;
    case 0x1CE0BFDCEBCAE6C8ULL:
    case 0x31404451D14B5F66ULL:
    case 0x34A07CFF9F3C30F3ULL:
    case 0x3872F1B4E772B6C6ULL:
    case 0x4670558A78A9A2A7ULL:
    case 0x6E3471F4C0BE2F59ULL:
    case 0x73332AE1104784B8ULL:
    case 0x75F2C79D3EFD0F81ULL:
    case 0x83CEF0CE7CD5A2A0ULL:
    case 0x84B55F3CD8AB4391ULL:
    case 0x94727D62E7A27DA8ULL:
    case 0x9BCA5F9AF7E795B2ULL:
    case 0xAA3B5AAAC454C10AULL:
    case 0xB9A7B99883A530C3ULL:
    case 0xCB40ECF4173752BEULL:
    case 0xCC122E1A19AD125FULL:
    case 0xE2E706AE24A425AAULL:
    case 0xEB011EC51EA3113FULL:
        return 2;
    case 0x211ECF5562DE6CAEULL:
    case 0x22583871D4DCCE01ULL:
    case 0x32B3ADE9DE302235ULL:
    case 0x4C64256218CECB8BULL:
    case 0x6597099FD3B895DBULL:
    case 0x6AD576C0636C25F1ULL:
    case 0x90E937C7A8433FC2ULL:
    case 0xC60F5D5B4F618297ULL:
    case 0xD6C95EDDD815BD76ULL:
    case 0xDF84A52C6EE146B6ULL:
    case 0xEA9D1B04C589052AULL:
    case 0xECDA1BF5EDC8896AULL:
    case 0xF9E1046312CC657AULL:
        return 3;
    case 0x81F0165BA2FC966DULL:
    case 0xA9978AE140BA66DEULL:
        return 4;
    default: return -1;
    }
}
}
