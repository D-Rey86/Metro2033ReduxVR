# Third-party notices

Metro2033ReduxVR is built from a modified 3Dmigoto D3D11 wrapper and uses the
OpenVR API. The package includes the complete license texts in `Licenses`.

- 3Dmigoto: GNU General Public License version 3
- OpenVR: Valve Corporation three-clause BSD-style license

The beta includes the matching project source in `Metro2033ReduxVR-source.zip`.
The base source revision is recorded in `payload-manifest.json`.
Packages with the VR launcher include a modified OpenComposite bridge. Its
corresponding source and license notices are in `OpenComposite-source.zip`.
The bridge uses the bundled Khronos Vulkan loader 1.4.341.0. Its license is
`Licenses/Vulkan-Loader-LICENSE.txt` and its source is available from the
[Khronos Vulkan Loader project](https://github.com/KhronosGroup/Vulkan-Loader/tree/vulkan-sdk-1.4.341.0).

Packages with the optional Metro OFXR layer also include a modified OFXR
Bridge V439 release 34. Its corresponding source, build instructions and
license notices are in `OFXR-Bridge-source.zip`.
