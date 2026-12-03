# Vendor

Axmol 2.11.5 is not included in this repository. Clone it here and point `AX_ROOT` at it for every shell you build from:

```
git clone --depth 1 --branch v2.11.5 https://github.com/axmolengine/axmol Vendor/axmol
$env:AX_ROOT = "$PWD\Vendor\axmol"
```

`Port/HouseOfMice/cmake/modules/AXGameEngineSetup.cmake` uses `Port/HouseOfMice/axmol` when that folder exists and the
`AX_ROOT` environment variable otherwise; `Port/HouseOfMice/proj.android/settings.gradle` does the same. Everything in
`Vendor/` except this file is ignored by git. See docs/release/building-from-source.md.
