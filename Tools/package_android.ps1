# package_android.ps1 v1: build the universal release APK (armeabi-v7a + arm64-v8a) and collect it with its private symbols.
# - APK: Port\dist\HouseOfMice-android\HouseOfMice.apk, signed with the public port key (Signing\README.md), plus sha256.txt
# - symbols: Port\dist\symbols\android\<abi>\*.so, the unstripped libraries for crash stacks (not shipped; Port\dist is
#   git-ignored and holds the original game's assets).
# Release native code: AGP's release variant (CMake RelWithDebInfo, -O2 -g), stripped in the APK.
param([switch]$NoBuild)
$ErrorActionPreference = 'Stop'
$root = Resolve-Path (Join-Path $PSScriptRoot '..')
$proj = Join-Path $root 'Port\HouseOfMice\proj.android'
if (-not (Test-Path (Join-Path $root 'Port\HouseOfMice\Content\hom'))) { throw 'no assets: run py -I Tools\prepare_assets.py' }
if (-not $NoBuild) {
    Push-Location $proj
    try {
        # --no-daemon: a daemon keeps the caller's output pipe open, so a scripted caller never saw the build end
        & .\gradlew.bat assembleRelease --console=plain --no-daemon
        if ($LASTEXITCODE -ne 0) { throw "gradle failed ($LASTEXITCODE)" }
    } finally { Pop-Location }
}
$apk = Get-ChildItem (Join-Path $proj 'app\build\outputs\apk\release') -Filter '*.apk' | Select-Object -First 1
if (-not $apk) { throw 'no release APK' }
$dst = Join-Path $root 'Port\dist\HouseOfMice-android'
if (Test-Path $dst) { Remove-Item -Recurse -Force $dst }
New-Item -ItemType Directory -Force $dst | Out-Null
Copy-Item $apk.FullName (Join-Path $dst 'HouseOfMice.apk')
$sym = Join-Path $root 'Port\dist\symbols\android'
if (Test-Path $sym) { Remove-Item -Recurse -Force $sym }
$libs = Join-Path $proj 'app\build\intermediates\merged_native_libs\release\mergeReleaseNativeLibs\out\lib'
foreach ($abi in Get-ChildItem $libs -Directory) {
    New-Item -ItemType Directory -Force (Join-Path $sym $abi.Name) | Out-Null
    Copy-Item (Join-Path $abi.FullName '*.so') (Join-Path $sym $abi.Name)
}
$h = (Get-FileHash (Join-Path $dst 'HouseOfMice.apk') -Algorithm SHA256).Hash
"$h  HouseOfMice.apk" | Out-File -Encoding ascii (Join-Path $dst 'sha256.txt')
"{0}: {1:N1} MB, sha256 {2}; symbols in {3}" -f (Join-Path $dst 'HouseOfMice.apk'), ((Get-Item (Join-Path $dst 'HouseOfMice.apk')).Length / 1MB), $h, $sym
