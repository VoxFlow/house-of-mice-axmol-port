# Download and run

The port comes as a Windows folder (in a zip) or an Android APK. Release 1.0.0 is on the [releases page](../../../../releases):
`HouseOfMice-win64-1.0.0.zip` and `HouseOfMice-1.0.0.apk`, each with its SHA-256 in the release's `SHA256SUMS.txt`. The same
packages can be made from this repository with the packaging scripts (see [building from source](../release/building-from-source.md)).

The release packages do not contain Apple's HelveticaNeue-Bold, which the original used for the "Grand Total" and "Area Total"
labels: a system font stands in (Arial on Windows). A local build uses Apple's font when you supply it (see the build guide).

## Requirements

| Item | Windows | Android |
|---|---|---|
| System | 64-bit Windows | Android 6.0 (API 23) or later, armeabi-v7a or arm64-v8a |
| Tested on | The maintainer's Windows PC | A 32-bit phone (Android 13, armeabi-v7a), whole game played to the end |
| Also checked | - | A 64-bit tablet (Android 15, arm64-v8a): core tests pass for both ABIs; the game installs as arm64-v8a, starts and loads a save with every level cleared; not played through |
| Disk space | About 62 MB | About 68 MB for the APK |
| Network | Not required. The game contacts no server; the result screen's Facebook button opens the game's Facebook page in the browser. | Same |

## Windows

The package is the folder in `HouseOfMice-win64-1.0.0.zip` (built locally: `Port/dist/HouseOfMice-win64`, made by
`Tools/package_pc.ps1`). It contains:

| File or folder | Content |
|---|---|
| `HouseOfMice.exe` | The game |
| `OpenAL32.dll`, `d3dcompiler_47.dll`, `libEGL.dll`, `libGLESv2.dll`, `libcrypto-3-x64.dll`, `libssl-3-x64.dll`, `libcurl.dll`, `zlib1.dll` | Engine runtime libraries |
| `axslc/` | Compiled shaders |
| `Content/hom/` | The game's assets, converted from the original's files |

1. Unzip the folder anywhere you can write to. There is no installer.
2. Run `HouseOfMice.exe`.

The window opens at 80% of the iPad's 768x1024 canvas, so it fits a 1080p screen. It can be resized; F11 or Alt+Enter switches to
fullscreen. When the window is not 3:4, the area beside the canvas shows a blurred, darkened copy of it; start with
`HouseOfMice.exe --letterbox` (or set the environment variable `HOM_SCREEN_FILL=letterbox`) for plain black bars. This is the
port's only start-up option, and it exists on the PC only: Android always uses the blurred fill.

## Android

The package is `HouseOfMice-1.0.0.apk` (built locally: `Port/dist/HouseOfMice-android/HouseOfMice.apk`, with its SHA-256 in
`sha256.txt`, made by `Tools/package_android.ps1`). It holds both the armeabi-v7a and arm64-v8a libraries; the phone uses the one that matches it.

1. Copy the APK to the phone, or install it from a PC with `adb install HouseOfMice-1.0.0.apk`.
2. Allow installation from that source when Android asks.
3. Start **House of Mice** from the launcher.

The package name is `org.homport.houseofmice`. Every build of the port is signed with a public key published in `Signing/`
(see `Signing/README.md`), so a newer build, including a community or modded build, installs as an update and keeps the save. An APK
signed with a different key cannot update it; installing it requires uninstalling first, which deletes the save. Because the
key is public, the signature does not show who made an APK. Its certificate's SHA-256 fingerprint is
`7F:6B:01:95:4C:17:B8:52:67:5B:E0:08:C1:81:29:E0:24:8C:C0:51:DA:B8:75:43:D4:77:92:84:C0:C4:9A:F5`.

## First launch

The game starts as the original does: the loading screen, the company logo, then the main menu. With no save, the intro movie
plays when you first enter the game, as in the original.

## Save data

The save is the original's own file, `PlayData.dat`, with the same keys and layout, so a save written by the original game
loads in the port.

| Platform | Location |
|---|---|
| Windows | `%LOCALAPPDATA%\HouseOfMice\PlayData.dat` |
| Android | The app's private storage; removed when the app is uninstalled or its storage is cleared |

The aim-path hint setting is stored separately by the engine, never in `PlayData.dat`.

To start over on Windows, close the game and delete `PlayData.dat`. On Android, clear the app's storage in the system settings.

## Uninstalling

Windows: delete the folder and, if desired, `%LOCALAPPDATA%\HouseOfMice`. Android: uninstall the app (this deletes the save).

## See also

- [Controls](controls.md)
- [Troubleshooting](troubleshooting.md)
- [Building from source](../release/building-from-source.md)
