# package_pc.ps1 v1: a standalone Windows folder of the Release build: Port\dist\HouseOfMice-win64\
# (exe, runtime DLLs, compiled shaders, and a real copy of Content\hom: the build folder only links Content).
# The folder contains the original game's assets (prepare_assets.py output), so it is git-ignored and is for the
# builder's own use. Run after: cmake --build <build folder> --config Release --target HouseOfMice
# Usage: powershell -File Tools\package_pc.ps1 [-Build Port\build\win64] [-Out Port\dist\HouseOfMice-win64]
param([string]$Out = 'Port\dist\HouseOfMice-win64', [string]$Build = 'Port\build\win64')
$ErrorActionPreference = 'Stop'
$root = Resolve-Path (Join-Path $PSScriptRoot '..')
$buildDir = if ([System.IO.Path]::IsPathRooted($Build)) { $Build } else { Join-Path $root $Build }
$bin = Join-Path $buildDir 'bin\HouseOfMice\Release'
$content = Join-Path $root 'Port\HouseOfMice\Content\hom'
if (-not (Test-Path (Join-Path $bin 'HouseOfMice.exe'))) { throw "no Release build in $bin" }
if (-not (Test-Path $content)) { throw "no assets in ${content}: run py -I Tools\prepare_assets.py" }
$dst = Join-Path $root $Out
if (Test-Path $dst) { Remove-Item -Recurse -Force $dst }
New-Item -ItemType Directory -Force (Join-Path $dst 'Content') | Out-Null
Get-ChildItem $bin -File | Where-Object { $_.Extension -notin @('.pdb', '.ilk', '.exp', '.lib') } | Copy-Item -Destination $dst  # the PDB stays private (full build paths)
Copy-Item -Recurse (Join-Path $bin 'axslc') (Join-Path $dst 'axslc')
Copy-Item -Recurse $content (Join-Path $dst 'Content\hom')
$files = Get-ChildItem $dst -Recurse -File
"{0}: {1} files, {2:N0} MB" -f $dst, $files.Count, (($files | Measure-Object Length -Sum).Sum / 1MB)
