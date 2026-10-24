#pragma once
#include <string>

// Applied only to the exact Next-Gen final-combine program. Metro's final
// viewport follows the backbuffer, but cb_screen retains the scene dimensions.
// Keep normalized sampling in presentation space and integer depth loads in
// native scene-pixel space. The wrapper owns a fixed 2560x1440 presentation;
// headset submission still uses the runtime's recommended per-eye dimensions.
namespace NextGenPresentationShader {
inline bool ReplaceOnce(std::string &text, const char *from, const char *to)
{
    const size_t at = text.find(from);
    if (at == std::string::npos || text.find(from, at + 1) != std::string::npos) return false;
    text.replace(at, std::char_traits<char>::length(from), to);
    return true;
}
inline bool PatchAssembly(const std::string &source, std::string *output)
{
    if (!output || source.find("ps_5_0\n") == std::string::npos) return false;
    std::string result = source;
    if (!ReplaceOnce(result, "dcl_temps 4\n",
        "dcl_temps 5\n"
        "mul r4.xy, v0.xyxx, l(0.000390625, 0.0006944444444444444, 0, 0)\n"
        "div r4.xy, r4.xyxx, cb2[0].xyxx\n") ||
        !ReplaceOnce(result, "mul r0.xy, v0.xyxx, cb10[0].xyxx\n",
            "mul r0.xy, r4.xyxx, cb10[0].xyxx\n") ||
        !ReplaceOnce(result, "mul r0.zw, v0.xxxy, cb2[0].xxxy\n",
            "mul r0.zw, v0.xxxy, l(0.000390625, 0.000390625, 0.000390625, 0.0006944444444444444)\n"))
        return false;
    *output = result;
    return true;
}
}
