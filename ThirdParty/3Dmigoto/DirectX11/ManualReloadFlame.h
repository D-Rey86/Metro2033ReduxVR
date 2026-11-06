#pragma once

namespace ManualReloadFlame {
constexpr unsigned Capacity = 200, Root = 29, Magazine = Root, BoneCount = 37;
inline bool ReplayBone(unsigned bone) { return bone == Root; }

// The upper bottle is a single rigid component of the native receiver mesh.
// The grip fits its shoulder against the left hand across all six outfits.
inline const float* Grip()
{
    static constexpr float values[] = {
        .738554060459f, .182569757104f, -.649003982544f, .029161417857f,
        -.060921479017f, -.940626144409f, -.333932757378f, .049276299775f,
        -.671436131001f, .286165684462f, -.683580815792f, -.096770003438f
    };
    return values;
}
inline const float* Curls()
{
    static constexpr float values[] = {
        .069622293115f, .000001242258f, .000011155970f, .589648425579f, .793248832226f
    };
    return values;
}
inline const float* Centre()
{
    static constexpr float values[] = { .000907879175f, .086738911642f, .038472332071f };
    return values;
}
inline const float* Inertia()
{
    static constexpr float values[] = { .001424217158f, .004984134502f, .004985834101f };
    return values;
}
inline const float* Axes()
{
    static constexpr float values[] = {
        -.000212219425f, -.063424176816f, -.997986637565f,
        .999848743798f, -.017369375533f, .000891245419f,
        -.017390931192f, -.997835496757f, .063418269635f
    };
    return values;
}
inline const float* Bounds()
{
    static constexpr float values[] = {
        -.039184570313f, .042114257813f, -.075805664063f,
        .041015625f, .126491987920f, .035339355469f,
        -.039184570313f, .046314829404f, .035339355469f,
        .041015625f, .132202148438f, .146484375f
    };
    return values;
}
inline const float* ShellBounds()
{
    static constexpr float values[] = {
        -.039184570313f, .042114257813f, -.075805664063f,
        .041015625f, .132202148438f, .146484375f
    };
    return values;
}
inline const float* GrabBounds() { return ShellBounds(); }
inline const float* Top()
{
    static constexpr float values[] = { .000915527344f, .079467773438f, -.075805664063f };
    return values;
}
constexpr float Radius = .114627f;
}
