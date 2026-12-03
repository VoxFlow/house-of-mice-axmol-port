# android_core_tests.ps1 v1: build hom_core_tests for Android ABIs with the app's NDK (r27d) and flags, run it on the
# connected device over adb. Run this first on any new device or toolchain: the float probe and the libm golden values
# catch a fused multiply-add or a different libm before any gameplay drifts (COMPAT_DEBT P5, F53).
# Usage: powershell -File Tools\android_core_tests.ps1 [-Abis armeabi-v7a,arm64-v8a] [-Serial <adb serial>]
#        [-Sdk <Android SDK folder>] [-NdkVersion 27.3.13750724] [-CmakeVersion 4.1.2]
# The SDK defaults to ANDROID_SDK_ROOT, then ANDROID_HOME, then %LOCALAPPDATA%\Android\Sdk (Android Studio's default).
param([string[]]$Abis = @('armeabi-v7a', 'arm64-v8a'), [string]$Serial = '', [string]$Sdk = '',
      [string]$NdkVersion = '27.3.13750724', [string]$CmakeVersion = '4.1.2')
$ErrorActionPreference = 'Stop'
$root = Resolve-Path (Join-Path $PSScriptRoot '..')
$Abis = @($Abis | ForEach-Object { $_ -split ',' } | ForEach-Object { $_.Trim() } | Where-Object { $_ })  # -File passes 'a,b' as one string
$sdk = if ($Sdk) { $Sdk } elseif ($env:ANDROID_SDK_ROOT) { $env:ANDROID_SDK_ROOT } elseif ($env:ANDROID_HOME) { $env:ANDROID_HOME } else { Join-Path $env:LOCALAPPDATA 'Android\Sdk' }
$ndk = Join-Path $sdk "ndk\$NdkVersion"
$cmake = Join-Path $sdk "cmake\$CmakeVersion\bin\cmake.exe"
$ninja = Join-Path $sdk "cmake\$CmakeVersion\bin\ninja.exe"
foreach ($p in @($ndk, $cmake, $ninja)) { if (-not (Test-Path $p)) { throw "not found: $p (install it with the SDK manager or pass -Sdk/-NdkVersion/-CmakeVersion)" } }
function Invoke-Adb { if ($Serial) { & adb -s $Serial @args } else { & adb @args } }
$devAbis = (Invoke-Adb shell getprop ro.product.cpu.abilist).Trim().Split(',')
foreach ($abi in $Abis) {
    $bld = Join-Path $root "Port\build\android-tests\$abi"
    New-Item -ItemType Directory -Force $bld | Out-Null
    & $cmake -S (Join-Path $PSScriptRoot 'core_only_cmake') -B $bld -G Ninja "-DCMAKE_MAKE_PROGRAM=$ninja" `
        "-DCMAKE_TOOLCHAIN_FILE=$ndk\build\cmake\android.toolchain.cmake" "-DANDROID_ABI=$abi" -DANDROID_PLATFORM=23 `
        -DANDROID_ARM_NEON=TRUE -DCMAKE_BUILD_TYPE=RelWithDebInfo -Wno-dev *> (Join-Path $bld 'configure.log')
    if ($LASTEXITCODE -ne 0) { throw "configure $abi failed (see $bld\configure.log)" }
    & $cmake --build $bld --target hom_core_tests *> (Join-Path $bld 'build.log')
    if ($LASTEXITCODE -ne 0) { throw "build $abi failed (see $bld\build.log)" }
    if ($devAbis -notcontains $abi) { "${abi}: built; the device ($($devAbis -join ',')) cannot run it"; continue }
    Invoke-Adb push (Join-Path $bld 'core\hom_core_tests') "/data/local/tmp/hom_core_tests_$abi" | Out-Null
    Invoke-Adb shell chmod 755 "/data/local/tmp/hom_core_tests_$abi"
    $out = Invoke-Adb shell "/data/local/tmp/hom_core_tests_$abi"
    "${abi}: " + ($out | Select-Object -Last 1)
    $out | Where-Object { $_ -like 'FAIL*' }
}
