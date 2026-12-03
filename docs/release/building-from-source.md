# Building from source

The repository holds the port's code, its build scripts and the original HD 1.0.3 assets (`Original/HD_1.0.3`). A build
converts those assets and produces a Windows folder or an Android APK. All paths below are relative to the
repository root, and the commands are for PowerShell.

## Requirements

| Item | Version or note |
|---|---|
| Operating system | Windows (the build scripts are PowerShell) |
| Axmol | 2.11.5 (tag commit `6c0dce6db4660feafe29dabb1ab3506ee76b0931`), cloned to `Vendor/axmol` (step 2) |
| Visual Studio 2022 Build Tools | MSVC 19.44, Windows SDK |
| CMake | 4.x (the Android SDK's CMake 4.1.2 is used for Android) |
| Python | With NumPy and Pillow, run through the `py` launcher; also `fontTools` if you supply the Mac font (step 3) |
| ffmpeg | On `PATH`; converts the game's audio and cuts the Credits video |
| JDK | 17 or later for Gradle (Android Studio's bundled runtime works; set `JAVA_HOME`), for Android only |
| Android SDK | With NDK r27d (27.3.13750724) and CMake 4.1.2, for Android only. Gradle and `android_core_tests.ps1` find it through `ANDROID_HOME` or `ANDROID_SDK_ROOT` (the core-test script also tries `%LOCALAPPDATA%\Android\Sdk`) |

## 1. The original assets

The original HD 1.0.3 assets are in `Original/HD_1.0.3/`. To check them against the hash list (in Git Bash):

```
cd Original
sha256sum -c ../ORIGINAL_MANIFEST.sha256 2>/dev/null | grep HD_1.0.3 | grep -v ': OK'
```

The only lines printed should be for files the repository leaves out: the executable `HouseOfMiceiPad` and the two
entitlement files.

Optional: the score totals use Apple's HelveticaNeue-Bold. If you have a Mac's `HelveticaNeue.ttc`, put it in
`Original/MacFonts/`; otherwise Arial bold is used. The font is Apple-licensed: do not redistribute it, and do not share a
package built with it.

## 2. Get Axmol

The repository does not contain Axmol. Clone version 2.11.5 into `Vendor/axmol`, as the development build does:

```
git clone --depth 1 --branch v2.11.5 https://github.com/axmolengine/axmol Vendor/axmol
$env:AX_ROOT = "$PWD\Vendor\axmol"
```

How the build finds it: the CMake project (`Port/HouseOfMice/cmake/modules/AXGameEngineSetup.cmake`, included by
`Port/HouseOfMice/CMakeLists.txt`) uses `Port/HouseOfMice/axmol` if that folder exists, and otherwise the `AX_ROOT` environment
variable; it stops with an error when neither is set. The Android project (`Port/HouseOfMice/proj.android/settings.gradle`) looks
in the same two places. With the clone in `Vendor/axmol`, set `AX_ROOT` in each shell you build from, as above; the setting lasts
only for that shell. `Vendor/` is kept out of the repository by `.gitignore`. The first CMake configure downloads Axmol's prebuilt
third-party packages into `Vendor/axmol/cache`.

## 3. Convert the assets

```
py -I Tools/prepare_assets.py
```

`prepare_assets.py` writes `Port/HouseOfMice/Content/hom/`: PVR atlases to PNG, Xcode-crushed PNGs decoded, CAF audio to WAV
losslessly with ffmpeg, maps and levels copied unchanged, bitmap-font (`.fnt`) files copied with their page names
fixed for Axmol, and a frame-accurate copy of the ending video from 18.0 s for
the Credits. It then runs `prepare_icons.py`, which makes the Windows and Android icons from the original's artwork. If
`Original/MacFonts/HelveticaNeue.ttc` (copied from a Mac's `/System/Library/Fonts/`) is present, it extracts the bold face
the score labels use; that step needs `fontTools` (`py -m pip install fonttools`), and without the file the labels fall back
to Arial Bold. Both outputs are git-ignored.

## 4. Windows x64

With `AX_ROOT` set (step 2), configure, build and package:

```
cmake -S Port/HouseOfMice -B Port/build/win64 -G "Visual Studio 17 2022" -A x64 -DAX_ENABLE_MSEDGE_WEBVIEW2=OFF
cmake --build Port/build/win64 --config Release --target HouseOfMice
powershell -File Tools/package_pc.ps1
```

The engine options that leave out Axmol's own physics, 3D, scripting, HTTP and editor extensions are set in
`Port/HouseOfMice/CMakeLists.txt`; Axmol's bundled Box2D 2.4 would clash with the game's Box2D 2.1.2. The Release build writes a
private PDB for crash stacks, which the package does not include; the executable stores only its file name.

Axmol's build runs some PowerShell scripts. If your execution policy blocks them, add `-DPWSH_EXECUTABLE=<repository>/Tools/pwsh_bypass.cmd`
to the configure line: that one-line batch file runs them with a process-only execution policy and changes nothing on the
system.

`package_pc.ps1` writes `Port/dist/HouseOfMice-win64/` (about 62 MB): the executable, the engine DLLs, the compiled shaders and a
copy of `Content/hom`. Start `HouseOfMice.exe` there.

Then build and run the core's unit tests:

```
cmake --build Port/build/win64 --config Release --target hom_core_tests
Port/build/win64/core/Release/hom_core_tests.exe
```

The exit code is the number of failures; see [verification tools](../technical/verification-tools.md).

## 5. Android

With `AX_ROOT` set, the assets converted, and `ANDROID_HOME` set to the SDK folder (Gradle reads it; a
`Port/HouseOfMice/proj.android/local.properties` with `sdk.dir=` works too):

```
powershell -File Tools/package_android.ps1
```

The script runs Gradle's `assembleRelease` in `Port/HouseOfMice/proj.android` and writes
`Port/dist/HouseOfMice-android/HouseOfMice.apk` with `sha256.txt`, plus the unstripped native libraries for crash stacks in
`Port/dist/symbols/android/` (not shipped). The APK holds armeabi-v7a and arm64-v8a libraries, stored uncompressed, minimum
Android 6.0 (API 23), package name `org.homport.houseofmice`.

### Signing

The release APK is signed with the port's public key, `Signing/house-of-mice-port.keystore`, which `app/build.gradle` uses by
default. The key is published on purpose, so builds from anyone install as updates of each other and keep the save. Its
certificate, fingerprint and passwords are in `Signing/README.md`. To sign with your own key, pass `-PKEY_STORE_FILE`,
`-PKEY_STORE_PASSWORD`, `-PKEY_ALIAS` and `-PKEY_PASSWORD` to Gradle; an APK signed that way cannot update one signed with the
public key.

### Core tests on a device

Before trusting a new device or toolchain, run the core's float and maths tests on it, with the device connected over `adb`:

```
powershell -File Tools/android_core_tests.ps1
```

It builds `hom_core_tests` for armeabi-v7a and arm64-v8a with the NDK (through `Tools/core_only_cmake/`) and runs each ABI the
device supports. It finds the SDK through `ANDROID_SDK_ROOT`, `ANDROID_HOME` or Android Studio's default location; pass
`-Sdk`, `-NdkVersion` or `-CmakeVersion` to use others.

## See also

- [Build validation](build-validation.md)
- [Download and run](../start/download-and-run.md)
- [Verification tools](../technical/verification-tools.md)
