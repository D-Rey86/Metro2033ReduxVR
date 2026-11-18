# Metro 2033 Redux VR launcher

The Windows launcher saves the selected mode in `metro2033vr-runtime.ini` beside
`metro.exe`. It asks Steam to run app 286690 for a Steam installation and runs
the local executable for GOG. The dispatcher in `openvr_api.dll` loads the
selected library the first time the VR mod calls OpenVR. OpenComposite uses the
standard Windows OpenXR loader and its active runtime.

Both Play buttons verify the installed Legacy executable. For Steam they also
check the selected branch in the Steam manifest. A blocked launch displays
instructions for the detected store.

## Build and package

1. Build this directory with CMake and Visual Studio for Windows x64 Release.
2. Apply `OpenComposite.patch` to the OpenComposite v0.1.0-experimental source
   at `8724ed7682708b836a7e6ceb71de438af48eeb4e`, including its pinned third-party
   sources. Build the `OCOVR` target for Windows x64 Release with
   `CMAKE_MSVC_RUNTIME_LIBRARY=MultiThreaded`.
3. Stage `Metro 2033 Redux VR.exe` and the dispatcher's `openvr_api.dll` in the
   mod runtime directory. Stage the supplied Valve OpenVR library as
   `metrovr_steamvr.dll` and the resulting `vrclient_x64.dll` as
   `metrovr_openxr.dll`. Include the exact patched bridge source and licenses
   in `OpenComposite-source.zip`.
4. Build the existing package with `Packaging/Build-Package.ps1` and
   `-IncludeVRLauncher`. Follow the install or manual install steps in the
   package README.

## Optional Metro OFXR package

Apply `MetroOFXR/FP16-V439.patch` to ElliottTate's
`0.2.13.34-dlssg-V439` release source before building the layer.
Stage `MetroOFXR/ofxr.json` and `MetroOFXR/ofxr_bridge.ini` from this
directory together with the patched `XR_APILAYER_XRFrameBridge_diagnostic.dll`
in the runtime directory's `MetroOFXR` folder. Include the exact layer source,
FidelityFX source, licenses, and build instructions in `OFXR-Bridge-source.zip`
at the runtime directory root. Use `-IncludeVRLauncher -IncludeMetroOFXR` when
building the ZIP. The build instructions are in `BUILD-METRO.md` inside the
OFXR source archive.

The launcher saves the optional checkbox as `EnableMetroOFXR`. The dispatcher
selects the private manifest inside the Metro process when the saved runtime is
OpenXR and the checkbox is enabled. The package includes the layer and uses its
own configuration beside the game. The normal Steam launch path reads the same
runtime and checkbox settings.

## OpenXR OBS Mirror compatibility

If your version of OBS Mirror rejects FP16 eye textures, open
`metro2033vr-runtime.ini` beside `metro.exe` in Notepad. Under
`[Metro2033ReduxVR]`, add `OpenXROBSMirrorCompatibility=1` and save the file.
The next OpenXR launch submits 8-bit sRGB eye textures through the existing
submission pass. Set the value to `0` to restore the default format selection.
