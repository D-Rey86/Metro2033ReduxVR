#pragma once
// Native Legacy Kalash 2012 magazine: exact LOD0 shell triangles and 41
// recorded cartridge/follower poses. No authored receiver bone is replayed.
namespace ManualReloadBullpup {
constexpr unsigned Capacity=40,Root=55,Magazine=11,BoneCount=61;
inline bool MagazineBone(unsigned b){return b==6||b==7||b==11||(b>=14&&b<=53);}
// Top-face grip, end-for-end orientation requested by Dustin; fitted against
// the native magazine and all six hand meshes.
inline const float* Grip(){static constexpr float v[]={-0.48140630126f,-0.8764973282814f,-0.0006747661391273f,0.05256994441152f,0.0009568141540512f,-0.001295362366363f,0.9999986886978f,0.1419362425804f,-0.8764970302582f,0.4814050197601f,0.001462240586989f,-0.0247857440263f};return v;}
inline const float* Curls(){static constexpr float v[]={6.714987830492e-05f,0.572222173214f,0.5766345858574f,0.6378788948059f,0.7293044924736f};return v;}
inline const float* Centre(){static constexpr float v[]={0.000457251193817f,0.0281108497674f,-0.144501264672f};return v;}
inline const float* Inertia(){static constexpr float v[]={0.000329700928637f,0.00462129194548f,0.00487388960331f};return v;}
inline const float* Axes(){static constexpr float v[]={0.00357747575827f,-0.00933543408177f,-0.99995002442f,0.999992267512f,0.00166630467993f,0.00356207043452f,0.00163296793165f,-0.999955035539f,0.00934132306023f};return v;}
inline const float* Bounds(){static constexpr float v[]={-0.0252685546875f,0.0201416015625f,-0.260375976563f,0.0245361328125f,0.03955078125f,-0.153259277344f,-0.0252685546875f,0.0201416015625f,-0.153259277344f,0.0245361328125f,0.03955078125f,-0.046142578125f};return v;}
inline const float* ShellBounds(){static constexpr float v[]={-0.0252685546875f,0.0201416015625f,-0.260375976562f,0.0245361328125f,0.03955078125f,-0.046142578125f};return v;}
}
